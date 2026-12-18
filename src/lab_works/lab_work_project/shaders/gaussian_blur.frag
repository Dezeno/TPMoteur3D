#version 450

layout( binding = 0 ) uniform sampler2D uImage;

uniform ivec2 uDirection;

layout( location = 0 ) out vec4 fragColor;

const float weights[ 5 ] = float[]( 0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216 );

void main()
{
    ivec2 coord = ivec2( gl_FragCoord.xy );

    ivec2 maxCoord = textureSize( uImage, 0 ) - 1;

    vec3 result = texelFetch( uImage, coord, 0 ).rgb * weights[ 0 ];

    for ( int i = 1; i < 5; ++i )
    {
        ivec2 offset = uDirection * i;

        vec3 sample1 = texelFetch( uImage, clamp( coord + offset, ivec2( 0 ), maxCoord ), 0 ).rgb;

        vec3 sample2 = texelFetch( uImage, clamp( coord - offset, ivec2( 0 ), maxCoord ), 0 ).rgb;

        result += ( sample1 + sample2 ) * weights[ i ];
    }

    fragColor = vec4( result, 1.0 );
}