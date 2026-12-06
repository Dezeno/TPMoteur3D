#version 450

layout( location = 0 ) in vec3 aVertexPosition;
layout( location = 1 ) in vec3 aVertexNormal;
layout( location = 2 ) in vec2 aVertexTexCoords;
layout( location = 3 ) in vec3 aVertexTangent;

out vec2 vTexCoords;
out vec3 vFragPos;
out mat3 vTBN;

uniform mat4 uMVMatrix;
uniform mat4 uMVPMatrix;

void main()
{
	vec3 T = normalize(vec3(uMVMatrix * vec4(aVertexTangent, 0.f)));
	vec3 N = normalize(vec3(uMVMatrix * vec4(aVertexNormal, 0.f)));
	T	   = normalize( T - dot( T, N ) * N );
	vec3 B = cross( N, T );
	vTBN   = mat3( T, B, N );

	vFragPos   = vec3( uMVMatrix * vec4( aVertexPosition, 1.f ) );
	vTexCoords = aVertexTexCoords;
	gl_Position = uMVPMatrix * vec4( aVertexPosition, 1.f );
}
