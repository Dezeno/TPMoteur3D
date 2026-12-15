#ifndef __LAB_WORK_PROJECT_HPP__
#define __LAB_WORK_PROJECT_HPP__

#include "GL/gl3w.h"
#include "common/base_lab_work.hpp"
#include "common/camera.hpp"
#include "common/models/triangle_mesh_model.hpp"
#include "define.hpp"
#include <vector>

namespace M3D_ISICG
{
	class LabWorkProject : public BaseLabWork
	{
	  public:
		LabWorkProject() : BaseLabWork() {}
		~LabWorkProject();

		bool init() override;
		void animate( const float p_deltaTime ) override;
		void render() override;
		void handleEvents( const SDL_Event & p_event ) override;
		void displayUI() override;

	  private:

		// ================ Scene data.
		void _updateMatrices();

		void _initGBuffer();
		void _initQuad();

		bool _initGeometryPassProgram();
		void _geometryPass();

		bool _initShadingPassProgram();
		void _shadingPass();

		void _initShadingFBO();
		bool _initGammaPassProgram();
		void _gammaPass();

		TriangleMeshModel _triangleMeshModel;
		Camera			  _camera;
		Mat4f			  _modelMatrix = MAT4F_ID;

		// ================

		// ================ GL data.
		GLuint _geometryPassProgram = GL_INVALID_INDEX;
		GLuint _shadingPassProgram	= GL_INVALID_INDEX;
		GLuint _gammaPassProgram	= GL_INVALID_INDEX;

		GLint  _mvpLocation			= -1;
		GLint  _mvLocation			= -1;

		GLint  _gammaLocation		= -1;
		GLint  _exposureLocation	= -1;

		GLuint _fboId				= 0;
		Texture _gBufferTextures[ 6 ];
		GLuint _shadingFboId		= 0;
		GLuint _shadingTextureId	= 0;

		GLuint _quadVao				= GL_INVALID_INDEX;
		GLuint _quadVbo				= GL_INVALID_INDEX;
		GLuint _quadEbo				= GL_INVALID_INDEX;
		// ================

		// ================ Settings.
		struct DirLight
		{
			Vec3f direction, ambient, diffuse, specular;
		};
		struct PointLight
		{
			Vec3f position, ambient, diffuse, specular;
			float constant, linear, quadratic;
		};

		static constexpr int NB_POINT_LIGHTS = 4;

		DirLight _dirLight = { Vec3f( -0.2f, -1.f, -0.3f ), Vec3f( 0.2f ), Vec3f( 0.5f ), Vec3f( 1.f ) };

		PointLight _pointLights[ NB_POINT_LIGHTS ] = 
		{ 
			{ 
				Vec3f( -0.2f, 0.9f, 1.6f ),
				Vec3f( 0.12f, 0.045f, 0.01f ),
				Vec3f( 1.0f, 0.45f, 0.08f ),
				Vec3f( 1.0f, 0.65f, 0.25f ),
				1.f, 0.35f, 0.44f 
			},

			{ 
				Vec3f( -0.2f, 0.9f, -1.8f ),
				Vec3f( 0.12f, 0.045f, 0.01f ),
				Vec3f( 1.0f, 0.45f, 0.08f ),
				Vec3f( 1.0f, 0.65f, 0.25f ),
				1.f, 0.35f,0.44f 
			},

			{ 
				Vec3f( -0.2f, 2.3f, 1.6f ),
				Vec3f( 0.12f, 0.045f, 0.01f ),
				Vec3f( 1.0f, 0.45f, 0.08f ),
				Vec3f( 1.0f, 0.65f, 0.25f ),
				1.f, 0.35f, 0.44f 
			},

			{ 
				Vec3f( -0.2f, 2.3f, -1.8f ),
				Vec3f( 0.12f, 0.045f, 0.01f ),
				Vec3f( 1.0f, 0.45f, 0.08f ),
				Vec3f( 1.0f, 0.65f, 0.25f ),
				1.f, 0.35f, 0.44f 
			} 
		};

		Vec4f _bgColor			 = Vec4f( 0.8f, 0.8f, 0.8f, 1.f ); // Background color

		float _cameraSpeed		 = 0.1f;
		float _cameraSensitivity = 0.1f;
		float _gamma			 = 2.2f;
		float _exposure			 = 1.f;
		// ================

		static const std::string _shaderFolder;
	};
} // namespace M3D_ISICG

#endif // __LAB_WORK_PROJECT_HPP__
