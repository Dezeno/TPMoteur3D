#version 450

struct DirLight {
    vec3 direction;

    vec3 diffuse;
    vec3 specular;
};

struct PointLight {    
    vec3 position;
    
    float constant;
    float linear;
    float quadratic;  

    vec3 diffuse;
    vec3 specular;
};  
#define NR_POINT_LIGHTS 4  

struct Material
{
    vec3 ambient;
	vec3  diffuse;
	vec3  specular;
	float shininess;
};

uniform DirLight uDirLight;
uniform PointLight uPointLights[NR_POINT_LIGHTS];

layout( binding = 0 ) uniform sampler2D uPositionMap;
layout( binding = 1 ) uniform sampler2D uNormalMap;
layout( binding = 2 ) uniform sampler2D uAmbientMap;
layout( binding = 3 ) uniform sampler2D uDiffuseMap;
layout( binding = 4 ) uniform sampler2D uSpecularMap;
layout( binding = 5 ) uniform sampler2D uAOMap;
layout( binding = 6 ) uniform sampler2DShadow uShadowMap;
layout( binding = 7 ) uniform samplerCubeArray uPointShadowMaps;

uniform vec3 uAmbient;
uniform bool uUseSSAO;
uniform bool uShowAO;

uniform mat4  uViewToLightClip;
uniform bool  uUseShadows;
uniform float uShadowBias;

uniform mat4  uInvView;
uniform bool  uUsePointShadows;
uniform float uPointShadowFar;
uniform float uPointShadowBias;

layout ( location = 0 ) out vec4 fragColor;

vec3 CalcDirLight(DirLight light, Material mat, vec3 normal, vec3 viewDir, float shadow);
vec3 CalcPointLight(PointLight light, Material mat, vec3 normal, vec3 fragPos, vec3 viewDir, int index);
float CalcShadow(vec3 fragPos, vec3 normal, vec3 lightDir);
float CalcPointShadow( int index, vec3 fragPos, vec3 lightPos );

const vec3 gridSamplingDisk[ 20 ] = vec3[](
	vec3( 1, 1, 1 ), vec3( 1, -1, 1 ), vec3( -1, -1, 1 ), vec3( -1, 1, 1 ),
	vec3( 1, 1, -1 ), vec3( 1, -1, -1 ), vec3( -1, -1, -1 ), vec3( -1, 1, -1 ),
	vec3( 1, 1, 0 ), vec3( 1, -1, 0 ), vec3( -1, -1, 0 ), vec3( -1, 1, 0 ),
	vec3( 1, 0, 1 ), vec3( -1, 0, 1 ), vec3( 1, 0, -1 ), vec3( -1, 0, -1 ),
	vec3( 0, 1, 1 ), vec3( 0, -1, 1 ), vec3( 0, -1, -1 ), vec3( 0, 1, -1 ) );

void main()
{
	ivec2 coord = ivec2(gl_FragCoord.xy);

	vec4 data = texelFetch(uPositionMap, coord, 0);
	if ( data.w == 0.0 ) discard;

	vec3 fragPos	= data.xyz;
	vec3 normal		= normalize( texelFetch( uNormalMap, coord, 0 ).xyz );
	vec4 specular   = texelFetch( uSpecularMap, coord, 0 );

    Material mat;
    mat.ambient = texelFetch( uAmbientMap, coord, 0 ).rgb;
    mat.diffuse = texelFetch( uDiffuseMap, coord, 0 ).rgb;
    mat.specular = specular.rgb;
    mat.shininess = max( specular.w, 1.0 );

	vec3 viewDir = normalize( -fragPos );

    float ao = uUseSSAO ? texelFetch( uAOMap, coord, 0 ).r : 1.0;

    if ( uShowAO )
    {
	    fragColor = vec4( vec3( ao ), 1.0 );
	    return;
    }

    vec3 result = uAmbient * mat.ambient * ao;
    float shadow = uUseShadows ? CalcShadow( fragPos, normal, normalize( -uDirLight.direction ) ) : 1.0;
    result += CalcDirLight( uDirLight, mat, normal, viewDir, shadow );
    for ( int i = 0; i < NR_POINT_LIGHTS; i++ )
	    result += CalcPointLight( uPointLights[ i ], mat, normal, fragPos, viewDir, i );

	fragColor = vec4(result, 1.0);
}

/*
	Calculates and returns a directional light
*/
vec3 CalcDirLight(DirLight light, Material mat, vec3 normal, vec3 viewDir, float shadow)
{
	vec3 lightDir = normalize(-light.direction);
    vec3 H = normalize(lightDir + viewDir);

    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);

    // specular shading
    float spec = diff > 0.0 ? pow(max(dot(normal, H), 0.0), mat.shininess) : 0.0;

    // combine results
    vec3 diffuse  = light.diffuse  * mat.diffuse * diff;
    vec3 specular = light.specular * mat.specular * spec;

    return (diffuse + specular) * shadow;
}

/*
	Calculates and returns a point light
*/
vec3 CalcPointLight(PointLight light, Material mat, vec3 normal, vec3 fragPos, vec3 viewDir, int index)
{
    vec3 toLight = light.position - fragPos;
    float distance    = length(toLight);
    
    vec3 lightDir = toLight / distance;
    vec3 H = normalize(lightDir + viewDir);
                        
    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);

    // specular shading
    float spec = diff > 0.0 ? pow(max(dot(normal, H), 0.0), mat.shininess) : 0.0;

    // attenuation
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance)); 

    // shadow
    float shadow = ( uUsePointShadows && diff > 0.0 ) ? CalcPointShadow( index, fragPos, light.position ) : 1.0;

    // combine results
    vec3 diffuse  = light.diffuse  * mat.diffuse * diff;
    vec3 specular = light.specular.rgb * mat.specular * spec;

    return ( diffuse + specular ) * attenuation * shadow;
}

/*
	Calculates and returns if the fragment is in shadow or not for directional lights
*/
float CalcShadow( vec3 fragPos, vec3 normal, vec3 lightDir )
{
	vec4 lightClip = uViewToLightClip * vec4( fragPos, 1.0 );
	vec3 proj	   = lightClip.xyz / lightClip.w;
	proj		   = proj * 0.5 + 0.5;

	if ( proj.z < 0.0 || proj.z > 1.0 || any( lessThan( proj.xy, vec2( 0.0 ) ) ) || any( greaterThan( proj.xy, vec2( 1.0 ) ) ) )
    {
        return 1.0;
    }

	float bias = max( uShadowBias * ( 1.0 - dot( normal, lightDir ) ), uShadowBias * 0.1 );

	vec2  texel = 1.0 / vec2( textureSize( uShadowMap, 0 ) );
	float lit	= 0.0;
	for ( int x = -1; x <= 1; ++x )
		for ( int y = -1; y <= 1; ++y )
			lit += texture( uShadowMap, vec3( proj.xy + vec2( x, y ) * texel, proj.z - bias ) );

	return lit / 9.0;
}

/*
	Calculates and returns if the fragment is in shadow or not for point lights
*/
float CalcPointShadow( int index, vec3 fragPos, vec3 lightPos )
{
	vec3  fragToLight  = mat3( uInvView ) * ( fragPos - lightPos );
	float currentDepth = length( fragToLight );

	if ( currentDepth >= uPointShadowFar ) return 1.0;

	float diskRadius = ( 1.0 + currentDepth / uPointShadowFar ) * 0.03;

	float shadow = 0.0;
	for ( int i = 0; i < 20; ++i )
	{
		float closest = texture( uPointShadowMaps, vec4( fragToLight + gridSamplingDisk[ i ] * diskRadius, float( index ) ) ).r;
		closest *= uPointShadowFar;
		if ( currentDepth - uPointShadowBias > closest ) shadow += 1.0;
	}
	return 1.0 - shadow / 20.0;
}