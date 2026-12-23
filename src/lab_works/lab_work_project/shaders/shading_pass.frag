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
#define NR_POINT_LIGHTS 16

struct Material
{
    vec3 ambient;
	vec3 diffuse;
	vec3 specular;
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

uniform vec3 uAmbientSky;
uniform vec3 uAmbientGround;
uniform bool uUseSSAO;
uniform bool uShowAO;

uniform mat4  uViewToLightClip;
uniform bool  uUseShadows;
uniform float uShadowBias;

uniform mat4  uInvView;
uniform bool  uUsePointShadows;
uniform float uPointShadowFar;
uniform float uPointShadowBias;

uniform mat4  uInvProj;
uniform vec3  uSkyCoeffs[ 9 ];
uniform vec3  uSkyRadiance;
uniform vec3  uSunDir;
uniform float uSkyFade;
uniform float uSkyIntensity;
uniform vec3  uSunDiscColor;

layout ( location = 0 ) out vec4 fragColor;

vec3 CalcDirLight(DirLight light, Material mat, vec3 normal, vec3 viewDir, float shadow);
vec3 CalcPointLight(PointLight light, Material mat, vec3 normal, vec3 fragPos, vec3 viewDir, int index);
float CalcShadow(vec3 fragPos, vec3 normal, vec3 lightDir);
float CalcPointShadow( int index, vec3 fragPos, vec3 lightPos );
vec3 ViewRay( ivec2 coord );
vec3 HosekWilkie( vec3 dir );
float Hash( vec3 p );
vec3 SkyColor( vec3 dir );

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
	if ( data.w == 0.0 )
	{
		fragColor = vec4( SkyColor( ViewRay( coord ) ), 1.0 );
		return;
	}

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

    vec3 normalW = mat3( uInvView ) * normal;
	vec3 ambient = mix( uAmbientGround, uAmbientSky, 0.5 + 0.5 * normalW.y );
	vec3 result	 = ambient * mat.diffuse * ao;
    float shadow = uUseShadows ? CalcShadow( fragPos, normal, normalize( -uDirLight.direction ) ) : 1.0;
    result += CalcDirLight( uDirLight, mat, normal, viewDir, shadow );
    for ( int i = 0; i < NR_POINT_LIGHTS; i++ )
	{
		result += CalcPointLight( uPointLights[ i ], mat, normal, fragPos, viewDir, i );
	}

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

/*
	World-space view ray of the current pixel.
*/
vec3 ViewRay( ivec2 coord )
{
	vec2 ndc	  = ( vec2( coord ) + 0.5 ) / vec2( textureSize( uPositionMap, 0 ) ) * 2.0 - 1.0;
	vec4 v		  = uInvProj * vec4( ndc, 1.0, 1.0 );
	vec3 viewDir  = v.xyz / v.w;

	return normalize( mat3( uInvView ) * viewDir );
}

/*
	Hosek-Wilkie sky radiance
*/
vec3 HosekWilkie( vec3 dir )
{
	const float cosTheta = max( dir.y, 0.0 );
	const float cosGamma = clamp( dot( dir, uSunDir ), -1.0, 1.0 );
	const float gamma	 = acos( cosGamma );

	const vec3 A = uSkyCoeffs[ 0 ], B = uSkyCoeffs[ 1 ], C = uSkyCoeffs[ 2 ];
	const vec3 D = uSkyCoeffs[ 3 ], E = uSkyCoeffs[ 4 ], Fc = uSkyCoeffs[ 5 ];
	const vec3 G = uSkyCoeffs[ 6 ], H = uSkyCoeffs[ 7 ], I = uSkyCoeffs[ 8 ];

	const vec3 chi = ( 1.0 + cosGamma * cosGamma ) / pow( 1.0 + I * I - 2.0 * I * cosGamma, vec3( 1.5 ) );

	const vec3 F = ( 1.0 + A * exp( B / ( cosTheta + 0.01 ) ) ) * ( C + D * exp( E * gamma ) + Fc * cosGamma * cosGamma + G * chi + H * sqrt( cosTheta ) );

	return max( F * uSkyRadiance, vec3( 0.0 ) );
}

float Hash( vec3 p )
{
	p = fract( p * 0.3183099 + vec3( 0.71, 0.113, 0.419 ) );
	p *= 17.0;

	return fract( p.x * p.y * p.z * ( p.x + p.y + p.z ) );
}

vec3 SkyColor( vec3 dir )
{
	const float night = 1.0 - uSkyFade;

	vec3 color = HosekWilkie( dir ) * uSkyIntensity * uSkyFade;
	color += uSunDiscColor * smoothstep( 0.99975, 0.99990, dot( dir, uSunDir ) );

	if ( night > 0.0 )
	{
		const float up		= clamp( dir.y, 0.0, 1.0 );
		const vec3	nightSky = mix( vec3( 0.010, 0.015, 0.030 ), vec3( 0.001, 0.002, 0.006 ), sqrt( up ) );

		const vec3	cell = floor( dir * 220.0 );
		const float star = step( 0.9985, Hash( cell ) ) * ( 0.5 + 2.0 * Hash( cell + 7.0 ) ) * smoothstep( 0.0, 0.15, dir.y );

		const float moon = smoothstep( 0.9996, 0.9998, dot( dir, -uSunDir ) );

		color += night * ( nightSky + vec3( star ) + vec3( 0.9, 0.95, 1.0 ) * 3.0 * moon );
	}

	return color;
}