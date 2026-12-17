// One million zombies: every instance is a camera facing card that walks
// around its home point on its own clock. Positions are a pure function of
// (home, phase, speed, time), so the CPU and every LAN peer agree without
// sending anything. Zombies close to a player are hidden here and simulated
// for real on the CPU instead.
shader_type spatial;
render_mode world_vertex_coords, cull_disabled, depth_draw_opaque, specular_disabled;

uniform sampler2D atlas : source_color, filter_linear_mipmap;
uniform float kinds = 8.0;
uniform float per_row = 2.0;          // atlas kinds stacked vertically
uniform float frames = 8.0;         // walk frames (columns)
uniform float dirs = 8.0;           // view directions (rows per kind)
uniform float wander_r = 2.6;
uniform float hide_r = 32.0;
uniform vec4 players[10];           // xyz + w>0.5 when used
uniform float clock = 0.0;          // shared world clock (seconds)
uniform float night = 0.0;

varying vec2 v_uv;
varying float v_shade;

vec2 wander(vec2 home, float ph, float sp, float t) {
	float a = t * 0.09 * sp + ph * 6.2831;
	float b = t * 0.071 * sp + ph * 17.0;
	return home + wander_r * vec2(sin(a) + 0.35 * sin(2.3 * b), cos(b * 1.13) + 0.35 * sin(1.7 * a));
}

void vertex() {
	vec3 home = MODEL_MATRIX[3].xyz;
	float scl = length(MODEL_MATRIX[0].xyz);
	vec4 c = INSTANCE_CUSTOM;
	float ph = c.x;
	float sp = c.y;
	float kind = c.z;
	float alive = c.w;
	float t = clock;
	vec2 p = wander(home.xz, ph, sp, t);
	vec2 p2 = wander(home.xz, ph, sp, t + 0.25);
	vec2 vel = p2 - p;
	float moving = step(0.004, length(vel));
	bool hide = alive < 0.5;
	for (int i = 0; i < 10; i++) {
		if (players[i].w > 0.5 && distance(players[i].xz, p) < hide_r) { hide = true; }
	}
	vec3 cam = INV_VIEW_MATRIX[3].xyz;
	vec3 to_cam = vec3(cam.x - p.x, 0.0, cam.z - p.y);
	float dist = length(to_cam);
	to_cam /= max(dist, 0.001);
	vec3 right = vec3(to_cam.z, 0.0, -to_cam.x);
	// quad corners come in as VERTEX in model space (-0.5..0.5, 0..1) before
	// world_vertex_coords moves them, so read the local quad from UV instead
	vec2 q = vec2(UV.x - 0.5, 1.0 - UV.y);
	float w = 1.0 * scl;
	float h = 2.0 * scl;
	vec3 wp = vec3(p.x, home.y, p.y) + right * q.x * w + vec3(0.0, q.y * h, 0.0);
	if (hide) { wp = vec3(p.x, -1000.0, p.y); }
	VERTEX = wp;
	NORMAL = to_cam;
	// facing angle vs view angle -> 8 sprite directions
	float face = atan(vel.x, vel.y);
	float view = atan(-to_cam.x, -to_cam.z);
	float rel = mod(face - view + 6.2831 * 2.0 + 3.14159 / dirs, 6.2831);
	float dir_i = floor(rel / 6.2831 * dirs);
	float fr = moving > 0.5 ? floor(mod(t * 1.6 * sp + ph * 8.0, 1.0) * frames) : 0.0;
	float kk = kind;
	float col = mod(kk, per_row);
	float row = floor(kk / per_row);
	v_uv = vec2((col * frames + fr + UV.x) / (frames * per_row), (row * dirs + dir_i + UV.y) / (ceil(kinds / per_row) * dirs));
	v_shade = 0.85 + 0.15 * fract(ph * 31.0);
}

void fragment() {
	vec4 col = texture(atlas, v_uv);
	if (col.a < 0.5) { discard; }
	ALBEDO = col.rgb * v_shade;
	ROUGHNESS = 1.0;
}
