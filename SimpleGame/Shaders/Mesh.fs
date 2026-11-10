#version 330

in vec4 v_Color;
in vec2 v_Material;
in float v_Height;

layout(location=0) out vec4 FragColor;
// As SolidRect writes it: glow in red, figure in green.
layout(location=1) out vec4 Aux;

void main()
{
	// What is sunk below the ground stays hidden under it.
	if (v_Height < -0.02)
	{
		discard;
	}
	FragColor = v_Color;
	Aux = vec4(v_Material.x, v_Material.y, 0.0, 1.0);
}
