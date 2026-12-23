#ifndef __LAB_WORK_PROJECT_HPP__
#define __LAB_WORK_PROJECT_HPP__

#include "GL/gl3w.h"
#include "common/base_lab_work.hpp"
#include "common/camera.hpp"
#include "common/models/triangle_mesh_model.hpp"
#include "define.hpp"
#include <vector>
#include "skybox/hosek_wilkie_sky.hpp"

namespace M3D_ISICG
{
	class LabWorkProject : public BaseLabWork
	{
	  public:
		LabWorkProject() : BaseLabWork() {}
		~LabWorkProject();

		static const std::string _shaderFolder;

		bool init() override;
		void animate( const float p_deltaTime ) override;
		void render() override;
		void handleEvents( const SDL_Event & p_event ) override;
		void displayUI() override;

	  private:

		// ================ Scene data.
		GLuint _createProgram( const std::string & p_vertexFile, const std::string & p_fragmentFile );
		void   _drawQuad();

		void _updateMatrices();

		void _initDepthBuffer();
		bool _initDepthPassProgram();
		void _updateLightMatrix();
		void _depthPass();

		void _initPointShadowBuffer();
		bool _initPointDepthPassProgram();
		void _pointShadowPass();

		void _initGBuffer();
		void _initQuad();

		bool _initGeometryPassProgram();
		void _geometryPass();

		bool _initShadingPassProgram();
		void _uploadDirLight( const Mat4f & view );
		void _uploadPointsLights( const Mat4f & view );
		void _uploadSkyUniforms();
		void _shadingPass();

		void _initShadingBuffer();
		bool _initGammaPassProgram();
		void _gammaPass();

		void _createColorTarget( GLuint & p_fbo, GLuint & p_texture, const GLenum p_format );
		bool _initSSAO();
		void _initSSAOKernel();
		void _initSSAONoise();
		void _ssaoPass();

		bool _initBloom();
		void _brightPass();
		void _blurPass();
		void _bloomPass();

		bool _initFXAA();
		void _fxaaPass();

		void _updateSky();

		TriangleMeshModel _triangleMeshModel;
		Camera			  _camera;
		Mat4f			  _modelMatrix = MAT4F_ID;
		HosekWilkieSky	  _sky;

		// ================

		// ================ GL data.
		GLuint _geometryPassProgram   = GL_INVALID_INDEX;
		GLuint _shadingPassProgram	  = GL_INVALID_INDEX;
		GLuint _gammaPassProgram	  = GL_INVALID_INDEX;
		GLuint _ssaoPassProgram		  = GL_INVALID_INDEX;
		GLuint _ssaoBlurPassProgram	  = GL_INVALID_INDEX;
		GLuint _depthPassProgram	  = GL_INVALID_INDEX;
		GLuint _pointDepthPassProgram = GL_INVALID_INDEX;
		GLuint _brightPassProgram	  = GL_INVALID_INDEX;
		GLuint _blurPassProgram		  = GL_INVALID_INDEX;
		GLuint _fxaaPassProgram		  = GL_INVALID_INDEX;

		GLint  _mvpLocation			  = -1;
		GLint  _mvLocation			  = -1;

		GLint  _gammaLocation		  = -1;
		GLint  _exposureLocation	  = -1;

		GLint _ssaoKernelLocation	  = -1;
		GLint _ssaoProjectionLocation = -1;
		GLint _ssaoRadiusLocation	  = -1;
		GLint _ssaoBiasLocation		  = -1;
		GLint _ssaoPowerLocation	  = -1;
		GLint _useSSAOLocation		  = -1;
		GLint _showAOLocation		  = -1;
		GLint _ambientSkyLocation     = -1;
		GLint _ambientGroundLocation  = -1;

		GLint _lightMVPLocation	   = -1;
		GLint _viewToLightLocation = -1;
		GLint _useShadowsLocation  = -1;
		GLint _shadowBiasLocation  = -1;

		GLint _pointDepthLightVPLocation  = -1;
		GLint _pointDepthModelLocation	  = -1;
		GLint _pointDepthLightPosLocation = -1;
		GLint _pointDepthFarLocation	  = -1;

		GLint _dirDirectionLocation	   = -1;
		GLint _dirDiffuseLocation	   = -1;
		GLint _dirSpecularLocation	   = -1;
		GLint _invViewLocation		   = -1;
		GLint _usePointShadowsLocation = -1;
		GLint _pointShadowFarLocation  = -1;
		GLint _pointShadowBiasLocation = -1;

		GLint _brightThresholdLocation = -1;
		GLint _brightSkyThresholdLocation = -1;
		GLint _blurDirectionLocation   = -1;
		GLint _useBloomLocation		  = -1;
		GLint _bloomIntensityLocation = -1;

		GLint _fxaaThresholdMinLocation = -1;
		GLint _fxaaThresholdMaxLocation = -1;
		GLint _fxaaSubpixelLocation		= -1;
		GLint _fxaaShowEdgesLocation	= -1;

		GLint _invProjLocation		= -1;
		GLint _skyCoeffsLocation	= -1;
		GLint _skyRadianceLocation	= -1;
		GLint _sunDirLocation		= -1;
		GLint _skyFadeLocation		= -1;
		GLint _skyIntensityLocation = -1;
		GLint _sunDiscColorLocation = -1;

		GLuint _fboId				= 0;
		GLuint _shadingFboId		= 0;
		GLuint _ssaoFboId			= 0;
		GLuint _ssaoBlurFboId		= 0;
		GLuint _depthFboId			= 0;
		GLuint _pointDepthFboId		= 0;
		GLuint _bloomFboId[ 2 ]		= { 0, 0 }; // horizontal and vertical
		GLuint _gammaFboId			= 0;

		Texture _gBufferTextures[ 6 ];
		GLuint _shadingTextureId	= 0;
		GLuint _ssaoTextureId		= 0;
		GLuint _ssaoBlurTextureId	= 0;
		GLuint _ssaoNoiseTextureId	= 0;
		GLuint	_depthTextureId		= 0;
		GLuint	_pointDepthTextureId = 0;
		GLuint	_bloomTexturesId[ 2 ]	 = { 0, 0 }; // horizontal and vertical
		GLuint	_gammaTextureId		  = 0;

		GLuint _quadVao				= GL_INVALID_INDEX;
		GLuint _quadVbo				= GL_INVALID_INDEX;
		GLuint _quadEbo				= GL_INVALID_INDEX;
		// ================

		// ================ Settings.
		struct DirLight
		{
			Vec3f direction, diffuse, specular;
		};
		struct PointLight
		{
			Vec3f position, diffuse, specular;
			float constant, linear, quadratic;
		};
		struct PointLightLocations
		{
			GLint position, diffuse, specular, constant, linear, quadratic;
		};

		static constexpr int NB_POINT_LIGHTS = 16;
		static constexpr int SSAO_KERNEL_SIZE = 32;
		static constexpr int SHADOW_WIDTH = 1024, SHADOW_HEIGHT = 1024; // Shadows resolution
		static constexpr int POINT_SHADOW_SIZE = 1024; // Point shadows resolution

		std::vector<Vec3f> _ssaoKernel;

		DirLight   _dirLight = { Vec3f( -0.3f, -1.f, -0.2f ), Vec3f( 2.0f, 1.8f, 1.4f ), Vec3f( 1.f ) };

		PointLight _pointLights[ NB_POINT_LIGHTS ] = {};

		PointLightLocations _pointLightLocs[ NB_POINT_LIGHTS ] = {};

		// Point lights coordinates
		static constexpr float LIGHT_X[ 4 ] = { -4.f, -1.4f, 1.4f, 3.8f };
		static constexpr float LIGHT_Z[ 2 ] = { 1.6f, -1.8f };
		static constexpr float LIGHT_Y[ 2 ] = { 1.0f, 2.5f };

		Mat4f _lightSpaceMatrix = MAT4F_ID;
		Vec3f _sceneCenter		= Vec3f( -0.2f, 1.9f, -0.1f );
		float _sceneRadius		= 7.5f;

		Vec3f _ambientColor		 = Vec3f( 0.3f, 0.22f, 0.15f );

		float _cameraSpeed		 = 0.1f;
		float _cameraSensitivity = 0.1f;
		float _gamma			 = 2.2f;
		float _exposure			 = 1.f;

		// SSAO settings
		bool  _useSSAO			 = true;
		bool  _showAO			 = false;
		float _ssaoRadius		 = 0.4f;
		float _ssaoBias			 = 0.025f;
		float _ssaoPower		 = 1.f;

		// Directional and point lights shadows settings
		bool  _useShadows = true;
		float _shadowBias = 0.008f;

		bool  _usePointShadows		  = true;
		float _pointShadowFar		  = 15.f;
		float _pointShadowBias		  = 0.05f;

		// Bloom settings
		bool  _useBloom			   = true;
		float _bloomThreshold      = 1.0f;
		float _bloomSkyThreshold   = 8.0f;
		float _bloomIntensity      = 0.8f;
		int   _bloomBlurIterations = 10;
		int	  _bloomFinalIndex	   = 0;

		// FXAA settings
		bool  _useFXAA			= true;
		float _fxaaThresholdMin = 0.0312f;
		float _fxaaThresholdMax = 0.125f;
		float _fxaaSubpixel		= 0.75f;

		// Skybox settings
		bool  _animateSun	 = true;
		float _timeOfDay	 = 9.f;	 // in hours
		float _dayDuration	 = 60.f; // in seconds
		float _skyTurbidity	 = 3.f;
		float _skyAlbedo	 = 0.3f;
		float _skyIntensity	 = 0.05f;
		float _sunIntensity	 = 3.f;
		float _moonIntensity = 0.3f;

		Vec3f _sunDir = Vec3f( 0.f, 1.f, 0.f );
		float _skyFade = 1.f; // 1 = full day, 0 = full night
		Vec3f _sunDiscColor = VEC3F_ZERO;
		// ================
	};
} // namespace M3D_ISICG

#endif // __LAB_WORK_PROJECT_HPP__
