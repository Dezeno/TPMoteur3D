#include "glm/gtc/type_ptr.hpp"
#include "imgui.h"
#include "lab_work_6.hpp"
#include "utils/random.hpp"
#include "utils/read_file.hpp"
#include <iostream>

namespace M3D_ISICG
{
	const std::string LabWork6::_shaderFolder = "src/lab_works/lab_work_6/shaders/";

	LabWork6::~LabWork6()
	{
		glDeleteFramebuffers( 1, &_gBufferFBO );
		glDeleteTextures( 1, &_gBufferTextures[ 0 ]._id );
		glDeleteTextures( 1, &_gBufferTextures[ 1 ]._id );
		glDeleteTextures( 1, &_gBufferTextures[ 2 ]._id );
		glDeleteTextures( 1, &_gBufferTextures[ 3 ]._id );
		glDeleteTextures( 1, &_gBufferTextures[ 4 ]._id );
		glDeleteTextures( 1, &_gBufferTextures[ 5 ]._id );

		glDeleteProgram( program );
		_triangleMeshModel.cleanGL();
	}

	bool LabWork6::init()
	{
		std::cout << "Initializing lab work 6..." << std::endl;

		// Set the color used by glClear to clear the color buffer (in render()).
		glClearColor( _bgColor.x, _bgColor.y, _bgColor.z, _bgColor.w );

		const std::string vertexShaderStr	= readFile( _shaderFolder + "geometry_pass.vert" );
		const std::string fragmentShaderStr = readFile( _shaderFolder + "geometry_pass.frag" );
		const GLchar *	  vSrc				= vertexShaderStr.c_str();
		const GLchar *	  fSrc				= fragmentShaderStr.c_str();

		GLuint vertexShader	  = glCreateShader( GL_VERTEX_SHADER );
		GLuint fragmentShader = glCreateShader( GL_FRAGMENT_SHADER );

		glShaderSource( vertexShader, 1, &vSrc, NULL );
		glShaderSource( fragmentShader, 1, &fSrc, NULL );

		glCompileShader( vertexShader );
		glCompileShader( fragmentShader );

		// Check if compilation is ok.
		GLint compiled;
		glGetShaderiv( vertexShader, GL_COMPILE_STATUS, &compiled );
		if ( !compiled )
		{
			GLchar log[ 1024 ];
			glGetShaderInfoLog( vertexShader, sizeof( log ), NULL, log );
			glDeleteShader( vertexShader );
			glDeleteShader( fragmentShader );
			std ::cerr << " Error compiling vertex shader : " << log << std ::endl;
			return false;
		}

		glGetShaderiv( fragmentShader, GL_COMPILE_STATUS, &compiled );
		if ( !compiled )
		{
			GLchar log[ 1024 ];
			glGetShaderInfoLog( fragmentShader, sizeof( log ), NULL, log );
			glDeleteShader( vertexShader );
			glDeleteShader( fragmentShader );
			std ::cerr << " Error compiling fragment shader : " << log << std ::endl;
			return false;
		}

		program = glCreateProgram();

		glAttachShader( program, vertexShader );
		glAttachShader( program, fragmentShader );

		glLinkProgram( program );

		// Check if link is ok.
		GLint linked;
		glGetProgramiv( program, GL_LINK_STATUS, &linked );
		if ( !linked )
		{
			GLchar log[ 1024 ];
			glGetProgramInfoLog( program, sizeof( log ), NULL, log );
			std ::cerr << " Error linking program : " << log << std ::endl;
			return false;
		}

		glDeleteShader( vertexShader );
		glDeleteShader( fragmentShader );

		_triangleMeshModel.load( "sponza", "data/models/sponza/sponza.obj" );
		_modelMatrix = glm::scale( _modelMatrix, glm::vec3( 0.003, 0.003, 0.003 ) );

		glEnable( GL_DEPTH_TEST );

		glUseProgram( program );

		mvpLocation = glGetUniformLocation( program, "uMVPMatrix" );
		mvLocation = glGetUniformLocation( program, "uMVMatrix" );
		lightLocation = glGetUniformLocation( program, "uLightPosition" );

		_camera.setScreenSize( 1280, 720 );

		_initGBuffer();

		std::cout << "Done!" << std::endl;
		return true;
	}

	void LabWork6::_updateMatrices()
	{
		const Mat4f mv = _camera.getViewMatrix() * _modelMatrix;
		const Mat4f mvp = _camera.getProjectionMatrix() * mv;
		const Vec3f light = _camera.getViewMatrix() * _modelMatrix * Vec4f( _lightPosition, 1.0f );
		
		glProgramUniformMatrix4fv( program, mvLocation, 1, GL_FALSE, glm::value_ptr( mv ) );
		glProgramUniformMatrix4fv( program, mvpLocation, 1, GL_FALSE, glm::value_ptr( mvp ) );
		glProgramUniform3fv( program, lightLocation, 1, glm::value_ptr( light ) );
	}

	void LabWork6::_initGBuffer()
	{ 
		glCreateFramebuffers( 1, &_gBufferFBO );
		
		glCreateTextures( GL_TEXTURE_2D, 1, &_gBufferTextures[ 0 ]._id );
		glCreateTextures( GL_TEXTURE_2D, 1, &_gBufferTextures[ 1 ]._id );
		glCreateTextures( GL_TEXTURE_2D, 1, &_gBufferTextures[ 2 ]._id );
		glCreateTextures( GL_TEXTURE_2D, 1, &_gBufferTextures[ 3 ]._id );
		glCreateTextures( GL_TEXTURE_2D, 1, &_gBufferTextures[ 4 ]._id );
		glCreateTextures( GL_TEXTURE_2D, 1, &_gBufferTextures[ 5 ]._id );

		glTextureStorage2D( _gBufferTextures[ 0 ]._id, 1, GL_RGBA32F, getWindowWidth(), getWindowHeight() );
		glTextureStorage2D( _gBufferTextures[ 1 ]._id, 1, GL_RGBA32F, getWindowWidth(), getWindowHeight() );
		glTextureStorage2D( _gBufferTextures[ 2 ]._id, 1, GL_RGBA32F, getWindowWidth(), getWindowHeight() );
		glTextureStorage2D( _gBufferTextures[ 3 ]._id, 1, GL_RGBA32F, getWindowWidth(), getWindowHeight() );
		glTextureStorage2D( _gBufferTextures[ 4 ]._id, 1, GL_RGBA32F, getWindowWidth(), getWindowHeight() );
		glTextureStorage2D( _gBufferTextures[ 5 ]._id, 1, GL_DEPTH_COMPONENT32F, getWindowWidth(), getWindowHeight() );

		glNamedFramebufferTexture( _gBufferFBO, GL_COLOR_ATTACHMENT0, _gBufferTextures[ 0 ]._id, 1 );
		glNamedFramebufferTexture( _gBufferFBO, GL_COLOR_ATTACHMENT1, _gBufferTextures[ 1 ]._id, 1 );
		glNamedFramebufferTexture( _gBufferFBO, GL_COLOR_ATTACHMENT2, _gBufferTextures[ 2 ]._id, 1 );
		glNamedFramebufferTexture( _gBufferFBO, GL_COLOR_ATTACHMENT3, _gBufferTextures[ 3 ]._id, 1 );
		glNamedFramebufferTexture( _gBufferFBO, GL_COLOR_ATTACHMENT4, _gBufferTextures[ 4 ]._id, 1 );
		glNamedFramebufferTexture( _gBufferFBO, GL_DEPTH_ATTACHMENT, _gBufferTextures[ 5 ]._id, 1 );

		GLenum drawBuffers[] = {
			GL_COLOR_ATTACHMENT0, 
			GL_COLOR_ATTACHMENT1, 
			GL_COLOR_ATTACHMENT2, 
			GL_COLOR_ATTACHMENT3, 
			GL_COLOR_ATTACHMENT4
		};

		glNamedFramebufferDrawBuffers( _gBufferFBO, 5, drawBuffers );

		GLenum status = glCheckNamedFramebufferStatus( _gBufferFBO, GL_FRAMEBUFFER );

		if ( status != GL_FRAMEBUFFER_COMPLETE )
		{
			std::cerr << "G-Buffer FBO is not complete: " << status << std::endl;
		}
	}

	void LabWork6::animate( const float p_deltaTime ) {}

	void LabWork6::render()
	{ 
		glClear( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );

		_updateMatrices();

		_triangleMeshModel.render( program );
	}

	void LabWork6::handleEvents( const SDL_Event & p_event )
	{
		if ( p_event.type == SDL_KEYDOWN )
		{
			switch ( p_event.key.keysym.scancode )
			{
			case SDL_SCANCODE_W: // Front
				_camera.moveFront( _cameraSpeed );
				break;
			case SDL_SCANCODE_S: // Back
				_camera.moveFront( -_cameraSpeed );
				break;
			case SDL_SCANCODE_A: // Left
				_camera.moveRight( -_cameraSpeed );
				break;
			case SDL_SCANCODE_D: // Right
				_camera.moveRight( _cameraSpeed );
				break;
			case SDL_SCANCODE_R: // Up
				_camera.moveUp( _cameraSpeed );
				break;
			case SDL_SCANCODE_F: // Bottom
				_camera.moveUp( -_cameraSpeed );
				break;
			default: break;
			}
		}

		// Rotate when left click + motion (if not on Imgui widget).
		if ( p_event.type == SDL_MOUSEMOTION && p_event.motion.state & SDL_BUTTON_LMASK
			 && !ImGui::GetIO().WantCaptureMouse )
		{
			_camera.rotate( p_event.motion.xrel * _cameraSensitivity, p_event.motion.yrel * _cameraSensitivity );
			_updateMatrices();
		}
	}

	void LabWork6::displayUI()
	{
		ImGui::Begin( "Settings lab work 6" );
		ImGui::Text( "No setting available!" );
		ImGui::End();
	}

} // namespace M3D_ISICG
