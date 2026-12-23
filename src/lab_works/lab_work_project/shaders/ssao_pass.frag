#version 450

#define KERNEL_SIZE 32

layout( binding = 0 ) uniform sampler2D uPositionMap;
layout( binding = 1 ) uniform sampler2D uNormalMap;
layout( binding = 2 ) uniform sampler2D uNoiseMap;

uniform vec3  uKernel[ KERNEL_SIZE ];
uniform mat4  uProjection;
uniform float uRadius;
uniform float uBias;
uniform float uPower;

layout( location = 0 ) out float fragAO;

void main()
{
	const ivec2 coord = ivec2( gl_FragCoord.xy );

	const vec4	data  = texelFetch( uPositionMap, coord, 0 );
	// if no geometry, no occlusion
	if ( data.w == 0.0 )
	{
		fragAO = 1.0;
		return;
	}

	const vec3 fragPos = data.xyz;
	const vec3 normal = normalize( texelFetch( uNormalMap, coord, 0 ).xyz );

	// Random rotation (4x4 tile)
	const vec3 randomVec = vec3( texelFetch( uNoiseMap, coord % 4, 0 ).xy, 0.0 );

	const vec3 T   = normalize( randomVec - normal * dot( randomVec, normal ) );
	const vec3 B   = cross( normal, T );
	const mat3 TBN = mat3( T, B, normal );

	const ivec2 size = textureSize( uPositionMap, 0 );
	float occlusion = 0.0;

	for ( int i = 0; i < KERNEL_SIZE; ++i )
	{
		const vec3 samplePos = fragPos + TBN * uKernel[ i ] * uRadius;

		vec4 offset = uProjection * vec4( samplePos, 1.0 );
		offset.xyz /= offset.w;
		const vec2 uv = offset.xy * 0.5 + 0.5;

		if ( any( lessThan( uv, vec2( 0.0 ) ) ) || any( greaterThan( uv, vec2( 1.0 ) ) ) ) continue;

		const vec4 sceneData = texelFetch( uPositionMap, ivec2( uv * size ), 0 );
		if ( sceneData.w == 0.0 ) continue;
		const float sceneZ = sceneData.z;

		// If the visible surface is in front of the sample, apply occlusion
		const float rangeCheck = smoothstep( 0.0, 1.0, uRadius / abs( fragPos.z - sceneZ ) );
		occlusion += ( sceneZ >= samplePos.z + uBias ? 1.0 : 0.0 ) * rangeCheck;
	}

	fragAO = pow( 1.0 - occlusion / float( KERNEL_SIZE ), uPower );
}