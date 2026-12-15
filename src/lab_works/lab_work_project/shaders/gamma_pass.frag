#version 450

layout( binding = 0 ) uniform sampler2D uShadedImage;

uniform float uGamma;
uniform float uExposure;

layout( location = 0 ) out vec4 fragColor;

void main()
{
	const ivec2 coord = ivec2( gl_FragCoord.xy );
	const vec3	color = texelFetch( uShadedImage, coord, 0 ).rgb;

	// Tone mapping (variable exposure)
	vec3 mapped = vec3(1.0) - exp(-color * uExposure);

	mapped = pow( mapped, vec3( 1.0 / uGamma ));

	fragColor = vec4( mapped, 1.0 );
}