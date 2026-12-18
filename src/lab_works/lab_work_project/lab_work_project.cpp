#include "glm/gtc/type_ptr.hpp"
#include "imgui.h"
#include "lab_work_project.hpp"
#include "utils/random.hpp"
#include "utils/read_file.hpp"
#include <iostream>

namespace M3D_ISICG
{
	const std::string LabWorkProject::_shaderFolder = "src/lab_works/lab_work_project/shaders/";

	LabWorkProject::~LabWorkProject()
	{
		glDeleteProgram( _depthPassProgram );
		glDeleteProgram( _pointDepthPassProgram );
		glDeleteProgram( _geometryPassProgram );
		glDeleteProgram( _shadingPassProgram );
		glDeleteProgram( _gammaPassProgram );
		glDeleteProgram( _ssaoPassProgram );
		glDeleteProgram( _ssaoBlurPassProgram );
		glDeleteProgram( _brightPassProgram );
		glDeleteProgram( _blurPassProgram );

		glDeleteFramebuffers( 1, &_depthFboId );
		glDeleteFramebuffers( 1, &_pointDepthFboId );
		glDeleteFramebuffers( 1, &_fboId );
		glDeleteFramebuffers( 1, &_shadingFboId );
		glDeleteFramebuffers( 1, &_ssaoFboId );
		glDeleteFramebuffers( 1, &_ssaoBlurFboId );
		glDeleteFramebuffers( 2, _bloomFboId );

		glDeleteBuffers( 1, &_quadVbo );
		glDeleteBuffers( 1, &_quadEbo );
		glDeleteVertexArrays( 1, &_quadVao );

		glDeleteTextures( 1, &_depthTextureId );
		glDeleteTextures( 1, &_pointDepthTextureId );
		glDeleteTextures( 1, &_gBufferTextures[ 0 ]._id );
		glDeleteTextures( 1, &_gBufferTextures[ 1 ]._id );
		glDeleteTextures( 1, &_gBufferTextures[ 2 ]._id );
		glDeleteTextures( 1, &_gBufferTextures[ 3 ]._id );
		glDeleteTextures( 1, &_gBufferTextures[ 4 ]._id );
		glDeleteTextures( 1, &_gBufferTextures[ 5 ]._id );
		glDeleteTextures( 1, &_shadingTextureId );
		glDeleteTextures( 1, &_ssaoTextureId );
		glDeleteTextures( 1, &_ssaoBlurTextureId );
		glDeleteTextures( 1, &_ssaoNoiseTextureId );
		glDeleteTextures( 2, _bloomTexturesId );

		_triangleMeshModel.cleanGL();
	}

	bool LabWorkProject::init()
	{
		std::cout << "Initializing lab work project..." << std::endl;

		// Set the color used by glClear to clear the color buffer (in render()).
		glClearColor( _bgColor.x, _bgColor.y, _bgColor.z, _bgColor.w );

		glEnable( GL_DEPTH_TEST );

		if ( !_initDepthPassProgram() ) return false;
		_initDepthBuffer();

		if ( !_initPointDepthPassProgram() ) return false;
		_initPointShadowBuffer();

		if ( !_initGeometryPassProgram() ) return false;
		_initGBuffer();

		if ( !_initShadingPassProgram() ) return false;
		_initQuad();

		if ( !_initSSAO() ) return false;

		if ( !_initGammaPassProgram() )return false;
		_initShadingBuffer();

		if ( !_initBloom() ) return false;

		_triangleMeshModel.load( "sponza", "data/models/sponza/sponza.obj" );
		_modelMatrix = glm::scale( _modelMatrix, glm::vec3( 0.003, 0.003, 0.003 ) );

		_camera.setScreenSize( getWindowWidth(), getWindowHeight() );

		std::cout << "Done!" << std::endl;
		return true;
	}

	void LabWorkProject::animate( const float p_deltaTime ) {}

	void LabWorkProject::render()
	{ 
		if ( _usePointShadows && ( _pointShadowsDirty || _pointShadowsEveryFrame ) )
		{
			_pointShadowPass();
			_pointShadowsDirty = false;
		}
		_depthPass();
		_geometryPass();
		if ( _useSSAO ) _ssaoPass();
		_shadingPass();
		if ( _useBloom ) _bloomPass();
		_gammaPass();
	}

	void LabWorkProject::handleEvents( const SDL_Event & p_event )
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

	void LabWorkProject::displayUI()
	{
		ImGui::Begin( "Settings lab work project" );

		ImGui::SliderFloat( "Gamma", &_gamma, 1.f, 3.f );
		ImGui::SliderFloat( "Exposure", &_exposure, 0.1f, 5.f );

		ImGui::Separator();
		ImGui::Checkbox( "SSAO", &_useSSAO );
		ImGui::Checkbox( "Show AO only", &_showAO );
		ImGui::SliderFloat( "AO radius", &_ssaoRadius, 0.05f, 2.f );
		ImGui::SliderFloat( "AO bias", &_ssaoBias, 0.f, 0.1f );
		ImGui::SliderFloat( "AO power", &_ssaoPower, 1.f, 4.f );
		ImGui::ColorEdit3( "Ambient", &_ambientColor.x );

		Mat4f invView	= glm::inverse( _camera.getViewMatrix() );
		Vec3f cameraPos = Vec3f( invView[ 3 ] );

		ImGui::Separator();
		ImGui::Text( "Camera Position" );
		ImGui::Text( "X: %.3f", cameraPos.x );
		ImGui::Text( "Y: %.3f", cameraPos.y );
		ImGui::Text( "Z: %.3f", cameraPos.z );

		ImGui::Separator();
		ImGui::Checkbox( "Shadows", &_useShadows );
		ImGui::SliderFloat( "Shadow bias", &_shadowBias, 0.f, 0.02f, "%.4f" );
		ImGui::SliderFloat3( "Light direction", &_dirLight.direction.x, -1.f, 1.f );

		ImGui::Separator();
		ImGui::Checkbox( "Point shadows", &_usePointShadows );
		ImGui::SliderFloat( "Point shadow bias", &_pointShadowBias, 0.f, 0.3f );
		ImGui::Checkbox( "Re-render point shadows every frame", &_pointShadowsEveryFrame );
		for ( int i = 0; i < NB_POINT_LIGHTS; ++i )
			if ( ImGui::DragFloat3( ( "Light " + std::to_string( i ) ).c_str(), &_pointLights[ i ].position.x, 0.05f ) )
				_pointShadowsDirty = true;


		ImGui::Separator();
		ImGui::Checkbox( "Bloom", &_useBloom );
		if ( _useBloom )
		{
			ImGui::SliderFloat( "Bloom threshold", &_bloomThreshold, 0.1f, 5.0f );
			ImGui::SliderFloat( "Bloom intensity", &_bloomIntensity, 0.0f, 3.0f );
			ImGui::SliderInt( "Bloom iterations", &_bloomBlurIterations, 1, 30 );
		}

		ImGui::End();
	}


	// Private methods

	GLuint LabWorkProject::_createProgram( const std::string & p_vertexFile, const std::string & p_fragmentFile )
	{
		auto compile = [ & ]( const GLenum p_type, const std::string & p_file ) -> GLuint
		{
			const std::string shaderStr	 = readFile( LabWorkProject::_shaderFolder + p_file );
			const GLchar *	  shaderSrc  = shaderStr.c_str();

			const GLuint	  shader = glCreateShader( p_type );

			glShaderSource( shader, 1, &shaderSrc, NULL );

			glCompileShader( shader );

			// Check if compilation is ok.
			GLint compiled;
			glGetShaderiv( shader, GL_COMPILE_STATUS, &compiled );
			if ( !compiled )
			{
				GLchar log[ 1024 ];
				glGetShaderInfoLog( shader, sizeof( log ), NULL, log );
				glDeleteShader( shader );
				std::cerr << "Error compiling " << p_file << " : " << log << std::endl;
				return 0;
			}
			return shader;
		};

		const GLuint vertexShader = compile( GL_VERTEX_SHADER, p_vertexFile );
		const GLuint fragmentShader = compile( GL_FRAGMENT_SHADER, p_fragmentFile );

		if ( vertexShader == 0 || fragmentShader == 0 )
		{
			glDeleteShader( vertexShader );
			glDeleteShader( fragmentShader );
			return 0;
		}

		const GLuint program = glCreateProgram();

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
			glDeleteProgram( program );
			glDeleteShader( vertexShader );
			glDeleteShader( fragmentShader );
			std::cerr << "Error linking program : " << log << std::endl;
			return 0;
		}

		glDeleteShader( vertexShader );
		glDeleteShader( fragmentShader );
		
		return program;
	}

	void LabWorkProject::_updateMatrices()
	{
		const Mat4f mv	= _camera.getViewMatrix() * _modelMatrix;
		const Mat4f mvp = _camera.getProjectionMatrix() * mv;

		glProgramUniformMatrix4fv( _geometryPassProgram, _mvLocation, 1, GL_FALSE, glm::value_ptr( mv ) );
		glProgramUniformMatrix4fv( _geometryPassProgram, _mvpLocation, 1, GL_FALSE, glm::value_ptr( mvp ) );
	}

	void LabWorkProject::_initDepthBuffer()
	{
		glCreateFramebuffers( 1, &_depthFboId );
		glCreateTextures( GL_TEXTURE_2D, 1, &_depthTextureId );
		glTextureStorage2D( _depthTextureId, 1, GL_DEPTH_COMPONENT32F, SHADOW_WIDTH, SHADOW_HEIGHT );

		const float border[] = { 1.f, 1.f, 1.f, 1.f };
		glTextureParameteri( _depthTextureId, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER );
		glTextureParameteri( _depthTextureId, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER );
		glTextureParameterfv( _depthTextureId, GL_TEXTURE_BORDER_COLOR, border );

		glTextureParameteri( _depthTextureId, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
		glTextureParameteri( _depthTextureId, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
		glTextureParameteri( _depthTextureId, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE );
		glTextureParameteri( _depthTextureId, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL );

		glNamedFramebufferTexture( _depthFboId, GL_DEPTH_ATTACHMENT, _depthTextureId, 0 );
		glNamedFramebufferDrawBuffer( _depthFboId, GL_NONE );
		glNamedFramebufferReadBuffer( _depthFboId, GL_NONE );

		if ( glCheckNamedFramebufferStatus( _depthFboId, GL_FRAMEBUFFER ) != GL_FRAMEBUFFER_COMPLETE )
			std::cerr << "Depth frame buffer is not complete" << std::endl;
	}

	bool LabWorkProject::_initDepthPassProgram()
	{
		_depthPassProgram = _createProgram( "depth_pass.vert", "depth_pass.frag" );

		if ( _depthPassProgram == 0 )
			return false;

		_lightMVPLocation = glGetUniformLocation( _depthPassProgram, "uLightMVP" );

		return true;
	}

	void LabWorkProject::_updateLightMatrix()
	{
		const Vec3f dir = glm::normalize( _dirLight.direction );

		const Vec3f eye = _sceneCenter - dir * _sceneRadius;

		const Vec3f up = glm::abs( dir.y ) > 0.99f ? Vec3f( 0.f, 0.f, 1.f ) : Vec3f( 0.f, 1.f, 0.f );

		const Mat4f lightView = glm::lookAt( eye, _sceneCenter, up );
		const Mat4f lightProj
			= glm::ortho( -_sceneRadius, _sceneRadius, -_sceneRadius, _sceneRadius, 0.f, 2.f * _sceneRadius );

		_lightSpaceMatrix = lightProj * lightView;
	}

	void LabWorkProject::_depthPass()
	{
		_updateLightMatrix();

		glViewport( 0, 0, SHADOW_WIDTH, SHADOW_HEIGHT );
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, _depthFboId );
		glEnable( GL_DEPTH_TEST );
		glClear( GL_DEPTH_BUFFER_BIT );

		glUseProgram( _depthPassProgram );

		const Mat4f lightMVP = _lightSpaceMatrix * _modelMatrix;
		glProgramUniformMatrix4fv( _depthPassProgram, _lightMVPLocation, 1, GL_FALSE, glm::value_ptr( lightMVP ) );

		_triangleMeshModel.render( _depthPassProgram );

		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, 0 );
		glViewport( 0, 0, getWindowWidth(), getWindowHeight() );
	}

	void LabWorkProject::_initPointShadowBuffer()
	{
		glCreateFramebuffers( 1, &_pointDepthFboId );
		glCreateTextures( GL_TEXTURE_CUBE_MAP_ARRAY, 1, &_pointDepthTextureId );

		glTextureStorage3D(
			_pointDepthTextureId, 1, GL_DEPTH_COMPONENT32F, POINT_SHADOW_SIZE, POINT_SHADOW_SIZE, 6 * NB_POINT_LIGHTS );

		glTextureParameteri( _pointDepthTextureId, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
		glTextureParameteri( _pointDepthTextureId, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
		glTextureParameteri( _pointDepthTextureId, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
		glTextureParameteri( _pointDepthTextureId, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
		glTextureParameteri( _pointDepthTextureId, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE );

		glNamedFramebufferDrawBuffer( _pointDepthFboId, GL_NONE );
		glNamedFramebufferReadBuffer( _pointDepthFboId, GL_NONE );

		glNamedFramebufferTextureLayer( _pointDepthFboId, GL_DEPTH_ATTACHMENT, _pointDepthTextureId, 0, 0 );

		if ( glCheckNamedFramebufferStatus( _pointDepthFboId, GL_FRAMEBUFFER ) != GL_FRAMEBUFFER_COMPLETE )
		{
			std::cerr << "Point depth frame buffer is not complete" << std::endl;
		}
	}

	bool LabWorkProject::_initPointDepthPassProgram()
	{
		_pointDepthPassProgram = _createProgram( "point_depth_pass.vert", "point_depth_pass.frag" );
		if ( _pointDepthPassProgram == 0 )
			return false;

		_pointDepthLightVPLocation	= glGetUniformLocation( _pointDepthPassProgram, "uLightVP" );
		_pointDepthModelLocation	= glGetUniformLocation( _pointDepthPassProgram, "uModelMatrix" );
		_pointDepthLightPosLocation = glGetUniformLocation( _pointDepthPassProgram, "uLightPos" );
		_pointDepthFarLocation		= glGetUniformLocation( _pointDepthPassProgram, "uFarPlane" );

		return true;
	}

	void LabWorkProject::_pointShadowPass()
	{
		glViewport( 0, 0, POINT_SHADOW_SIZE, POINT_SHADOW_SIZE );
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, _pointDepthFboId );
		glEnable( GL_DEPTH_TEST );
		glUseProgram( _pointDepthPassProgram );

		glProgramUniformMatrix4fv(
			_pointDepthPassProgram, _pointDepthModelLocation, 1, GL_FALSE, glm::value_ptr( _modelMatrix ) );
		glProgramUniform1f( _pointDepthPassProgram, _pointDepthFarLocation, _pointShadowFar );

		const Mat4f proj = glm::perspective( glm::radians( 90.f ), 1.f, 0.1f, _pointShadowFar );

		static const Vec3f dirs[ 6 ] = { Vec3f( 1.f, 0.f, 0.f ),  Vec3f( -1.f, 0.f, 0.f ), Vec3f( 0.f, 1.f, 0.f ),
										 Vec3f( 0.f, -1.f, 0.f ), Vec3f( 0.f, 0.f, 1.f ),  Vec3f( 0.f, 0.f, -1.f ) };
		static const Vec3f ups[ 6 ]	 = { Vec3f( 0.f, -1.f, 0.f ), Vec3f( 0.f, -1.f, 0.f ), Vec3f( 0.f, 0.f, 1.f ),
										 Vec3f( 0.f, 0.f, -1.f ), Vec3f( 0.f, -1.f, 0.f ), Vec3f( 0.f, -1.f, 0.f ) };

		for ( int i = 0; i < NB_POINT_LIGHTS; ++i )
		{
			const Vec3f & pos = _pointLights[ i ].position;
			glProgramUniform3fv( _pointDepthPassProgram, _pointDepthLightPosLocation, 1, glm::value_ptr( pos ) );

			for ( int face = 0; face < 6; ++face )
			{
				glNamedFramebufferTextureLayer(
					_pointDepthFboId, GL_DEPTH_ATTACHMENT, _pointDepthTextureId, 0, 6 * i + face );
				glClear( GL_DEPTH_BUFFER_BIT );

				const Mat4f lightVP = proj * glm::lookAt( pos, pos + dirs[ face ], ups[ face ] );
				glProgramUniformMatrix4fv(
					_pointDepthPassProgram, _pointDepthLightVPLocation, 1, GL_FALSE, glm::value_ptr( lightVP ) );
				_triangleMeshModel.render( _pointDepthPassProgram );
			}
		}

		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, 0 );
		glViewport( 0, 0, getWindowWidth(), getWindowHeight() );
	}

	void LabWorkProject::_initGBuffer()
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

	void LabWorkProject::_initQuad()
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

	void LabWorkProject::_drawQuad()
	{
		glBindVertexArray( _quadVao );
		glDrawElements( GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0 );
		glBindVertexArray( 0 );
	}

	bool LabWorkProject::_initGeometryPassProgram()
	{	
		_geometryPassProgram = _createProgram( "geometry_pass.vert", "geometry_pass.frag" );

		if ( _geometryPassProgram == 0 ) return false;

		_mvpLocation = glGetUniformLocation( _geometryPassProgram, "uMVPMatrix" );
		_mvLocation	= glGetUniformLocation( _geometryPassProgram, "uMVMatrix" );

		return true;
	}

	void LabWorkProject::_geometryPass()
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

	void LabWorkProject::_initAOBuffers( GLuint & p_fbo, GLuint & p_texture )
	{
		glCreateFramebuffers( 1, &p_fbo );
		glCreateTextures( GL_TEXTURE_2D, 1, &p_texture );
		glTextureStorage2D( p_texture, 1, GL_R16F, getWindowWidth(), getWindowHeight() );

		glNamedFramebufferTexture( p_fbo, GL_COLOR_ATTACHMENT0, p_texture, 0 );
		const GLenum drawBuffer = GL_COLOR_ATTACHMENT0;
		glNamedFramebufferDrawBuffers( p_fbo, 1, &drawBuffer );

		if ( glCheckNamedFramebufferStatus( p_fbo, GL_FRAMEBUFFER ) != GL_FRAMEBUFFER_COMPLETE )
			std::cerr << "SSAO frame buffer is not complete" << std::endl;
	}

	void LabWorkProject::_initSSAOKernel()
	{
		_ssaoKernel.resize( SSAO_KERNEL_SIZE );
		for ( int i = 0; i < SSAO_KERNEL_SIZE; ++i )
		{
			Vec3f sample( getRandomFloat() * 2.f - 1.f, getRandomFloat() * 2.f - 1.f, getRandomFloat() );
			sample = glm::normalize( sample ) * getRandomFloat();

			float scale = float( i ) / float( SSAO_KERNEL_SIZE );
			scale		= glm::mix( 0.1f, 1.f, scale * scale );

			_ssaoKernel[ i ] = sample * scale;
		}
	}

	void LabWorkProject::_initSSAONoise()
	{
		std::vector<Vec2f> noise( 16 );
		for ( Vec2f & n : noise )
			n = Vec2f( getRandomFloat() * 2.f - 1.f, getRandomFloat() * 2.f - 1.f );

		glCreateTextures( GL_TEXTURE_2D, 1, &_ssaoNoiseTextureId );
		glTextureStorage2D( _ssaoNoiseTextureId, 1, GL_RG32F, 4, 4 );
		glTextureSubImage2D( _ssaoNoiseTextureId, 0, 0, 0, 4, 4, GL_RG, GL_FLOAT, noise.data() );
	}

	bool LabWorkProject::_initSSAO()
	{
		_ssaoPassProgram	 = _createProgram( "shading_pass.vert", "ssao_pass.frag" );
		_ssaoBlurPassProgram = _createProgram( "shading_pass.vert", "ssao_blur_pass.frag" );

		if ( _ssaoPassProgram == 0 || _ssaoBlurPassProgram == 0 ) return false;

		_ssaoKernelLocation		= glGetUniformLocation( _ssaoPassProgram, "uKernel" );
		_ssaoProjectionLocation = glGetUniformLocation( _ssaoPassProgram, "uProjection" );
		_ssaoRadiusLocation		= glGetUniformLocation( _ssaoPassProgram, "uRadius" );
		_ssaoBiasLocation		= glGetUniformLocation( _ssaoPassProgram, "uBias" );
		_ssaoPowerLocation		= glGetUniformLocation( _ssaoPassProgram, "uPower" );

		_initSSAOKernel();
		_initSSAONoise();
		_initAOBuffers( _ssaoFboId, _ssaoTextureId );
		_initAOBuffers( _ssaoBlurFboId, _ssaoBlurTextureId );

		glProgramUniform3fv(_ssaoPassProgram, _ssaoKernelLocation, SSAO_KERNEL_SIZE, glm::value_ptr( _ssaoKernel[ 0 ] ) );
		
		return true;
	}

	void LabWorkProject::_ssaoPass()
	{
		glDisable( GL_DEPTH_TEST );

		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, _ssaoFboId );
		glUseProgram( _ssaoPassProgram );

		glProgramUniformMatrix4fv(
			_ssaoPassProgram, _ssaoProjectionLocation, 1, GL_FALSE, glm::value_ptr( _camera.getProjectionMatrix() ) );
		glProgramUniform1f( _ssaoPassProgram, _ssaoRadiusLocation, _ssaoRadius );
		glProgramUniform1f( _ssaoPassProgram, _ssaoBiasLocation, _ssaoBias );
		glProgramUniform1f( _ssaoPassProgram, _ssaoPowerLocation, _ssaoPower );

		glBindTextureUnit( 0, _gBufferTextures[ 0 ]._id );
		glBindTextureUnit( 1, _gBufferTextures[ 1 ]._id );
		glBindTextureUnit( 2, _ssaoNoiseTextureId );
		_drawQuad();

		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, _ssaoBlurFboId );
		glUseProgram( _ssaoBlurPassProgram );
		glBindTextureUnit( 0, _ssaoTextureId );
		_drawQuad();
	}

		void LabWorkProject::_initShadingBuffer()
	{
		glCreateFramebuffers( 1, &_shadingFboId );

		glCreateTextures( GL_TEXTURE_2D, 1, &_shadingTextureId );
		glTextureStorage2D( _shadingTextureId, 1, GL_RGBA32F, getWindowWidth(), getWindowHeight() );

		glNamedFramebufferTexture( _shadingFboId, GL_COLOR_ATTACHMENT0, _shadingTextureId, 0 );
		const GLenum drawBuffer = GL_COLOR_ATTACHMENT0;
		glNamedFramebufferDrawBuffers( _shadingFboId, 1, &drawBuffer );

		if ( glCheckNamedFramebufferStatus( _shadingFboId, GL_FRAMEBUFFER ) != GL_FRAMEBUFFER_COMPLETE )
		{
			std::cerr << "Shading frame buffer is not complete" << std::endl;
		}
	}

	bool LabWorkProject::_initShadingPassProgram()
	{
		_shadingPassProgram = _createProgram( "shading_pass.vert", "shading_pass.frag" );

		if ( _shadingPassProgram == 0 ) return false;

		_viewToLightLocation = glGetUniformLocation( _shadingPassProgram, "uViewToLightClip" );
		_useShadowsLocation	 = glGetUniformLocation( _shadingPassProgram, "uUseShadows" );
		_shadowBiasLocation	 = glGetUniformLocation( _shadingPassProgram, "uShadowBias" );

		_invViewLocation		 = glGetUniformLocation( _shadingPassProgram, "uInvView" );
		_usePointShadowsLocation = glGetUniformLocation( _shadingPassProgram, "uUsePointShadows" );
		_pointShadowFarLocation	 = glGetUniformLocation( _shadingPassProgram, "uPointShadowFar" );
		_pointShadowBiasLocation = glGetUniformLocation( _shadingPassProgram, "uPointShadowBias" );

		_useSSAOLocation = glGetUniformLocation( _shadingPassProgram, "uUseSSAO" );
		_showAOLocation	 = glGetUniformLocation( _shadingPassProgram, "uShowAO" );
		_ambientColorLocation = glGetUniformLocation( _shadingPassProgram, "uAmbient" );

		return true;
	}

	void LabWorkProject::_shadingPass()
	{
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, _shadingFboId );
		glDisable( GL_DEPTH_TEST );
		glClearColor( _bgColor.x, _bgColor.y, _bgColor.z, _bgColor.w );
		glClear( GL_COLOR_BUFFER_BIT );

		glUseProgram( _shadingPassProgram );

		const Mat4f & view = _camera.getViewMatrix();
		const Mat4f	invView	  = glm::inverse( view );
		const Mat4f viewToLight = _lightSpaceMatrix * invView;

		Vec3f dir = glm::normalize( Vec3f( view * Vec4f( _dirLight.direction, 0.f ) ) );

		GLint directionLocation = glGetUniformLocation( _shadingPassProgram, "uDirLight.direction" );
		GLint diffuseLocation	 = glGetUniformLocation( _shadingPassProgram, "uDirLight.diffuse" );
		GLint specularLocation	 = glGetUniformLocation( _shadingPassProgram, "uDirLight.specular" );

		glProgramUniform3fv( _shadingPassProgram, directionLocation, 1, glm::value_ptr( dir ) );
		glProgramUniform3fv( _shadingPassProgram, diffuseLocation, 1, glm::value_ptr( _dirLight.diffuse ) );
		glProgramUniform3fv( _shadingPassProgram, specularLocation, 1, glm::value_ptr( _dirLight.specular ) );
		glProgramUniformMatrix4fv( _shadingPassProgram, _viewToLightLocation, 1, GL_FALSE, glm::value_ptr( viewToLight ) );
		glProgramUniformMatrix4fv( _shadingPassProgram, _invViewLocation, 1, GL_FALSE, glm::value_ptr( invView ) );
		glProgramUniform3fv( _shadingPassProgram, _ambientColorLocation, 1, glm::value_ptr( _ambientColor ) );

		for ( int i = 0; i < NB_POINT_LIGHTS; ++i )
		{
			const std::string base = "uPointLights[" + std::to_string( i ) + "].";
			Vec3f pos = Vec3f( view * Vec4f( _pointLights[ i ].position, 1.f ) );

			GLint positionLocation	= glGetUniformLocation( _shadingPassProgram, ( base + "position" ).c_str() );
			diffuseLocation			= glGetUniformLocation( _shadingPassProgram, ( base + "diffuse" ).c_str() );
			specularLocation		= glGetUniformLocation( _shadingPassProgram, ( base + "specular" ).c_str() );
			GLint constantLocation	= glGetUniformLocation( _shadingPassProgram, ( base + "constant" ).c_str() );
			GLint linearLocation	= glGetUniformLocation( _shadingPassProgram, ( base + "linear" ).c_str() );
			GLint quadraticLocation = glGetUniformLocation( _shadingPassProgram, ( base + "quadratic" ).c_str() );

			glProgramUniform3fv( _shadingPassProgram, positionLocation, 1, glm::value_ptr( pos ) );
			glProgramUniform3fv( _shadingPassProgram, diffuseLocation, 1, glm::value_ptr( _pointLights[ i ].diffuse ) );
			glProgramUniform3fv( _shadingPassProgram, specularLocation, 1, glm::value_ptr( _pointLights[ i ].specular ) );
			glProgramUniform1f( _shadingPassProgram, constantLocation, _pointLights[ i ].constant );
			glProgramUniform1f( _shadingPassProgram, linearLocation, _pointLights[ i ].linear );
			glProgramUniform1f( _shadingPassProgram, quadraticLocation, _pointLights[ i ].quadratic );
		}

		glProgramUniform1i( _shadingPassProgram, _useShadowsLocation, _useShadows );
		glProgramUniform1f( _shadingPassProgram, _shadowBiasLocation, _shadowBias );
		glProgramUniform1i( _shadingPassProgram, _useSSAOLocation, _useSSAO );
		glProgramUniform1i( _shadingPassProgram, _showAOLocation, _showAO );

		glProgramUniform1i( _shadingPassProgram, _usePointShadowsLocation, _usePointShadows );
		glProgramUniform1f( _shadingPassProgram, _pointShadowFarLocation, _pointShadowFar );
		glProgramUniform1f( _shadingPassProgram, _pointShadowBiasLocation, _pointShadowBias );

		glBindTextureUnit( 0, _gBufferTextures[ 0 ]._id );
		glBindTextureUnit( 1, _gBufferTextures[ 1 ]._id );
		glBindTextureUnit( 2, _gBufferTextures[ 2 ]._id );
		glBindTextureUnit( 3, _gBufferTextures[ 3 ]._id );
		glBindTextureUnit( 4, _gBufferTextures[ 4 ]._id );
		glBindTextureUnit( 5, _ssaoBlurTextureId );
		glBindTextureUnit( 6, _depthTextureId );
		glBindTextureUnit( 7, _pointDepthTextureId );

		_drawQuad();
	}

	void LabWorkProject::_initBloomBuffers()
	{
		for ( int i = 0; i < 2; ++i )
		{
			glCreateFramebuffers( 1, &_bloomFboId[ i ] );

			glCreateTextures( GL_TEXTURE_2D, 1, &_bloomTexturesId[ i ] );
			glTextureStorage2D( _bloomTexturesId[ i ], 1, GL_RGBA32F, getWindowWidth(), getWindowHeight() );

			glNamedFramebufferTexture( _bloomFboId[ i ], GL_COLOR_ATTACHMENT0, _bloomTexturesId[ i ], 0 );
			const GLenum drawBuffer = GL_COLOR_ATTACHMENT0;
			glNamedFramebufferDrawBuffers( _bloomFboId[ i ], 1, &drawBuffer );

			if ( glCheckNamedFramebufferStatus( _bloomFboId[ i ], GL_FRAMEBUFFER ) != GL_FRAMEBUFFER_COMPLETE )
			{
				std::cerr << "Bloom framebuffer is not complete" << std::endl;
			}
		}
	}

	bool LabWorkProject::_initBloom()
	{
		_brightPassProgram = _createProgram( "shading_pass.vert", "bright_pass.frag" );
		_blurPassProgram = _createProgram( "shading_pass.vert", "gaussian_blur.frag" );

		if ( _brightPassProgram == 0 || _blurPassProgram == 0 )
		{
			return false;
		}

		_brightThresholdLocation = glGetUniformLocation( _brightPassProgram, "uThreshold" );
		_blurDirectionLocation = glGetUniformLocation( _blurPassProgram, "uDirection" );

		_initBloomBuffers();

		return true;
	}

	void LabWorkProject::_brightPass()
	{
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, _bloomFboId[ 0 ] );

		glViewport( 0, 0, getWindowWidth(), getWindowHeight() );

		glDisable( GL_DEPTH_TEST );

		glUseProgram( _brightPassProgram );

		glProgramUniform1f( _brightPassProgram, _brightThresholdLocation, _bloomThreshold );

		glBindTextureUnit( 0, _shadingTextureId );

		_drawQuad();
	}

	void LabWorkProject::_blurPass()
	{
		bool horizontal = true;

		int sourceIndex = 0;

		for ( int i = 0; i < _bloomBlurIterations; ++i )
		{
			int targetIndex = horizontal ? 1 : 0;

			glBindFramebuffer( GL_DRAW_FRAMEBUFFER, _bloomFboId[ targetIndex ] );

			glUseProgram( _blurPassProgram );

			glProgramUniform2i( _blurPassProgram, _blurDirectionLocation, horizontal ? 1 : 0, horizontal ? 0 : 1 );

			glBindTextureUnit( 0, _bloomTexturesId[ sourceIndex ] );

			_drawQuad();

			sourceIndex = targetIndex;

			horizontal = !horizontal;
		}

		_bloomFinalIndex = sourceIndex;
	}

	void LabWorkProject::_bloomPass()
	{
		_brightPass();
		_blurPass();
	}

	bool LabWorkProject::_initGammaPassProgram()
	{
		_gammaPassProgram = _createProgram( "shading_pass.vert", "gamma_pass.frag" );

		if ( _gammaPassProgram == 0 ) return false;

		_gammaLocation = glGetUniformLocation( _gammaPassProgram, "uGamma" );
		_exposureLocation = glGetUniformLocation( _gammaPassProgram, "uExposure" );

		_useBloomLocation = glGetUniformLocation( _gammaPassProgram, "uUseBloom" );
		_bloomIntensityLocation = glGetUniformLocation( _gammaPassProgram, "uBloomIntensity" );

		return true;
	}

	void LabWorkProject::_gammaPass()
	{
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, 0 );
		glDisable( GL_DEPTH_TEST );

		glUseProgram( _gammaPassProgram );
		glProgramUniform1f( _gammaPassProgram, _gammaLocation, _gamma );
		glProgramUniform1f( _gammaPassProgram, _exposureLocation, _exposure );
		glProgramUniform1i( _gammaPassProgram, _useBloomLocation, _useBloom );
		glProgramUniform1f( _gammaPassProgram, _bloomIntensityLocation, _bloomIntensity );

		glBindTextureUnit( 0, _shadingTextureId );
		glBindTextureUnit( 1, _bloomTexturesId[ _bloomFinalIndex ] );

		_drawQuad();
	}

} // namespace M3D_ISICG
