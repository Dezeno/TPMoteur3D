#version 450

layout( binding = 0 ) uniform sampler2D uShadedImage;
layout( binding = 1 ) uniform sampler2D uPositionMap;

uniform float uThreshold;
uniform float uSkyThreshold;

layout( location = 0 ) out vec4 fragColor;

void main()
{
    ivec2 coord = ivec2( gl_FragCoord.xy );

    vec3 color = texelFetch( uShadedImage, coord, 0 ).rgb;

    const bool	isSky		= texelFetch( uPositionMap, coord, 0 ).w == 0.0;
	const float threshold	= isSky ? uSkyThreshold : uThreshold;
	const float brightness	= dot( color, vec3( 0.2126, 0.7152, 0.0722 ) );
    const float contribution = max( brightness - threshold, 0.0 ) / max( brightness, 1e-4 );

	fragColor = vec4( color * contribution, 1.0 );
}