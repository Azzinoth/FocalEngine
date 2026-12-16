layout (location = 0) in vec2 QuadCorner;
layout (location = 1) in vec4 PositionAndSize;
layout (location = 2) in vec4 Color;

@ViewMatrix@
@ProjectionMatrix@

out vec2 CornerInQuad;
out vec4 ParticleColor;

void main(void)
{
	CornerInQuad = QuadCorner;
	ParticleColor = Color;

	// Quad is built in view space, so it always faces the camera.
	vec4 CenterInView = FEViewMatrix * vec4(PositionAndSize.xyz, 1.0);
	CenterInView.xy += QuadCorner * PositionAndSize.w * 0.5;
	gl_Position = FEProjectionMatrix * CenterInView;
}
