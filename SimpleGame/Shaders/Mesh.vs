#version 330

// Per vertex, from the model: metres, Y up, +Z forward; the face's normal;
// its material's colour and how much it glows.
in vec3 a_Position;
in vec3 a_Normal;
in vec3 a_Color;
in float a_Glow;

// Per instance: where it stands on screen (pixels from the window centre, at
// its foot) and its tile depth, which way it is turned (radians), how large,
// how lit and fogged where it stands, how washed toward white; a tint over
// its colours and how strongly its glowing parts glow; whether it is a figure.
in vec4 i_Base;  // x, y, depth, yaw
in vec4 i_Look;  // scale, shade, fog, flash
in vec4 i_Tint;  // r, g, b, glow
in vec4 i_Extra; // figure, pitch, roll, lift
in vec4 i_More;  // stretch along its own up axis

uniform vec2 u_Scale;            // pixels to clip space, zoom included
uniform float u_TilesPerMetre;   // across the ground
uniform float u_PixelsPerMetreUp;
uniform vec3 u_FogColor;

out vec4 v_Color;
out vec2 v_Material;
out float v_Height;

// The tile grid on screen: one tile along a ground axis moves this far.
const float kHalfTileWidth = 32.0;
const float kHalfTileHeight = 16.0;

void main()
{
	float c = cos(i_Base.w);
	float s = sin(i_Base.w);
	vec3 p = a_Position * i_Look.x;
	p.y *= i_More.x;
	// Tipped about where it is placed: its top forward (pitch, about the X
	// axis), then toward +X (roll, about the Z axis) - a limb swinging from
	// its joint. The normals go with it.
	float cp = cos(i_Extra.y);
	float sp = sin(i_Extra.y);
	float cr = cos(i_Extra.z);
	float sr = sin(i_Extra.z);
	p = vec3(p.x, p.y * cp - p.z * sp, p.y * sp + p.z * cp);
	p = vec3(p.x * cr + p.y * sr, -p.x * sr + p.y * cr, p.z);
	// Turned about the up axis, then model X along the grid's columns and
	// model Z along its rows - the same quarter view every tile is drawn in.
	vec3 turned = vec3(p.x * c + p.z * s, p.y, -p.x * s + p.z * c);
	float col = turned.x * u_TilesPerMetre;
	float row = turned.z * u_TilesPerMetre;
	vec2 screen = i_Base.xy + vec2((col - row) * kHalfTileWidth, -(col + row) * kHalfTileHeight + turned.y * u_PixelsPerMetreUp);

	// Depth by place on the ground alone, as every flat shape is sorted, so a
	// figure standing in front of a wall is never hidden by its top.
	float depth = i_Base.z + col + row;
	gl_Position = vec4(screen * u_Scale, 0.9 - depth / 1100.0, 1.0);

	// Lit as the boxes are: tops full, faces toward the lower right a little
	// less, toward the lower left less again.
	// A stretched face leans the other way from its stretch.
	vec3 face = normalize(vec3(a_Normal.x, a_Normal.y / i_More.x, a_Normal.z));
	vec3 tipped = vec3(face.x, face.y * cp - face.z * sp, face.y * sp + face.z * cp);
	tipped = vec3(tipped.x * cr + tipped.y * sr, -tipped.x * sr + tipped.y * cr, tipped.z);
	vec3 n = vec3(tipped.x * c + tipped.z * s, tipped.y, -tipped.x * s + tipped.z * c);
	float light = max(n.y, 0.0) * 1.0 + max(n.x, 0.0) * 0.70 + max(n.z, 0.0) * 0.44
		+ max(-n.x, 0.0) * 0.5 + max(-n.z, 0.0) * 0.5 + max(-n.y, 0.0) * 0.3;
	light = clamp(light, 0.3, 1.0);

	vec3 base = a_Color * i_Tint.rgb;
	vec3 color = base * light;
	color.b *= 1.08;
	// What glows is its own light, not lit by anything.
	float glow = a_Glow * i_Tint.a;
	color = mix(color, base, clamp(glow, 0.0, 1.0));

	color *= i_Look.y;
	color = mix(color, u_FogColor, i_Look.z);
	color = mix(color, vec3(1.0), i_Look.w);

	v_Color = vec4(color, 1.0);
	v_Material = vec2(glow, i_Extra.x);
	// Above the ground: its height about where it is placed, and that place's.
	v_Height = turned.y + i_Extra.w;
}
