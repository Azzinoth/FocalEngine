layout (location = 0) in vec2 QuadCorner;
layout (location = 1) in vec4 PositionAndSize;
layout (location = 2) in vec4 Color;
layout (location = 3) in float Rotation;
layout (location = 4) in float FlipbookFrame;

@ViewMatrix@
@ProjectionMatrix@
uniform int FlipbookColumns;
uniform int FlipbookRows;
uniform int FlipbookFrameCount;

out vec2 CornerInQuad;
out vec2 UV;
out vec2 NextFrameUV;
flat out float PartOfNextFrame;
out vec4 ParticleColor;

vec2 GetUVInFlipbook(int Frame, vec2 UVInFrame)
{
	return (vec2(Frame % FlipbookColumns, Frame / FlipbookColumns) + UVInFrame) / vec2(FlipbookColumns, FlipbookRows);
}

void main(void)
{
	CornerInQuad = QuadCorner;
	// First row of a texture is the top of its picture.
	vec2 UVInFrame = vec2(QuadCorner.x, -QuadCorner.y) * 0.5 + 0.5;
	int Frame = int(FlipbookFrame);
	UV = GetUVInFlipbook(Frame, UVInFrame);
	NextFrameUV = GetUVInFlipbook((Frame + 1) % FlipbookFrameCount, UVInFrame);
	PartOfNextFrame = fract(FlipbookFrame);
	ParticleColor = Color;

	// Quad is built in view space, so it always faces the camera.
	vec4 CenterInView = FEViewMatrix * vec4(PositionAndSize.xyz, 1.0);
	vec2 RotatedCorner = mat2(cos(Rotation), sin(Rotation), -sin(Rotation), cos(Rotation)) * QuadCorner;
	CenterInView.xy += RotatedCorner * PositionAndSize.w * 0.5;
	gl_Position = FEProjectionMatrix * CenterInView;
}