in vec2 textureCoords;
// Red is SSAO, green is view space Z.
@Texture@ SSAOTexture;
uniform vec2 FEBlurDirection;

out vec4 out_Color;

#define KERNEL_RADIUS 3
#define DEPTH_TOLERANCE 0.02

void main(void)
{
	ivec2 PixelPosition = ivec2(gl_FragCoord.xy);
	ivec2 LastPixel = textureSize(SSAOTexture, 0) - 1;

	vec2 Center = texelFetch(SSAOTexture, PixelPosition, 0).rg;
	float Sum = Center.r;
	float WeightSum = 1.0;

	for (int i = -KERNEL_RADIUS; i <= KERNEL_RADIUS; i++)
	{
		if (i == 0)
			continue;

		ivec2 SamplePosition = clamp(PixelPosition + ivec2(FEBlurDirection) * i, ivec2(0), LastPixel);
		vec2 Sample = texelFetch(SSAOTexture, SamplePosition, 0).rg;

		float DepthWeight = max(0.0, 1.0 - abs(Sample.g - Center.g) / (-Center.g * DEPTH_TOLERANCE));
		float Weight = DepthWeight * (1.0 - abs(float(i)) * 0.15);
		Sum += Sample.r * Weight;
		WeightSum += Weight;
	}

	out_Color = vec4(Sum / WeightSum, Center.g, 0.0, 1.0);
}
