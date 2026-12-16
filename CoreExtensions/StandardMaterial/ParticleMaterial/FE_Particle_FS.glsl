in vec2 CornerInQuad;
in vec4 ParticleColor;

out vec4 OutColor;

void main(void)
{
	// Without a texture, particle is a soft round dot.
	float Falloff = clamp(1.0 - length(CornerInQuad), 0.0, 1.0);
	OutColor = vec4(ParticleColor.rgb, ParticleColor.a * Falloff);
}
