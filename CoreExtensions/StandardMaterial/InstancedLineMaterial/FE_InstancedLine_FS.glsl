flat in vec3 LineColor;
flat in float HalfWidthInPixels;
flat in float LengthInPixels;
noperspective in vec2 PositionInLineInPixels;

out vec4 OutColor;

void main(void)
{
	// Line that is thinner than a pixel is drawn one pixel wide and more transparent.
	float DrawnHalfWidth = max(HalfWidthInPixels, 0.5);
	float DistanceOutsideOfEnds = max(-PositionInLineInPixels.x, PositionInLineInPixels.x - LengthInPixels);
	float Alpha = clamp(DrawnHalfWidth + 0.5 - abs(PositionInLineInPixels.y), 0.0, 1.0);
	Alpha *= clamp(DrawnHalfWidth + 0.5 - DistanceOutsideOfEnds, 0.0, 1.0);
	Alpha *= min(HalfWidthInPixels * 2.0, 1.0);
	if (Alpha < 0.05)
		discard;

	OutColor = vec4(LineColor, Alpha);
}