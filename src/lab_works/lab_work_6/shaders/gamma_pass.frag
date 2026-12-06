#version 450

layout( binding = 0 ) uniform sampler2D uShadedImage;

uniform float uGamma;

layout( location = 0 ) out vec4 fragColor;

void main()
{
	const ivec2 coord = ivec2( gl_FragCoord.xy );
	const vec3	color = texelFetch( uShadedImage, coord, 0 ).rgb;

	fragColor = vec4( pow( color, vec3( 1.0 / uGamma ) ), 1.0 );
}