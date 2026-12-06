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
		glDeleteProgram( _geometryPassProgram );
		glDeleteProgram( _shadingPassProgram );
		glDeleteProgram( _gammaPassProgram );

		glDeleteFramebuffers( 1, &_shadingFboId );
		glDeleteFramebuffers( 1, &_fboId );

		glDeleteBuffers( 1, &_quadVbo );
		glDeleteBuffers( 1, &_quadEbo );
		glDeleteVertexArrays( 1, &_quadVao );

		glDeleteTextures( 1, &_gBufferTextures[ 0 ]._id );
		glDeleteTextures( 1, &_gBufferTextures[ 1 ]._id );
		glDeleteTextures( 1, &_gBufferTextures[ 2 ]._id );
		glDeleteTextures( 1, &_gBufferTextures[ 3 ]._id );
		glDeleteTextures( 1, &_gBufferTextures[ 4 ]._id );
		glDeleteTextures( 1, &_gBufferTextures[ 5 ]._id );
		glDeleteTextures( 1, &_shadingTextureId );

		_triangleMeshModel.cleanGL();
	}

	bool LabWork6::init()
	{
		std::cout << "Initializing lab work 6..." << std::endl;

		// Set the color used by glClear to clear the color buffer (in render()).
		glClearColor( _bgColor.x, _bgColor.y, _bgColor.z, _bgColor.w );

		glEnable( GL_DEPTH_TEST );

		if ( !_initGeometryPassProgram() ) return false;
		_initGBuffer();

		if ( !_initShadingPassProgram() ) return false;
		_initQuad();

		if ( !_initGammaPassProgram() ) return false;
		_initShadingFBO();

		_triangleMeshModel.load( "sponza", "data/models/sponza/sponza.obj" );
		_modelMatrix = glm::scale( _modelMatrix, glm::vec3( 0.003, 0.003, 0.003 ) );

		_camera.setScreenSize( getWindowWidth(), getWindowHeight() );

		std::cout << "Done!" << std::endl;
		return true;
	}

	void LabWork6::animate( const float p_deltaTime ) {}

	void LabWork6::render()
	{ 
		_geometryPass();
		_shadingPass();
		_gammaPass();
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
		ImGui::SliderFloat( "Gamma", &_gamma, 1.f, 3.f );
		ImGui::End();
	}


	// Private methods

	void LabWork6::_updateMatrices()
	{
		const Mat4f mv	= _camera.getViewMatrix() * _modelMatrix;
		const Mat4f mvp = _camera.getProjectionMatrix() * mv;

		glProgramUniformMatrix4fv( _geometryPassProgram, _mvLocation, 1, GL_FALSE, glm::value_ptr( mv ) );
		glProgramUniformMatrix4fv( _geometryPassProgram, _mvpLocation, 1, GL_FALSE, glm::value_ptr( mvp ) );
	}

	void LabWork6::_initGBuffer()
	{
		glCreateFramebuffers( 1, &_fboId );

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

		glNamedFramebufferTexture( _fboId, GL_COLOR_ATTACHMENT0, _gBufferTextures[ 0 ]._id, 0 );
		glNamedFramebufferTexture( _fboId, GL_COLOR_ATTACHMENT1, _gBufferTextures[ 1 ]._id, 0 );
		glNamedFramebufferTexture( _fboId, GL_COLOR_ATTACHMENT2, _gBufferTextures[ 2 ]._id, 0 );
		glNamedFramebufferTexture( _fboId, GL_COLOR_ATTACHMENT3, _gBufferTextures[ 3 ]._id, 0 );
		glNamedFramebufferTexture( _fboId, GL_COLOR_ATTACHMENT4, _gBufferTextures[ 4 ]._id, 0 );
		glNamedFramebufferTexture( _fboId, GL_DEPTH_ATTACHMENT, _gBufferTextures[ 5 ]._id, 0 );

		GLenum drawBuffers[] = {
			GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2, GL_COLOR_ATTACHMENT3, GL_COLOR_ATTACHMENT4
		};

		glNamedFramebufferDrawBuffers( _fboId, 5, drawBuffers );

		GLenum status = glCheckNamedFramebufferStatus( _fboId, GL_FRAMEBUFFER );

		if ( status != GL_FRAMEBUFFER_COMPLETE )
		{
			std::cerr << "Frame Buffer is not complete: " << status << std::endl;
		}
	}

	void LabWork6::_initQuad()
	{
		const std::vector<Vec2f> vertices
			= { Vec2f( -1.f, -1.f ), Vec2f( 1.f, -1.f ), Vec2f( 1.f, 1.f ), Vec2f( -1.f, 1.f ) };
		const std::vector<unsigned int> indices = { 0, 1, 2, 0, 2, 3 };

		glCreateBuffers( 1, &_quadVbo );
		glCreateBuffers( 1, &_quadEbo );
		glNamedBufferData( _quadVbo, vertices.size() * sizeof( Vec2f ), vertices.data(), GL_STATIC_DRAW );
		glNamedBufferData( _quadEbo, indices.size() * sizeof( unsigned int ), indices.data(), GL_STATIC_DRAW );

		glCreateVertexArrays( 1, &_quadVao );
		glEnableVertexArrayAttrib( _quadVao, 0 );
		glVertexArrayAttribFormat( _quadVao, 0, 2, GL_FLOAT, GL_FALSE, 0 );
		glVertexArrayVertexBuffer( _quadVao, 0, _quadVbo, 0, sizeof( Vec2f ) );
		glVertexArrayAttribBinding( _quadVao, 0, 0 );
		glVertexArrayElementBuffer( _quadVao, _quadEbo );
	}

	bool LabWork6::_initGeometryPassProgram()
	{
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

		_geometryPassProgram = glCreateProgram();

		glAttachShader( _geometryPassProgram, vertexShader );
		glAttachShader( _geometryPassProgram, fragmentShader );

		glLinkProgram( _geometryPassProgram );

		// Check if link is ok.
		GLint linked;
		glGetProgramiv( _geometryPassProgram, GL_LINK_STATUS, &linked );
		if ( !linked )
		{
			GLchar log[ 1024 ];
			glGetProgramInfoLog( _geometryPassProgram, sizeof( log ), NULL, log );
			std ::cerr << " Error linking GeometryPassProgram : " << log << std ::endl;
			return false;
		}

		glDeleteShader( vertexShader );
		glDeleteShader( fragmentShader );

		_mvpLocation = glGetUniformLocation( _geometryPassProgram, "uMVPMatrix" );
		_mvLocation	= glGetUniformLocation( _geometryPassProgram, "uMVMatrix" );

		return true;
	}

	void LabWork6::_geometryPass()
	{
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, _fboId );
		glEnable( GL_DEPTH_TEST );
		glClearColor( 0.f, 0.f, 0.f, 0.f );
		glClear( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );

		glUseProgram( _geometryPassProgram );
		_updateMatrices();
		_triangleMeshModel.render( _geometryPassProgram );

		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, 0 );
	}

	bool LabWork6::_initShadingPassProgram()
	{
		const std::string vertexShaderStr	= readFile( _shaderFolder + "shading_pass.vert" );
		const std::string fragmentShaderStr = readFile( _shaderFolder + "shading_pass.frag" );
		const GLchar *	  vSrc				= vertexShaderStr.c_str();
		const GLchar *	  fSrc				= fragmentShaderStr.c_str();

		GLuint vertexShader	  = glCreateShader( GL_VERTEX_SHADER );
		GLuint fragmentShader = glCreateShader( GL_FRAGMENT_SHADER );

		glShaderSource( vertexShader, 1, &vSrc, NULL );
		glShaderSource( fragmentShader, 1, &fSrc, NULL );
		glCompileShader( vertexShader );
		glCompileShader( fragmentShader );

		GLint compiled;
		glGetShaderiv( vertexShader, GL_COMPILE_STATUS, &compiled );
		if ( !compiled )
		{
			GLchar log[ 1024 ];
			glGetShaderInfoLog( vertexShader, sizeof( log ), NULL, log );
			glDeleteShader( vertexShader );
			glDeleteShader( fragmentShader );
			std::cerr << " Error compiling vertex shader : " << log << std::endl;
			return false;
		}

		glGetShaderiv( fragmentShader, GL_COMPILE_STATUS, &compiled );
		if ( !compiled )
		{
			GLchar log[ 1024 ];
			glGetShaderInfoLog( fragmentShader, sizeof( log ), NULL, log );
			glDeleteShader( vertexShader );
			glDeleteShader( fragmentShader );
			std::cerr << " Error compiling fragment shader : " << log << std::endl;
			return false;
		}

		_shadingPassProgram = glCreateProgram();

		glAttachShader( _shadingPassProgram, vertexShader );
		glAttachShader( _shadingPassProgram, fragmentShader );

		glLinkProgram( _shadingPassProgram );

		GLint linked;
		glGetProgramiv( _shadingPassProgram, GL_LINK_STATUS, &linked );
		if ( !linked )
		{
			GLchar log[ 1024 ];
			glGetProgramInfoLog( _shadingPassProgram, sizeof( log ), NULL, log );
			std::cerr << " Error linking ShadingPassProgram : " << log << std::endl;
			return false;
		}

		glDeleteShader( vertexShader );
		glDeleteShader( fragmentShader );

		_lightLocation = glGetUniformLocation( _shadingPassProgram, "uLightPosition" );

		return true;
	}

	void LabWork6::_shadingPass()
	{
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, _shadingFboId );
		glDisable( GL_DEPTH_TEST );
		glClearColor( _bgColor.x, _bgColor.y, _bgColor.z, _bgColor.w );
		glClear( GL_COLOR_BUFFER_BIT );

		glUseProgram( _shadingPassProgram );

		// const Vec3f light = Vec3f( _camera.getViewMatrix() * _modelMatrix * Vec4f( _lightPosition, 1.f ) );
		// glProgramUniform3fv( _shadingPassProgram, _lightLocation, 1, glm::value_ptr( light ) );

		glBindTextureUnit( 0, _gBufferTextures[ 0 ]._id );
		glBindTextureUnit( 1, _gBufferTextures[ 1 ]._id );
		glBindTextureUnit( 2, _gBufferTextures[ 2 ]._id );
		glBindTextureUnit( 3, _gBufferTextures[ 3 ]._id );
		glBindTextureUnit( 4, _gBufferTextures[ 4 ]._id );

		glBindVertexArray( _quadVao );
		glDrawElements( GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0 );
		glBindVertexArray( 0 );
	}

	void LabWork6::_initShadingFBO()
	{
		glCreateFramebuffers( 1, &_shadingFboId );

		glCreateTextures( GL_TEXTURE_2D, 1, &_shadingTextureId );
		glTextureStorage2D( _shadingTextureId, 1, GL_RGBA32F, getWindowWidth(), getWindowHeight() );

		glNamedFramebufferTexture( _shadingFboId, GL_COLOR_ATTACHMENT0, _shadingTextureId, 0 );
		const GLenum drawBuffer = GL_COLOR_ATTACHMENT0;
		glNamedFramebufferDrawBuffers( _shadingFboId, 1, &drawBuffer );

		if (glCheckNamedFramebufferStatus(_shadingFboId, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
		{
			std::cerr << "Shading frame buffer is not complete" << std::endl;
		}
	}

	bool LabWork6::_initGammaPassProgram()
	{
		const std::string vertexShaderStr	= readFile( _shaderFolder + "shading_pass.vert" );
		const std::string fragmentShaderStr = readFile( _shaderFolder + "gamma_pass.frag" );
		const GLchar *	  vSrc				= vertexShaderStr.c_str();
		const GLchar *	  fSrc				= fragmentShaderStr.c_str();

		GLuint vertexShader	  = glCreateShader( GL_VERTEX_SHADER );
		GLuint fragmentShader = glCreateShader( GL_FRAGMENT_SHADER );

		glShaderSource( vertexShader, 1, &vSrc, NULL );
		glShaderSource( fragmentShader, 1, &fSrc, NULL );
		glCompileShader( vertexShader );
		glCompileShader( fragmentShader );

		GLint compiled;
		glGetShaderiv( vertexShader, GL_COMPILE_STATUS, &compiled );
		if ( !compiled )
		{
			GLchar log[ 1024 ];
			glGetShaderInfoLog( vertexShader, sizeof( log ), NULL, log );
			glDeleteShader( vertexShader );
			glDeleteShader( fragmentShader );
			std::cerr << " Error compiling vertex shader : " << log << std::endl;
			return false;
		}

		glGetShaderiv( fragmentShader, GL_COMPILE_STATUS, &compiled );
		if ( !compiled )
		{
			GLchar log[ 1024 ];
			glGetShaderInfoLog( fragmentShader, sizeof( log ), NULL, log );
			glDeleteShader( vertexShader );
			glDeleteShader( fragmentShader );
			std::cerr << " Error compiling fragment shader : " << log << std::endl;
			return false;
		}

		_gammaPassProgram = glCreateProgram();

		glAttachShader( _gammaPassProgram, vertexShader );
		glAttachShader( _gammaPassProgram, fragmentShader );

		glLinkProgram( _gammaPassProgram );

		GLint linked;
		glGetProgramiv( _gammaPassProgram, GL_LINK_STATUS, &linked );
		if ( !linked )
		{
			GLchar log[ 1024 ];
			glGetProgramInfoLog( _gammaPassProgram, sizeof( log ), NULL, log );
			std::cerr << " Error linking ShadingPassProgram : " << log << std::endl;
			return false;
		}

		glDeleteShader( vertexShader );
		glDeleteShader( fragmentShader );

		_gammaLocation = glGetUniformLocation( _gammaPassProgram, "uGamma" );

		return true;
	}

	void LabWork6::_gammaPass()
	{
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, 0 );
		glDisable( GL_DEPTH_TEST );

		glUseProgram( _gammaPassProgram );
		glProgramUniform1f( _gammaPassProgram, _gammaLocation, _gamma );

		glBindTextureUnit( 0, _shadingTextureId );

		glBindVertexArray( _quadVao );
		glDrawElements( GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0 );
		glBindVertexArray( 0 );
	}

} // namespace M3D_ISICG
