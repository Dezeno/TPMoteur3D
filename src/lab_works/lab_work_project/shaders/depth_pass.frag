#version 450

layout( binding = 1 ) uniform sampler2D uDiffuseMap;

uniform bool uHasDiffuseMap;

in vec2 vTexCoords;

void main()
{
	float alpha = uHasDiffuseMap ? texture( uDiffuseMap, vTexCoords ).a : 1.0;
	if ( alpha < 0.5 ) discard;
}