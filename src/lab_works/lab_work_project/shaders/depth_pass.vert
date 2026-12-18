#version 450

layout( location = 0 ) in vec3 aVertexPosition;
layout( location = 1 ) in vec2 aVertexTexCoords;

uniform mat4 uLightMVP;

out vec2 vTexCoords;

void main()
{
	vTexCoords	= aVertexTexCoords;
	gl_Position = uLightMVP * vec4( aVertexPosition, 1.0 );
}