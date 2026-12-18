#version 450

layout( binding = 1 ) uniform sampler2D uDiffuseMap;

uniform bool  uHasDiffuseMap;
uniform vec3  uLightPos;
uniform float uFarPlane;

in vec2 vTexCoords;
in vec3 vWorldPos;

void main()
{
	float alpha = uHasDiffuseMap ? texture( uDiffuseMap, vTexCoords ).a : 1.0;
	if ( alpha < 0.5 ) discard;

	gl_FragDepth = length( vWorldPos - uLightPos ) / uFarPlane;
}