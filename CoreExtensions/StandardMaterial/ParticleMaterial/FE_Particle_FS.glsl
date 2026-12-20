in vec2 CornerInQuad;
in vec2 UV;
in vec4 ParticleColor;

@Texture@ ParticleTexture;
uniform int HasTexture;
uniform float FEGamma;

out vec4 OutColor;

void main(void)
{
	if (HasTexture == 0)
	{
		// Without a texture, particle is a soft round dot.
		float Falloff = clamp(1.0 - length(CornerInQuad), 0.0, 1.0);
		OutColor = vec4(ParticleColor.rgb, ParticleColor.a * Falloff);
		return;
	}

	// Colors of a texture are turned to linear space, as albedo of materials is.
	vec4 TextureColor = texture(ParticleTexture, UV);
	OutColor = vec4(pow(TextureColor.rgb, vec3(FEGamma)) * ParticleColor.rgb, TextureColor.a * ParticleColor.a);
}