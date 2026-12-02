#include "triangle_mesh.hpp"
#include "glm/gtc/type_ptr.hpp"
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <iostream>

namespace M3D_ISICG
{
	TriangleMesh::TriangleMesh( const std::string &				  p_name,
								const std::vector<Vertex> &		  p_vertices,
								const std::vector<unsigned int> & p_indices,
								const Material &				  p_material ) :
		_name( p_name ),
		_vertices( p_vertices ), _indices( p_indices ), _material( p_material )
	{
		_vertices.shrink_to_fit();
		_indices.shrink_to_fit();
		_setupGL();
	}

	void TriangleMesh::render( const GLuint p_glProgram ) const
	{
		GLint ambientLocation = glGetUniformLocation( p_glProgram, "uAmbientColor" );
		glProgramUniform3fv( p_glProgram, ambientLocation, 1, glm::value_ptr( _material._ambient ) );
		GLint diffuseLocation = glGetUniformLocation( p_glProgram, "uDiffuseColor" );
		glProgramUniform3fv( p_glProgram, diffuseLocation, 1, glm::value_ptr( _material._diffuse ) );
		GLint specularLocation = glGetUniformLocation( p_glProgram, "uSpecularColor" );
		glProgramUniform3fv( p_glProgram, specularLocation, 1, glm::value_ptr( _material._specular ) );
		GLint shininessLocation = glGetUniformLocation( p_glProgram, "uShininess" );
		glProgramUniform1f( p_glProgram, shininessLocation, _material._shininess );

		GLint hasAmbientMapLocation = glGetUniformLocation( p_glProgram, "uHasAmbientMap" );
		glProgramUniform1i( p_glProgram, hasAmbientMapLocation, _material._hasAmbientMap );
		GLint hasDiffuseMapLocation = glGetUniformLocation( p_glProgram, "uHasDiffuseMap" );
		glProgramUniform1i( p_glProgram, hasDiffuseMapLocation, _material._hasDiffuseMap );
		GLint hasSpecularMapLocation = glGetUniformLocation( p_glProgram, "uHasSpecularMap" );
		glProgramUniform1i( p_glProgram, hasSpecularMapLocation, _material._hasSpecularMap );
		GLint hasShininessMapLocation = glGetUniformLocation( p_glProgram, "uHasShininessMap" );
		glProgramUniform1i( p_glProgram, hasShininessMapLocation, _material._hasShininessMap );
		GLint hasNormalMapLocation = glGetUniformLocation( p_glProgram, "uHasNormalMap" );
		glProgramUniform1i( p_glProgram, hasNormalMapLocation, _material._hasNormalMap );

		glBindTextureUnit( 0, _material._ambientMap._id );
		glBindTextureUnit( 1, _material._diffuseMap._id );
		glBindTextureUnit( 2, _material._specularMap._id );
		glBindTextureUnit( 3, _material._shininessMap._id );
		glBindTextureUnit( 4, _material._normalMap._id );

		glBindVertexArray( _vao );
		glDrawElements( GL_TRIANGLES, _indices.size(), GL_UNSIGNED_INT, 0 );
		glBindVertexArray( 0 );
	}

	void TriangleMesh::cleanGL()
	{
		glBindTextureUnit( 0, 0 );
		glBindTextureUnit( 1, 0 );
		glBindTextureUnit( 2, 0 );
		glBindTextureUnit( 3, 0 );
		glBindTextureUnit( 4, 0 );
		glDisableVertexArrayAttrib( _vao, 0 );
		glDisableVertexArrayAttrib( _vao, 1 );
		glDisableVertexArrayAttrib( _vao, 2 );
		glDisableVertexArrayAttrib( _vao, 3 );
		glDisableVertexArrayAttrib( _vao, 4 );
		glDeleteVertexArrays( 1, &_vao );
		glDeleteBuffers( 1, &_vbo );
		glDeleteBuffers( 1, &_ebo );
	}

	void TriangleMesh::_setupGL()
	{		
		glCreateBuffers( 1, &_vbo );
		glCreateBuffers( 1, &_ebo );
		glNamedBufferData( _vbo, _vertices.size() * sizeof( Vertex ), _vertices.data(), GL_STATIC_DRAW );
		glNamedBufferData( _ebo, _indices.size() * sizeof( unsigned int ), _indices.data(), GL_STATIC_DRAW );

		glCreateVertexArrays( 1, &_vao );
		
		glEnableVertexArrayAttrib( _vao, 0 );
		glVertexArrayAttribFormat( _vao, 0, 3, GL_FLOAT, GL_FALSE, offsetof( Vertex, _position ) );

		glEnableVertexArrayAttrib( _vao, 1 );
		glVertexArrayAttribFormat( _vao, 1, 3, GL_FLOAT, GL_FALSE, offsetof( Vertex, _normal ) );

		glEnableVertexArrayAttrib( _vao, 2 );
		glVertexArrayAttribFormat( _vao, 2, 2, GL_FLOAT, GL_FALSE, offsetof( Vertex, _texCoords ) );

		glEnableVertexArrayAttrib( _vao, 3 );
		glVertexArrayAttribFormat( _vao, 3, 3, GL_FLOAT, GL_FALSE, offsetof( Vertex, _tangent ) );

		glEnableVertexArrayAttrib( _vao, 4 );
		glVertexArrayAttribFormat( _vao, 4, 3, GL_FLOAT, GL_FALSE, offsetof( Vertex, _bitangent ) );

		glVertexArrayVertexBuffer( _vao, 0, _vbo, 0, sizeof( Vertex ) );
		glVertexArrayElementBuffer( _vao, _ebo );

		glVertexArrayAttribBinding( _vao, 0, 0 );
		glVertexArrayAttribBinding( _vao, 1, 0 );
		glVertexArrayAttribBinding( _vao, 2, 0 );
		glVertexArrayAttribBinding( _vao, 3, 0 );
		glVertexArrayAttribBinding( _vao, 4, 0 );
	}
} // namespace M3D_ISICG
