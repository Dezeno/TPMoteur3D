#version 450

layout ( location = 0 ) out vec4 fragPos;
layout ( location = 1 ) out vec4 fragNormal;
layout ( location = 2 ) out vec4 fragAmbient;
layout ( location = 3 ) out vec4 fragDiffuse;
layout ( location = 4 ) out vec4 fragSpecular;

layout ( binding = 0 ) uniform sampler2D uAmbientMap;
layout ( binding = 1 ) uniform sampler2D uDiffuseMap;
layout ( binding = 2 ) uniform sampler2D uSpecularMap;
layout ( binding = 3 ) uniform sampler2D uShininessMap;
layout ( binding = 4 ) uniform sampler2D uNormalMap;

in vec2 vTexCoords;
in vec3 vFragPos;
in mat3 vTBN;

uniform vec3 uAmbientColor;
uniform vec3 uDiffuseColor;
uniform vec3 uSpecularColor;
uniform float uShininess;

uniform bool uHasAmbientMap;
uniform bool uHasDiffuseMap;
uniform bool uHasSpecularMap;
uniform bool uHasShininessMap;
uniform bool uHasNormalMap;

void main()
{
	float alpha = uHasDiffuseMap ? texture( uDiffuseMap, vTexCoords ).a : 1.0;
	if ( alpha < 0.5 ) discard;

	vec3 N = uHasNormalMap ? normalize( vTBN * ( texture( uNormalMap, vTexCoords ).rgb * 2.0 - 1.0 ) )
						   : normalize( vTBN[ 2 ] );

	vec3 ambient = uHasAmbientMap ? pow( texture( uAmbientMap, vTexCoords ).rgb, vec3( 2.2 ) )
								  : pow( uAmbientColor, vec3( 2.2 ) );
	vec3 diffuse = uHasDiffuseMap ? pow( texture( uDiffuseMap, vTexCoords ).rgb, vec3( 2.2 ) )
								  : pow( uDiffuseColor, vec3( 2.2 ) );
    vec3  specular  = uHasSpecularMap  ? texture(uSpecularMap, vTexCoords).xxx : uSpecularColor;
    float shininess = uHasShininessMap ? texture(uShininessMap, vTexCoords).x  : uShininess;

	fragPos      = vec4(vFragPos, 1.0);
    fragNormal   = vec4(N, 1.0);
    fragAmbient  = vec4(ambient, 1.0);
    fragDiffuse  = vec4(diffuse, 1.0);
    fragSpecular = vec4(specular, shininess);
}