@In_Position@
@In_UV@
@In_Normal@
@In_Tangent@

@ViewMatrix@
@ProjectionMatrix@

out VS_OUT
{
	vec3 fragPosition;
} vs_out;

void main(void)
{
	vs_out.fragPosition = FEPosition;

	// Sky is around the camera and has the largest depth, so position and scale of the entity do not matter.
	vec4 ClipPosition = FEProjectionMatrix * vec4(mat3(FEViewMatrix) * FEPosition, 1.0);
	gl_Position = ClipPosition.xyww;
}