#version 450

layout( binding = 0 ) uniform sampler2D uPositionMap;
layout( binding = 1 ) uniform sampler2D uNormalMap;
layout( binding = 2 ) uniform sampler2D uAmbientMap;
layout( binding = 3 ) uniform sampler2D uDiffuseMap;
layout( binding = 4 ) uniform sampler2D uSpecularMap;

uniform vec3 uLightPosition;

layout ( location = 0 ) out vec4 fragColor;

void main()
{
	ivec2 coord = ivec2(gl_FragCoord.xy);

	vec4 data = texelFetch(uPositionMap, coord, 0);
	if ( data.w == 0.0 ) discard;

	vec3 position		= data.xyz;
	vec3 N		= normalize( texelFetch( uNormalMap, coord, 0 ).xyz );
	vec3 ambient	= texelFetch( uAmbientMap, coord, 0 ).rgb;
	vec3 diffuse	= texelFetch( uDiffuseMap, coord, 0 ).rgb;
	vec4 specular = texelFetch( uSpecularMap, coord, 0 );

	// const vec3 L = normalize( uLightPosition - position ); // Pour que la lumière soit sur un point fixe.
	vec3 L = normalize( -position ); // Pour que la lumière soit sur la caméra.
	vec3 V = normalize( -position );
	vec3 H = normalize( L + V );

	float diff = max( dot( N, L ), 0.0 );
	float spec = pow( max( dot( N, H ), 0.0 ), max( specular.w, 1.0 ) );

	fragColor = vec4( ambient + diffuse * diff + specular.rgb * spec, 1.0 );
}