in vec2 CornerInQuad;
in vec2 UV;
in vec4 ParticleColor;

@Texture@ ParticleTexture;
uniform int HasTexture;
uniform int BlendMode;
uniform float FEGamma;

const int PremultipliedAlphaBlendMode = 4;
const int MultiplyBlendMode = 5;

out vec4 OutColor;

void main(void)
{
	// Without a texture, particle is a soft round dot.
	vec4 TextureColor = vec4(1.0, 1.0, 1.0, clamp(1.0 - length(CornerInQuad), 0.0, 1.0));
	if (HasTexture != 0)
	{
		// Colors of a texture are turned to linear space, as albedo of materials is.
		TextureColor = texture(ParticleTexture, UV);
		TextureColor.rgb = pow(TextureColor.rgb, vec3(FEGamma));
	}

	OutColor = TextureColor * ParticleColor;
	if (BlendMode == PremultipliedAlphaBlendMode)
	{
		// Colors of a texture are expected to be multiplied by its alpha already.
		OutColor.rgb *= HasTexture != 0 ? ParticleColor.a : OutColor.a;
	}
	else if (BlendMode == MultiplyBlendMode)
	{
		// Transparent parts leave the scene as it is.
		OutColor.rgb = mix(vec3(1.0), OutColor.rgb, OutColor.a);
	}
}