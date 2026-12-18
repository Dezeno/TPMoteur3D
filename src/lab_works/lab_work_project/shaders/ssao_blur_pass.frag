#version 450

layout( binding = 0 ) uniform sampler2D uAOMap;

layout( location = 0 ) out float fragAO;

void main()
{
	const ivec2 coord = ivec2( gl_FragCoord.xy );

	const ivec2 maxC  = textureSize( uAOMap, 0 ) - 1;

	float sum = 0.0;
	for ( int x = -2; x < 2; ++x )
		for ( int y = -2; y < 2; ++y )
			sum += texelFetch( uAOMap, clamp( coord + ivec2( x, y ), ivec2( 0 ), maxC ), 0 ).r;

	fragAO = sum / 16.0;
}