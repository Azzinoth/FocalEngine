layout (location = 0) in vec2 QuadCorner;
layout (location = 1) in vec4 PositionAndSize;
layout (location = 2) in vec4 Color;
layout (location = 3) in float Rotation;

@ViewMatrix@
@ProjectionMatrix@

out vec2 CornerInQuad;
out vec2 UV;
out vec4 ParticleColor;

void main(void)
{
	CornerInQuad = QuadCorner;
	// First row of a texture is the top of its picture.
	UV = vec2(QuadCorner.x, -QuadCorner.y) * 0.5 + 0.5;
	ParticleColor = Color;

	// Quad is built in view space, so it always faces the camera.
	vec4 CenterInView = FEViewMatrix * vec4(PositionAndSize.xyz, 1.0);
	vec2 RotatedCorner = mat2(cos(Rotation), sin(Rotation), -sin(Rotation), cos(Rotation)) * QuadCorner;
	CenterInView.xy += RotatedCorner * PositionAndSize.w * 0.5;
	gl_Position = FEProjectionMatrix * CenterInView;
}