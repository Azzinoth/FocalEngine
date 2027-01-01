in VS_OUT
{
	vec3 fragPosition;
} FS_IN;

layout (location = 0) out vec4 out_Color;

layout (binding = 0) uniform samplerCube SkyCubeTexture;
uniform float SkyRotation;
uniform vec3 SkyColor;
uniform float FinalColors;

void main(void)
{
	// Same direction of rotation as around the Y axis of an entity.
	float Angle = radians(SkyRotation);
	vec3 Direction = FS_IN.fragPosition;
	Direction.xz = mat2(cos(Angle), sin(Angle), -sin(Angle), cos(Angle)) * Direction.xz;

	vec3 TextureColor = pow(texture(SkyCubeTexture, Direction).rgb, vec3(2.2));
	// Reverse of the tone mapping, so the sky has the same colors as its texture.
	out_Color = vec4(-log(1.0 - min(TextureColor, vec3(0.99))) * SkyColor, 1.0);
	if (FinalColors > 0.5)
		out_Color.rgb = pow(1.0 - exp(-out_Color.rgb), vec3(1.0 / 2.2));
}