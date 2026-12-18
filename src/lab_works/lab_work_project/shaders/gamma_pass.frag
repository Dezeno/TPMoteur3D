#version 450

layout( binding = 0 ) uniform sampler2D uShadedImage;
layout( binding = 1 ) uniform sampler2D uBloomImage;

uniform float uGamma;
uniform float uExposure;

uniform bool uUseBloom;
uniform float uBloomIntensity;

layout( location = 0 ) out vec4 fragColor;

void main()
{
	const ivec2 coord = ivec2( gl_FragCoord.xy );
	vec3 color = texelFetch( uShadedImage, coord, 0 ).rgb;

	if ( uUseBloom )
    {
        vec3 bloom = texelFetch( uBloomImage, coord, 0 ).rgb;

        color += bloom * uBloomIntensity;
    }

	// Tone mapping (variable exposure)
	vec3 mapped = vec3(1.0) - exp(-color * uExposure);

	mapped = pow( mapped, vec3( 1.0 / uGamma ));

	fragColor = vec4( mapped, 1.0 );
}