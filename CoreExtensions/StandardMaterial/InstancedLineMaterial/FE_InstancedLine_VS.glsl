// X is 0 for the start of the line and 1 for its end, Y is the side of the line.
layout (location = 0) in vec3 Corner;
layout (location = 1) in vec3 StartPoint;
layout (location = 2) in vec3 EndPoint;
layout (location = 3) in vec3 Color;
layout (location = 4) in float Width;

@WorldMatrix@
@ViewMatrix@
@ProjectionMatrix@

uniform vec2 Resolution;
uniform float RenderScale;

flat out vec3 LineColor;
flat out float HalfWidthInPixels;
flat out float LengthInPixels;
// X is along the line from its start, Y is across the line from its middle.
noperspective out vec2 PositionInLineInPixels;

void main(void)
{
	LineColor = Color;
	HalfWidthInPixels = Width * 10.0 * RenderScale * 0.5;

	vec3 Start = (FEViewMatrix * FEWorldMatrix * vec4(StartPoint, 1.0)).xyz;
	vec3 End = (FEViewMatrix * FEWorldMatrix * vec4(EndPoint, 1.0)).xyz;

	// Part of the line that is closer than the near plane is cut off.
	float NearZ = FEProjectionMatrix[3][2] / (1.0 - FEProjectionMatrix[2][2]);
	if (Start.z > NearZ && End.z > NearZ)
	{
		gl_Position = vec4(0.0, 0.0, 2.0, 1.0);
		return;
	}

	if (Start.z > NearZ)
	{
		Start = mix(Start, End, (NearZ - Start.z) / (End.z - Start.z));
	}
	else if (End.z > NearZ)
	{
		End = mix(End, Start, (NearZ - End.z) / (Start.z - End.z));
	}

	vec4 StartInClipSpace = FEProjectionMatrix * vec4(Start, 1.0);
	vec4 EndInClipSpace = FEProjectionMatrix * vec4(End, 1.0);
	vec2 StartInPixels = StartInClipSpace.xy / StartInClipSpace.w * Resolution * 0.5;
	vec2 EndInPixels = EndInClipSpace.xy / EndInClipSpace.w * Resolution * 0.5;

	LengthInPixels = length(EndInPixels - StartInPixels);
	vec2 Along = LengthInPixels > 0.001 ? (EndInPixels - StartInPixels) / LengthInPixels : vec2(1.0, 0.0);
	vec2 Across = vec2(-Along.y, Along.x);

	// Quad is one pixel larger than the line, to have place for smooth edges.
	float Extent = max(HalfWidthInPixels, 0.5) + 1.0;
	bool bIsEnd = Corner.x > 0.5;
	PositionInLineInPixels = vec2(bIsEnd ? LengthInPixels + Extent : -Extent, Corner.y > 0.0 ? Extent : -Extent);
	vec2 CornerInPixels = StartInPixels + Along * PositionInLineInPixels.x + Across * PositionInLineInPixels.y;

	// Quad faces the camera, so a part of a line that lies on a tilted surface would be inside that surface. To prevent it line is drawn a little closer to the camera.
	float PixelSizeAtUnitDistance = 2.0 / (Resolution.y * FEProjectionMatrix[1][1]);
	float PullToCamera = min(Extent * PixelSizeAtUnitDistance * 4.0, 0.02);
	vec4 PulledInClipSpace = FEProjectionMatrix * vec4((bIsEnd ? End : Start) * (1.0 - PullToCamera), 1.0);
	gl_Position = vec4(CornerInPixels / (Resolution * 0.5) * PulledInClipSpace.w, PulledInClipSpace.zw);
}