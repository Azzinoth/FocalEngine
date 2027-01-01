#define MAX_LIGHTS 64
in VS_OUT
{
	vec2 UV;
	vec3 worldPosition;
	vec4 viewPosition;
	mat3 TBN;
	vec3 vertexNormal;
	flat float materialIndex;
} FS_IN;

@ViewMatrix@
@ProjectionMatrix@

layout (location = 0) out vec4 outColor;

@MaterialTextures@
uniform float FENormalMapIntensity;
uniform float FEAOIntensity;
uniform float FEAOMapIntensity;
uniform float FERoughness;
uniform float FERoughnessMapIntensity;
uniform float FEMetalness;
uniform float FEMetalnessMapIntensity;

@CameraPosition@
uniform float FEGamma;
uniform int debugFlag;
uniform bool bCompactPacking;

uniform float fogDensity;
uniform float fogGradient;
uniform float shadowBlurFactor;

uniform float SSAOActive;

struct FELight
{
	vec4 typeAndAngles;
	vec4 position;
	vec4 color;
	vec4 direction;
	mat4 lightSpace;
};

// is object receiving shadows.
@RECEVESHADOWS@
// adds cascade shadow maps, 4 cascades.
@CSM@
// shadows of point and spot lights, one cube map for each light.
layout (binding = 27) uniform samplerCubeArrayShadow LocalLightShadowMaps;

// terrain part
@Texture@ heightMap;
@Texture@ projectedMap;
uniform vec2 tileMult;

layout (set = 0, binding = 0, std140) uniform lightInfo
{
	FELight FElight[MAX_LIGHTS];
};

struct FEDirectionalLight
{
	vec3 position;
	vec3 color;
	vec3 direction;
	mat4 CSM0;
	mat4 CSM1;
	mat4 CSM2;
	mat4 CSM3;
	vec4 CSMSizes;
	int activeCascades;
	float biasFixed;
	float biasVariableIntensity;
	float intensity;
	vec4 frozenCascadesCameraPosition;
};

#define CSM_MAX_CASCADE 3

layout (set = 0, binding = 1, std140) uniform directionalLightInfo
{
	FEDirectionalLight directionalLight;
};

vec3 getWorldPosition()
{
	return texture(textures[3], FS_IN.UV).rgb;
}

vec4 getAlbedo()
{
	return texture(textures[0], FS_IN.UV);
}

vec3 getNormal()
{
	return texture(textures[1], FS_IN.UV).rgb;
}

vec4 materialProperties;
float getAO()
{
	float result = materialProperties.r;
	float SSAOIntensity = 1.0;

	if (SSAOActive > 0)
		SSAOIntensity = texture(textures[5], FS_IN.UV).r;

	return result * SSAOIntensity;
}

float getRoughness()
{
	return materialProperties.g;
}

float getMetalness()
{
	return materialProperties.b;
}

float getDisplacement()
{
	return materialProperties.a;
}

const float PI = 3.14159265359;
// ----------------------------------------------------------------------------
float DistributionGGX(vec3 N, vec3 H, float roughness)
{
    float a = roughness*roughness;
    float a2 = a*a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH*NdotH;

    float nom   = a2;
    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;

    return nom / denom;
}
// ----------------------------------------------------------------------------
float GeometrySchlickGGX(float NdotV, float roughness)
{
    float r = (roughness + 1.0);
    float k = (r*r) / 8.0;

    float nom   = NdotV;
    float denom = NdotV * (1.0 - k) + k;

    return nom / denom;
}
// ----------------------------------------------------------------------------
float GeometrySmith(vec3 N, vec3 V, vec3 L, float roughness)
{
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float ggx2 = GeometrySchlickGGX(NdotV, roughness);
    float ggx1 = GeometrySchlickGGX(NdotL, roughness);

    return ggx1 * ggx2;
}
// ----------------------------------------------------------------------------
vec3 fresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (1.0 - F0) * pow(1.0 - cosTheta, 5.0);
}
// ----------------------------------------------------------------------------

vec3 directionalLightColor(vec3 normal, vec3 fragPosition, vec3 viewDir, vec3 baseColor);
vec3 pointLightColor(FELight light, vec3 normal, vec3 fragPosition, vec3 viewDir, vec3 baseColor);
vec3 spotLightColor(FELight light, vec3 normal, vec3 fragPosition, vec3 viewDir, vec3 baseColor);
bool IsInsideShadowMap(vec3 PositionInShadowMap);
float shadowCalculationCSM0(vec4 fragPosLightSpace, vec3 normal, vec3 lightDir);
float shadowCalculationCSM1(vec4 fragPosLightSpace, vec3 normal, vec3 lightDir);
float shadowCalculationCSM2(vec4 fragPosLightSpace, vec3 normal, vec3 lightDir);
float shadowCalculationCSM3(vec4 fragPosLightSpace, vec3 normal, vec3 lightDir);

#define NUM_BLUR_TAPS 16

vec2 filterTaps[NUM_BLUR_TAPS] = vec2[](
	vec2(-0.94201624, -0.39906216),
	vec2(0.94558609, -0.76890725),
	vec2(-0.094184101, -0.92938870),
	vec2(0.34495938, 0.29387760),
	vec2(-0.91588581, 0.45771432),
	vec2(-0.81544232, -0.87912464),
	vec2(-0.38277543, 0.27676845),
	vec2(0.97484398, 0.75648379),
	vec2(0.44323325, -0.97511554),
	vec2(0.53742981, -0.47373420),
	vec2(-0.26496911, -0.41893023),
	vec2(0.79197514, 0.19090188),
	vec2(-0.24188840, 0.99706507),
	vec2(-0.81409955, 0.91437590),
	vec2(0.19984126, 0.78641367),
	vec2(0.14383161, -0.14100790));

//#define NUM_BLUR_TAPS 12
//
//vec2 filterTaps[NUM_BLUR_TAPS] = vec2[] ( vec2(-0.326212, -0.405805), vec2(-0.840144, -0.07358),
//										  vec2(-0.695914,  0.457137), vec2(-0.203345,  0.620716),
//										  vec2( 0.96234,  -0.194983), vec2( 0.473434, -0.480026),
//										  vec2( 0.519456,  0.767022), vec2( 0.185461, -0.893124),
//										  vec2( 0.507431,  0.064425), vec2( 0.89642,   0.412458),
//										  vec2(-0.32194,  -0.932615), vec2(-0.791559, -0.597705));

//#define NUM_BLUR_TAPS 64
//vec2 filterTaps[NUM_BLUR_TAPS] = vec2[](
//	vec2(-0.613392, 0.617481), vec2(0.170019, -0.040254),
//	vec2(-0.299417, 0.791925), vec2(0.645680, 0.493210),
//	vec2(-0.651784, 0.717887), vec2(0.421003, 0.027070),
//	vec2(-0.817194, -0.271096), vec2(-0.705374, -0.668203),
//	vec2(0.977050, -0.108615), vec2(0.063326, 0.142369),
//	vec2(0.203528, 0.214331), vec2(-0.667531, 0.326090),
//	vec2(-0.098422, -0.295755), vec2(-0.885922, 0.215369),
//	vec2(0.566637, 0.605213), vec2(0.039766, -0.396100),
//	vec2(0.751946, 0.453352), vec2(0.078707, -0.715323),
//	vec2(-0.075838, -0.529344), vec2(0.724479, -0.580798),
//	vec2(0.222999, -0.215125), vec2(-0.467574, -0.405438),
//	vec2(-0.248268, -0.814753), vec2(0.354411, -0.887570),
//	vec2(0.175817, 0.382366), vec2(0.487472, -0.063082),
//	vec2(-0.084078, 0.898312), vec2(0.488876, -0.783441),
//	vec2(0.470016, 0.217933), vec2(-0.696890, -0.549791),
//	vec2(-0.149693, 0.605762), vec2(0.034211, 0.979980),
//	vec2(0.503098, -0.308878), vec2(-0.016205, -0.872921),
//	vec2(0.385784, -0.393902), vec2(-0.146886, -0.859249),
//	vec2(0.643361, 0.164098), vec2(0.634388, -0.049471),
//	vec2(-0.688894, 0.007843), vec2(0.464034, -0.188818),
//	vec2(-0.440840, 0.137486), vec2(0.364483, 0.511704),
//	vec2(0.034028, 0.325968), vec2(0.099094, -0.308023),
//	vec2(0.693960, -0.366253), vec2(0.678884, -0.204688),
//	vec2(0.001801, 0.780328), vec2(0.145177, -0.898984),
//	vec2(0.062655, -0.611866), vec2(0.315226, -0.604297),
//	vec2(-0.780145, 0.486251), vec2(-0.371868, 0.882138),
//	vec2(0.200476, 0.494430), vec2(-0.494552, -0.711051),
//	vec2(0.612476, 0.705252), vec2(-0.578845, -0.768792),
//	vec2(-0.772454, -0.090976), vec2(0.504440, 0.372295),
//	vec2(0.155736, 0.065157), vec2(0.391522, 0.849605),
//	vec2(-0.620106, -0.328104), vec2(0.789239, -0.419965),
//	vec2(-0.545396, 0.538133), vec2(-0.178564, -0.596057));

void main(void)
{
	materialProperties = texture(textures[2], FS_IN.UV);
	
	// checking viewDirection
	if (debugFlag == 1)
	{
		outColor = vec4(vec3(dot(getNormal(), normalize(FECameraPosition - getWorldPosition()))), 1.0);
		return;
	}
	// checking normals
	if (debugFlag == 2)
	{
		outColor = vec4(getNormal(), 1.0);
		return;
	}
	// checking UV
	if (debugFlag == 3)
	{
		outColor = vec4(FS_IN.UV.x, FS_IN.UV.y, 0.0, 1.0);
		return;
	}
	// debug csm
	else if (debugFlag == 4)
	{
		float distanceToCam = length(mix(FECameraPosition, directionalLight.frozenCascadesCameraPosition.xyz, directionalLight.frozenCascadesCameraPosition.w) - getWorldPosition());

		// CSM0
		if (distanceToCam <= directionalLight.CSMSizes[0] && IsInsideShadowMap((directionalLight.CSM0 * vec4(getWorldPosition(), 1.0)).xyz * 0.5 + 0.5))
		{
			outColor = vec4(0.0, 1.0, 0.0, 1.0);
			return;
		}
		
		// CSM1
		if (directionalLight.activeCascades > 1)
		{
			if (distanceToCam <= directionalLight.CSMSizes[1] && IsInsideShadowMap((directionalLight.CSM1 * vec4(getWorldPosition(), 1.0)).xyz * 0.5 + 0.5))
			{
				outColor = vec4(0.0, 0.0, 1.0, 1.0);
				return;
			}
		}

		// CSM2
		if (directionalLight.activeCascades > 2)
		{
			if (distanceToCam <= directionalLight.CSMSizes[2] && IsInsideShadowMap((directionalLight.CSM2 * vec4(getWorldPosition(), 1.0)).xyz * 0.5 + 0.5))
			{
				outColor = vec4(1.0, 1.0, 0.0, 1.0);
				return;
			}
		}

		// CSM3
		if (directionalLight.activeCascades > 3)
		{
			if (distanceToCam <= directionalLight.CSMSizes[3] && IsInsideShadowMap((directionalLight.CSM3 * vec4(getWorldPosition(), 1.0)).xyz * 0.5 + 0.5))
			{
				outColor = vec4(1.0, 0.0, 0.0, 1.0);
				return;
			}
		}
	}

	vec4 textureColor = getAlbedo();
	//if (textureColor.a < 0.2)
	//{
	//	discard;
	//}
	
	vec3 baseColor = pow(textureColor.rgb, vec3(FEGamma));
	vec3 viewDirection = normalize(FECameraPosition - getWorldPosition());
	vec3 ambientColor = baseColor * 0.09f + vec3(0.55f, 0.73f, 0.87f) * 0.0045f;

	vec3 normal = getNormal();
	
	outColor = vec4(ambientColor * getAO(), 1.0f);

	for (int i = 0; i < MAX_LIGHTS; i++)
	{
		if (FElight[i].color.x == 0 && FElight[i].color.y == 0 && FElight[i].color.z == 0)
			continue;

		if (FElight[i].typeAndAngles.x == 2)
		{
			outColor += vec4(pointLightColor(FElight[i], normal, getWorldPosition(), viewDirection, baseColor), 1.0f);
		}
		else if (FElight[i].typeAndAngles.x == 3)
		{
			outColor += vec4(spotLightColor(FElight[i], normal, getWorldPosition(), viewDirection, baseColor), 1.0f);
		}
	}
	
	outColor += vec4(directionalLightColor(normal, getWorldPosition(), viewDirection, baseColor), 1.0f);
	
	// TO-DO: Make ShaderID more general, right now it pretty limited.
	vec4 ShaderID = texture(textures[4], FS_IN.UV);
	// If ShaderID is 1, then it is terrain
	if (ShaderID.r == 1)
		outColor += vec4(texture(textures[4], FS_IN.UV).g, texture(textures[4], FS_IN.UV).b, texture(textures[4], FS_IN.UV).a , 1.0);

	// If ShaderID is not 0 or 1, then it is clear color, pass it through without any changes
	if ((ShaderID.r != 0 || ShaderID.g != 0 || ShaderID.b != 0) && (ShaderID.r != 1))
		outColor = getAlbedo();

	// test fog
	if (fogDensity > 0.0f && fogGradient > 0.0f)
	{
		float distanceToCam = length(FECameraPosition - getWorldPosition());

		float visibility = exp(-pow((distanceToCam * fogDensity), fogGradient));
		visibility = clamp(visibility, 0.0, 1.0);

		outColor = mix(vec4(0.55f, 0.73f, 0.87f, 1.0), outColor, visibility);
	}
}

// Produces cheap but low-quality white noise, nothing special
// Taken from Godot engine
float quick_hash(vec2 pos)
{
	return fract(sin(dot(pos * 19.19, vec2(49.5791, 97.413))) * 49831.189237);
}

float getBias(vec3 normal, vec3 lightDir, mat4 ShadowMapMatrix)
{
	if (directionalLight.biasFixed != -1)
	{
		return directionalLight.biasFixed;
	}
	else
	{
		// Projection is orthographic, so length of a row of the matrix is 2 divided by size of the shadow map in meters.
		mat3 Rows = transpose(mat3(ShadowMapMatrix));
		float PixelSize = 2.0 / (min(length(Rows[0]), length(Rows[1])) * textureSize(CSM0, 0).x);
		float DepthRange = 2.0 / length(Rows[2]);

		float LightCos = clamp(dot(normal, lightDir), 0.1, 1.0);
		float Slope = sqrt(1.0 - LightCos * LightCos) / LightCos;
		float BlurRadiusInPixels = 1.3 * shadowBlurFactor + 0.7;
		return directionalLight.biasVariableIntensity * PixelSize * BlurRadiusInPixels * (Slope + 0.5) / DepthRange;
	}
}

// Shadow maps repeat outside of their area.
bool IsInsideShadowMap(vec3 PositionInShadowMap)
{
	vec2 BorderForBlur = 2.0 * shadowBlurFactor / textureSize(CSM0, 0);
	return all(greaterThan(PositionInShadowMap, vec3(BorderForBlur, 0.0))) && all(lessThan(PositionInShadowMap, vec3(1.0 - BorderForBlur, 1.0)));
}

float shadowCalculationCSM0(vec4 fragPosLightSpace, vec3 normal, vec3 lightDir)
{

	float shadow = 0.0;
	
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5;
	float closestDepth = texture(CSM0, projCoords.xy).r;
	float currentDepth = projCoords.z;
	float bias = getBias(normal, lightDir, directionalLight.CSM0);
	vec2 texelSize = 1.0 / textureSize(CSM0, 0);

	mat2 disk_rotation;
	{
		float r = quick_hash(gl_FragCoord.xy) * 2.0 * PI;
		float sr = sin(r);
		float cr = cos(r);
		disk_rotation = mat2(vec2(cr, -sr), vec2(sr, cr));
	}
	
	//float str = clamp(currentDepth - texture(CSM0, projCoords.xy).r, 0.0, 1.0) * 200.0;
	for(int i = 0; i < NUM_BLUR_TAPS; i++)
	{
		float pcfDepth = texture(CSM0, projCoords.xy + disk_rotation * filterTaps[i] * shadowBlurFactor * texelSize).r;
		shadow += currentDepth - bias > pcfDepth ? 1.0 : 0.0;
	}
	shadow = shadow/NUM_BLUR_TAPS;

	return shadow;
}

float shadowCalculationCSM1(vec4 fragPosLightSpace, vec3 normal, vec3 lightDir)
{
	float shadow = 0.0;

	vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5;
	float closestDepth = texture(CSM1, projCoords.xy).r;
	float currentDepth = projCoords.z;
	float bias = getBias(normal, lightDir, directionalLight.CSM1);
	vec2 texelSize = 1.0 / textureSize(CSM1, 0);
	
	mat2 disk_rotation;
	{
		float r = quick_hash(gl_FragCoord.xy) * 2.0 * PI;
		float sr = sin(r);
		float cr = cos(r);
		disk_rotation = mat2(vec2(cr, -sr), vec2(sr, cr));
	}

	for(int i = 0; i < NUM_BLUR_TAPS; i++)
	{
		float pcfDepth = texture(CSM1, projCoords.xy + disk_rotation * filterTaps[i] * shadowBlurFactor * texelSize).r;
		shadow += currentDepth - bias > pcfDepth ? 1.0 : 0.0;
	}
	shadow = shadow/NUM_BLUR_TAPS;

	return shadow;
}

float shadowCalculationCSM2(vec4 fragPosLightSpace, vec3 normal, vec3 lightDir)
{
	float shadow = 0.0;

	vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5;
	float closestDepth = texture(CSM2, projCoords.xy).r;
	float currentDepth = projCoords.z;
	float bias = getBias(normal, lightDir, directionalLight.CSM2);
	vec2 texelSize = 1.0 / textureSize(CSM2, 0);

	mat2 disk_rotation;
	{
		float r = quick_hash(gl_FragCoord.xy) * 2.0 * PI;
		float sr = sin(r);
		float cr = cos(r);
		disk_rotation = mat2(vec2(cr, -sr), vec2(sr, cr));
	}
	
	for(int i = 0; i < NUM_BLUR_TAPS; i++)
	{
		float pcfDepth = texture(CSM2, projCoords.xy + disk_rotation * filterTaps[i] * shadowBlurFactor * texelSize).r;
		shadow += currentDepth - bias > pcfDepth ? 1.0 : 0.0;
	}
	shadow = shadow/NUM_BLUR_TAPS;

	return shadow;
}

float shadowCalculationCSM3(vec4 fragPosLightSpace, vec3 normal, vec3 lightDir)
{
	float shadow = 0.0;

	vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5;
	float closestDepth = texture(CSM3, projCoords.xy).r;
	float currentDepth = projCoords.z;
	float bias = getBias(normal, lightDir, directionalLight.CSM3);
	vec2 texelSize = 1.0 / textureSize(CSM3, 0);

	mat2 disk_rotation;
	{
		float r = quick_hash(gl_FragCoord.xy) * 2.0 * PI;
		float sr = sin(r);
		float cr = cos(r);
		disk_rotation = mat2(vec2(cr, -sr), vec2(sr, cr));
	}
	
	for(int i = 0; i < NUM_BLUR_TAPS; i++)
	{
		float pcfDepth = texture(CSM3, projCoords.xy + disk_rotation * filterTaps[i] * shadowBlurFactor * texelSize).r;
		shadow += currentDepth - bias > pcfDepth ? 1.0 : 0.0;
	}
	shadow = shadow/NUM_BLUR_TAPS;

	return shadow;
}

vec3 directionalLightColor(vec3 normal, vec3 fragPosition, vec3 viewDir, vec3 baseColor)
{
	vec3 lightDirection = normalize(-directionalLight.direction.xyz);
	// only sun light
	if (lightDirection.y < 0)
		return vec3(0.0);

	vec3 albedo = baseColor;
	float metallic = getMetalness();
	float roughness = getRoughness();

    vec3 N = normal;
    vec3 V = viewDir;
	// calculate reflectance at normal incidence; if dia-electric (like plastic) use F0 
    // of 0.04 and if it's a metal, use the albedo color as F0 (metallic workflow)    
    vec3 F0 = vec3(0.04); 
    F0 = mix(F0, albedo, metallic);

    // reflectance equation
    vec3 Lo = vec3(0.0);

	// calculate per-light radiance
    vec3 L = lightDirection;
    vec3 H = normalize(V + L);
    //float distance = length(lightDirection);
    //float attenuation = 1.0 / (distance * distance);
    vec3 radiance = directionalLight.color.xyz;// * attenuation;

    // Cook-Torrance BRDF
    float NDF = DistributionGGX(N, H, roughness);   
    float G   = GeometrySmith(N, V, L, roughness);      
    vec3 F    = fresnelSchlick(max(dot(H, V), 0.0), F0);
           
    vec3 nominator    = NDF * G * F; 
    float denominator = 4 * max(dot(N, V), 0.1) * max(dot(N, L), 0.0) + 0.001; // 0.001 to prevent divide by zero.
    vec3 specular = nominator / denominator;
    // brutal hack
    //specular = specular * 0.08 * (20.0 * (metallic + 0.01));

    // kS is equal to Fresnel
    vec3 kS = F;
    // for energy conservation, the diffuse and specular light can't
    // be above 1.0 (unless the surface emits light); to preserve this
    // relationship the diffuse component (kD) should equal 1.0 - kS.
    vec3 kD = vec3(1.0) - kS;
    // multiply kD by the inverse metalness such that only non-metals 
    // have diffuse lighting, or a linear blend if partly metal (pure metals
    // have no diffuse light).
    kD *= 1.0 - metallic;	  

    // scale light by NdotL
    float NdotL = max(dot(N, L), 0.0);   

    // add to outgoing radiance Lo
    Lo = (kD * albedo / PI + specular) * radiance * NdotL;  // note that we already multiplied the BRDF by the Fresnel (kS) so we won't multiply by kS again

	if (!FEReceiveShadows)
		return Lo;

	float shadow = 0.0;
	float distanceToCam = length(mix(FECameraPosition, directionalLight.frozenCascadesCameraPosition.xyz, directionalLight.frozenCascadesCameraPosition.w) - getWorldPosition());

	// first cascade
	vec4 vertexInLightSpace = directionalLight.CSM0 * vec4(getWorldPosition(), 1.0);
	vec3 projCoords = vertexInLightSpace.xyz / vertexInLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5;
	if (distanceToCam <= directionalLight.CSMSizes[0] && IsInsideShadowMap(projCoords))
	{
		shadow = shadowCalculationCSM0(vertexInLightSpace, normal, lightDirection);
		return (Lo * (1.0 - shadow));
	}
	
	// second cascade
	if (directionalLight.activeCascades > 1)
	{
		vertexInLightSpace = directionalLight.CSM1 * vec4(getWorldPosition(), 1.0);
		projCoords = vertexInLightSpace.xyz / vertexInLightSpace.w;
		projCoords = projCoords * 0.5 + 0.5;
		if (distanceToCam <= directionalLight.CSMSizes[1] && IsInsideShadowMap(projCoords))
		{
			shadow = shadowCalculationCSM1(vertexInLightSpace, normal, lightDirection);
			return (Lo * (1.0 - shadow));
		}
	}

	// third cascade
	if (directionalLight.activeCascades > 2)
	{
		vertexInLightSpace = directionalLight.CSM2 * vec4(getWorldPosition(), 1.0);
		projCoords = vertexInLightSpace.xyz / vertexInLightSpace.w;
		projCoords = projCoords * 0.5 + 0.5;
		if (distanceToCam <= directionalLight.CSMSizes[2] && IsInsideShadowMap(projCoords))
		{
			shadow = shadowCalculationCSM2(vertexInLightSpace, normal, lightDirection);
			return (Lo * (1.0 - shadow));
		}
	}

	// fourth(last) cascade
	if (directionalLight.activeCascades > 3)
	{
		vertexInLightSpace = directionalLight.CSM3 * vec4(getWorldPosition(), 1.0);
		projCoords = vertexInLightSpace.xyz / vertexInLightSpace.w;
		projCoords = projCoords * 0.5 + 0.5;
		if (distanceToCam <= directionalLight.CSMSizes[3] && IsInsideShadowMap(projCoords))
		{
			shadow = shadowCalculationCSM3(vertexInLightSpace, normal, lightDirection);
			// fading of last cascade
			shadow *= clamp((directionalLight.CSMSizes[3] - distanceToCam) / (directionalLight.CSMSizes[3] * 0.1), 0.0, 1.0);
			vec2 distanceToBorder = min(projCoords.xy, 1.0 - projCoords.xy);
			shadow *= clamp(min(distanceToBorder.x, distanceToBorder.y) / 0.05, 0.0, 1.0);
			return (Lo * (1.0 - shadow));
		}
	}

	return (Lo * (1.0 - shadow));
}

// Depth that the projection matrix of the shadow map writes for this point.
float GetDepthInLocalLightShadowMap(vec3 LightToPoint, float FarPlane)
{
	// Same value as in FERenderer::RenderLocalLightShadowMaps.
	const float NearPlane = 0.05;
	vec3 AbsoluteOffset = abs(LightToPoint);
	float Distance = max(AbsoluteOffset.x, max(AbsoluteOffset.y, AbsoluteOffset.z));

	return (FarPlane + NearPlane - 2.0 * FarPlane * NearPlane / Distance) / (FarPlane - NearPlane) * 0.5 + 0.5;
}

// 1.0 for a point in the light, 0.0 for a point in the shadow.
float GetLocalLightVisibility(FELight light, vec3 normal, vec3 fragPosition)
{
	float ShadowMapIndex = light.typeAndAngles.w;
	if (ShadowMapIndex < 0.0)
		return 1.0;

	vec3 LightToPoint = fragPosition - light.position.xyz;
	float TexelSize = 2.0 * length(LightToPoint) / textureSize(LocalLightShadowMaps, 0).x;
	float BlurRadius = light.color.w * TexelSize;

	// Point is moved away from the surface, otherwise the surface puts shadow on itself.
	LightToPoint += normal * (TexelSize * 2.0 + BlurRadius * 0.5);

	// Samples are in a circle that lies on the surface.
	vec3 Tangent = normalize(cross(normal, abs(normal.y) < 0.99 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0)));
	vec3 Bitangent = cross(normal, Tangent);
	float Angle = quick_hash(gl_FragCoord.xy) * 2.0 * PI;
	mat2 DiskRotation = mat2(cos(Angle), sin(Angle), -sin(Angle), cos(Angle));

	float Visibility = 0.0;
	for (int i = 0; i < NUM_BLUR_TAPS; i++)
	{
		vec2 Offset = DiskRotation * filterTaps[i] * BlurRadius;
		vec3 LightToSample = LightToPoint + Tangent * Offset.x + Bitangent * Offset.y;
		Visibility += texture(LocalLightShadowMaps, vec4(LightToSample, ShadowMapIndex), GetDepthInLocalLightShadowMap(LightToSample, light.position.w));
	}

	return Visibility / NUM_BLUR_TAPS;
}

vec3 pointLightColor(FELight light, vec3 normal, vec3 fragPosition, vec3 viewDir, vec3 baseColor)
{
	float range = light.position.w;
	float distance = length(light.position.xyz - fragPosition);
	if (distance >= range)
		return vec3(0.0);

	float rangeFade = 1.0 - pow(distance / range, 4.0);
	float attenuation = rangeFade * rangeFade / (1.0 + 0.09 * distance + 0.032 * (distance * distance));
	vec3 lightDirection = normalize(light.position.xyz - fragPosition);

	// diffuse part
	float diffuseFactor = max(dot(normal, lightDirection), 0.0);
	vec3 diffuseColor = diffuseFactor * light.color.xyz;
	// specular part
	vec3 reflectedDirection = reflect(-lightDirection, normal);
	float specularFactor = pow(max(dot(viewDir, reflectedDirection), 0.0), 32);
	float specularStrength = 0.5;
	specularStrength = max(specularStrength, 0.0);

	vec3 specular = specularStrength * specularFactor * light.color.xyz;

	return (baseColor * (diffuseColor * attenuation + specular * attenuation)) * GetLocalLightVisibility(light, normal, fragPosition);
}

vec3 spotLightColor(FELight light, vec3 normal, vec3 fragPosition, vec3 viewDir, vec3 baseColor)
{
	float range = light.position.w;
	float distance = length(light.position.xyz - fragPosition);
	if (distance >= range)
		return vec3(0.0);

	vec3 lightDirection = normalize(light.position.xyz - fragPosition);
	float theta = dot(lightDirection, normalize(-light.direction.xyz));
	if(theta > light.typeAndAngles.z)
	{
		float epsilon = light.typeAndAngles.y - light.typeAndAngles.z;
		float intensity = clamp((theta - light.typeAndAngles.z) / epsilon, 0.0, 1.0);
		float rangeFade = 1.0 - pow(distance / range, 4.0);
		float attenuation = rangeFade * rangeFade / (1.0 + 0.09 * distance + 0.032 * (distance * distance));

		// diffuse part
		float diffuseFactor = max(dot(normal, lightDirection), 0.0);
		vec3 diffuseColor = diffuseFactor * light.color.xyz;
		// specular part
		vec3 reflectedDirection = reflect(-lightDirection, normal);
		float specularFactor = pow(max(dot(viewDir, reflectedDirection), 0.0), 32);
		float specularStrength = 0.5;
		specularStrength = max(specularStrength, 0.0);

		vec3 specular = specularStrength * specularFactor * light.color.xyz;

		return (baseColor * (diffuseColor * attenuation * intensity + specular * attenuation * intensity)) * GetLocalLightVisibility(light, normal, fragPosition);
	}

	return vec3(0.0, 0.0, 0.0);
}