#version 450

struct DirLight {
    vec3 direction;
  
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct PointLight {    
    vec3 position;
    
    float constant;
    float linear;
    float quadratic;  

    vec3 ambient;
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

layout ( location = 0 ) out vec4 fragColor;

vec3 CalcDirLight(DirLight light, Material mat, vec3 normal, vec3 viewDir);
vec3 CalcPointLight(PointLight light, Material mat, vec3 normal, vec3 fragPos, vec3 viewDir);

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

	vec3 result = CalcDirLight(uDirLight, mat, normal, viewDir);
	
    for(int i = 0; i < NR_POINT_LIGHTS; i++)
        result += CalcPointLight(uPointLights[i], mat, normal, fragPos, viewDir);

	fragColor = vec4(result, 1.0);
}

/*
	Calculates and returns a directional light
*/
vec3 CalcDirLight(DirLight light, Material mat, vec3 normal, vec3 viewDir)
{
	vec3 lightDir = normalize(-light.direction);
    vec3 H = normalize(lightDir + viewDir);

    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);

    // specular shading
    float spec = pow(max(dot(normal, H), 0.0), mat.shininess );

    // combine results
    vec3 ambient  = light.ambient * mat.ambient;
    vec3 diffuse  = light.diffuse  * mat.diffuse * diff;
    vec3 specular = light.specular * mat.specular * spec;

    return ambient + diffuse + specular;
}

/*
	Calculates and returns a point light
*/
vec3 CalcPointLight(PointLight light, Material mat, vec3 normal, vec3 fragPos, vec3 viewDir)
{
    vec3 toLight = light.position - fragPos;
    float distance    = length(toLight);
    
    vec3 lightDir = toLight / distance;
    vec3 H = normalize(lightDir + viewDir);
                        
    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);

    // specular shading
    float spec = pow(max(dot(normal, H), 0.0), mat.shininess );

    // attenuation
    float attenuation = 1.0 / (light.constant + light.linear * distance + 
                        light.quadratic * (distance * distance)); 

    // combine results
    vec3 ambient  = light.ambient * mat.ambient;
    vec3 diffuse  = light.diffuse  * mat.diffuse * diff;
    vec3 specular = light.specular.rgb * mat.specular * spec;

    return (ambient + diffuse + specular) * attenuation;
}