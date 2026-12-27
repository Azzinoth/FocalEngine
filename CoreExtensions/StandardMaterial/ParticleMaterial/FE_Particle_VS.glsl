layout (location = 0) in vec2 QuadCorner;
layout (location = 1) in vec4 PositionAndSize;
layout (location = 2) in vec4 Color;
layout (location = 3) in float Rotation;
layout (location = 4) in float FlipbookFrame;
layout (location = 5) in vec3 Velocity;

@ViewMatrix@
@ProjectionMatrix@
uniform int FlipbookColumns;
uniform int FlipbookRows;
uniform int FlipbookFrameCount;
uniform float StretchBySpeed;
uniform vec3 QuadRightInView;
uniform vec3 QuadUpInView;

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

	vec4 PositionInView = FEViewMatrix * vec4(PositionAndSize.xyz, 1.0);
	vec2 UpDirection = vec2(-sin(Rotation), cos(Rotation));
	if (StretchBySpeed > 0.0)
	{
		vec3 VelocityInView = mat3(FEViewMatrix) * Velocity;
		// Direction in which the particle moves on the screen, with perspective.
		vec2 DirectionOnScreen = PositionInView.xy * VelocityInView.z - VelocityInView.xy * PositionInView.z;
		UpDirection = length(DirectionOnScreen) > 0.0 ? normalize(DirectionOnScreen) : vec2(0.0, 1.0);
		PositionInView.xyz += VelocityInView * StretchBySpeed * QuadCorner.y * 0.5;
	}

	vec2 RightDirection = vec2(UpDirection.y, -UpDirection.x);
	vec2 OffsetInQuad = (RightDirection * QuadCorner.x + UpDirection * QuadCorner.y) * PositionAndSize.w * 0.5;
	PositionInView.xyz += QuadRightInView * OffsetInQuad.x + QuadUpInView * OffsetInQuad.y;
	gl_Position = FEProjectionMatrix * PositionInView;
}