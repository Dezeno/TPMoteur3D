#ifndef __LAB_WORK_6_HPP__
#define __LAB_WORK_6_HPP__

#include "GL/gl3w.h"
#include "common/base_lab_work.hpp"
#include "common/camera.hpp"
#include "common/models/triangle_mesh_model.hpp"
#include "define.hpp"
#include <vector>

namespace M3D_ISICG
{
	class LabWork6 : public BaseLabWork
	{
	  public:
		LabWork6() : BaseLabWork() {}
		~LabWork6();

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

		GLint  _lightLocation		= -1;
		GLint  _gammaLocation		= -1;

		GLuint _fboId				= 0;
		Texture _gBufferTextures[ 6 ];
		GLuint _shadingFboId		= 0;
		GLuint _shadingTextureId	= 0;

		GLuint _quadVao		  = GL_INVALID_INDEX;
		GLuint _quadVbo		  = GL_INVALID_INDEX;
		GLuint _quadEbo		  = GL_INVALID_INDEX;
		// ================

		// ================ Settings.
		Vec4f _bgColor			 = Vec4f( 0.8f, 0.8f, 0.8f, 1.f ); // Background color
		Vec3f _lightPosition	 = Vec3f( 500.f, 600.0f, -120.f );

		float _cameraSpeed		 = 0.1f;
		float _cameraSensitivity = 0.1f;
		float _gamma			 = 2.2f;
		// ================

		static const std::string _shaderFolder;
	};
} // namespace M3D_ISICG

#endif // __LAB_WORK_6_HPP__
