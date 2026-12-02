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
in vec3 vLightDirection;
in vec3 vViewDirection;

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

	vec3 N = uHasNormalMap ? normalize( texture( uNormalMap, vTexCoords ).rgb * 2.f - 1.f ) : vec3( 0.f, 0.f, 1.f );
	vec3 L = normalize(vLightDirection);
	vec3 V = normalize(vViewDirection);
	vec3 H = normalize( L + V );

	vec3  ambient   = uHasAmbientMap   ? texture(uAmbientMap, vTexCoords).rgb  : uAmbientColor;
    vec3  diffuse   = uHasDiffuseMap   ? texture(uDiffuseMap, vTexCoords).rgb  : uDiffuseColor;
    vec3  specular  = uHasSpecularMap  ? texture(uSpecularMap, vTexCoords).xxx : uSpecularColor;
    float shininess = uHasShininessMap ? texture(uShininessMap, vTexCoords).x  : uShininess;

	float diff = max( dot( N, L ), 0.0 );
	float spec = pow( max( dot( N, H ), 0.0 ), shininess );

	fragPos      = vec4(L, 1.0);
    fragNormal   = vec4(N, 1.0);
    fragAmbient  = vec4(ambient, 1.0);
    fragDiffuse  = vec4(diffuse, 1.0);
    fragSpecular = vec4(specular, shininess);
}