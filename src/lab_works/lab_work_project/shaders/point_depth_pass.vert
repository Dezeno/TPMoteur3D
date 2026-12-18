#version 450

layout( location = 0 ) in vec3 aVertexPosition;
layout( location = 1 ) in vec2 aVertexTexCoords;

uniform mat4 uLightVP;
uniform mat4 uModelMatrix;

out vec2 vTexCoords;
out vec3 vWorldPos;

void main()
{
	vec4 world	= uModelMatrix * vec4( aVertexPosition, 1.0 );
	vWorldPos	= world.xyz;
	vTexCoords	= aVertexTexCoords;
	gl_Position = uLightVP * world;
}