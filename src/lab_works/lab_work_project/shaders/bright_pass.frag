#version 450

layout( binding = 0 ) uniform sampler2D uShadedImage;

uniform float uThreshold;

layout( location = 0 ) out vec4 fragColor;

void main()
{
    ivec2 coord = ivec2( gl_FragCoord.xy );

    vec3 color = texelFetch( uShadedImage, coord, 0 ).rgb;

    float brightness = dot( color, vec3( 0.2126, 0.7152, 0.0722 ) );

    if ( brightness > uThreshold )
    {
        fragColor = vec4( color, 1.0 );
    }
    else
    {
        fragColor = vec4( 0.0, 0.0, 0.0, 1.0 );
    }
}