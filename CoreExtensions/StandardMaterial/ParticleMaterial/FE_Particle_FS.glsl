in vec2 CornerInQuad;
in vec2 UV;
in vec2 NextFrameUV;
flat in float PartOfNextFrame;
in vec4 ParticleColor;

@Texture@ ParticleTexture;
@Texture@ SceneDepthTexture;
uniform int HasTexture;
uniform int BlendMode;
uniform float FEGamma;
uniform float FadeDistanceToSceneGeometry;
uniform float FadeDistanceToCamera;
uniform float FENearPlane;
uniform float FEFarPlane;

const int PremultipliedAlphaBlendMode = 4;
const int MultiplyBlendMode = 5;

out vec4 OutColor;

float GetDistanceFromCamera(float Depth)
{
	float NormalizedDeviceDepth = 2.0 * Depth - 1.0;
	return 2.0 * FENearPlane * FEFarPlane / (FEFarPlane + FENearPlane - NormalizedDeviceDepth * (FEFarPlane - FENearPlane));
}

// Colors of a texture are turned to linear space, as albedo of materials is.
vec4 GetTextureColor(vec2 TextureUV)
{
	vec4 TextureColor = texture(ParticleTexture, TextureUV);
	return vec4(pow(TextureColor.rgb, vec3(FEGamma)), TextureColor.a);
}

void main(void)
{
	vec4 Color = ParticleColor;
	if (FadeDistanceToSceneGeometry > 0.0)
	{
		// Scene depth has the size of the target of particles, so it is read at the pixel that is drawn.
		float DistanceToSceneGeometry = GetDistanceFromCamera(texelFetch(SceneDepthTexture, ivec2(gl_FragCoord.xy), 0).r) - GetDistanceFromCamera(gl_FragCoord.z);
		Color.a *= clamp(DistanceToSceneGeometry / FadeDistanceToSceneGeometry, 0.0, 1.0);
	}

	// Particle is fully transparent at the near plane, where it is cut off.
	if (FadeDistanceToCamera > 0.0)
		Color.a *= clamp((GetDistanceFromCamera(gl_FragCoord.z) - FENearPlane) / FadeDistanceToCamera, 0.0, 1.0);

	// Without a texture, particle is a soft round dot.
	vec4 TextureColor = vec4(1.0, 1.0, 1.0, clamp(1.0 - length(CornerInQuad), 0.0, 1.0));
	if (HasTexture != 0)
	{
		TextureColor = GetTextureColor(UV);
		if (PartOfNextFrame > 0.0)
			TextureColor = mix(TextureColor, GetTextureColor(NextFrameUV), PartOfNextFrame);
	}

	OutColor = TextureColor * Color;
	if (BlendMode == PremultipliedAlphaBlendMode)
	{
		// Colors of a texture are expected to be multiplied by its alpha already.
		OutColor.rgb *= HasTexture != 0 ? Color.a : OutColor.a;
	}
	else if (BlendMode == MultiplyBlendMode)
	{
		// Transparent parts leave the scene as it is.
		OutColor.rgb = mix(vec3(1.0), OutColor.rgb, OutColor.a);
	}
}