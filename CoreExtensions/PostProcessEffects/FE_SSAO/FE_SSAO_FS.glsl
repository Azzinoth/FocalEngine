in vec2 textureCoords;

@ViewMatrix@
@ProjectionMatrix@

@MaterialTextures@

layout (location = 0) out vec4 outColor;

uniform int SampleCount;

uniform float Bias;
uniform float Radius;
uniform float Strength;

#define NormalTexture textures[1]
#define DepthTexture textures[5]

float DepthToViewZ(float Depth)
{
	return -FEProjectionMatrix[3][2] / (Depth * 2.0 - 1.0 + FEProjectionMatrix[2][2]);
}

vec3 ScreenUVToViewPosition(vec2 ScreenUV, float ViewZ)
{
	vec2 Shift = vec2(FEProjectionMatrix[2][0], FEProjectionMatrix[2][1]);
	vec2 Scale = vec2(FEProjectionMatrix[0][0], FEProjectionMatrix[1][1]);
	return vec3((ScreenUV * 2.0 - 1.0 + Shift) * -ViewZ / Scale, ViewZ);
}

vec2 ViewPositionToScreenUV(vec3 Position)
{
	vec2 Shift = vec2(FEProjectionMatrix[2][0], FEProjectionMatrix[2][1]);
	vec2 Scale = vec2(FEProjectionMatrix[0][0], FEProjectionMatrix[1][1]);
	return (Position.xy * Scale / -Position.z - Shift) * 0.5 + 0.5;
}

float GetVisibleSurfaceViewZ(vec2 ScreenUV)
{
	return DepthToViewZ(textureLod(DepthTexture, ScreenUV, 0.0).r);
}

vec3 GetViewNormal(vec3 ViewPosition)
{
	vec3 Normal = mat3(FEViewMatrix) * texture(NormalTexture, textureCoords).rgb;
	return dot(Normal, Normal) > 0.0 ? normalize(Normal) : normalize(-ViewPosition);
}

float InterleavedGradientNoise(vec2 PixelPosition)
{
	return fract(52.9829189 * fract(dot(PixelPosition, vec2(0.06711056, 0.00583715))));
}

// Direction around Z axis with cosine distribution.
vec3 GetHemisphereDirection(int Index, float Noise)
{
	float Angle = 6.2831853 * (Noise + float(Index) * 0.61803399);
	float SinSquared = fract(Noise + float(Index) * 0.75487767);
	return vec3(sqrt(SinSquared) * vec2(cos(Angle), sin(Angle)), sqrt(1.0 - SinSquared));
}

void main(void)
{
	float Depth = texture(DepthTexture, textureCoords).r;
	// Blur needs distance, limit is because of 16 bit float format.
	float ViewZ = max(DepthToViewZ(Depth), -65000.0);
	outColor = vec4(1.0, ViewZ, 0.0, 1.0);
	if (Depth == 1.0)
		return;

	vec3 ViewPosition = ScreenUVToViewPosition(textureCoords, ViewZ);
	vec3 Normal = GetViewNormal(ViewPosition);
	vec3 Tangent = normalize(cross(Normal, abs(Normal.z) < 0.9 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0)));
	mat3 TangentToView = mat3(Tangent, cross(Normal, Tangent), Normal);

	float Noise = InterleavedGradientNoise(gl_FragCoord.xy);
	// Precision of the depth buffer is lower far from the camera.
	float DistanceBias = Bias - ViewZ * 0.0005;

	float TotalOcclusion = 0.0;
	float UsedSampleCount = 0.0;
	for (int i = 0; i < SampleCount; i++)
	{
		// More samples are close to the surface, they are responsible for small details.
		float DistancePart = (float(i) + Noise) / float(SampleCount);
		float SampleDistance = Radius * mix(0.05, 1.0, DistancePart * DistancePart);
		vec3 SamplePosition = ViewPosition + TangentToView * GetHemisphereDirection(i, Noise) * SampleDistance;

		// Nothing is known about surfaces outside of the screen.
		vec2 SampleUV = ViewPositionToScreenUV(SamplePosition);
		if (SampleUV != clamp(SampleUV, 0.0, 1.0))
			continue;

		UsedSampleCount += 1.0;
		float SurfaceViewZ = GetVisibleSurfaceViewZ(SampleUV);
		if (SamplePosition.z < SurfaceViewZ - DistanceBias)
			TotalOcclusion += smoothstep(0.0, 1.0, Radius / abs(ViewZ - SurfaceViewZ));
	}

	float Visibility = clamp(1.0 - TotalOcclusion / max(UsedSampleCount, 1.0), 0.001, 1.0);
	outColor.r = pow(Visibility, Strength);
}
