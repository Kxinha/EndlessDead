// Active zombies that are not close enough for a full 3D model:
// position/yaw come from the CPU (instance transform + custom data).
shader_type spatial;
render_mode world_vertex_coords, cull_disabled, depth_draw_opaque, specular_disabled;

uniform sampler2D atlas : source_color, filter_linear_mipmap;
uniform float kinds = 8.0;
uniform float per_row = 2.0;
uniform float frames = 8.0;
uniform float dirs = 8.0;
uniform float clock = 0.0;

varying vec2 v_uv;

void vertex() {
	vec3 pos = MODEL_MATRIX[3].xyz;
	float scl = length(MODEL_MATRIX[0].xyz);
	vec4 c = INSTANCE_CUSTOM;   // x yaw, y anim rate, z kind, w phase
	vec3 cam = INV_VIEW_MATRIX[3].xyz;
	vec3 to_cam = vec3(cam.x - pos.x, 0.0, cam.z - pos.z);
	to_cam /= max(length(to_cam), 0.001);
	vec3 right = vec3(to_cam.z, 0.0, -to_cam.x);
	vec2 q = vec2(UV.x - 0.5, 1.0 - UV.y);
	VERTEX = pos + right * q.x * scl + vec3(0.0, q.y * 2.0 * scl, 0.0);
	NORMAL = to_cam;
	float view = atan(-to_cam.x, -to_cam.z);
	float rel = mod(c.x - view + 6.2831 * 2.0 + 3.14159 / dirs, 6.2831);
	float dir_i = floor(rel / 6.2831 * dirs);
	float fr = c.y > 0.01 ? floor(mod(clock * c.y + c.w, 1.0) * frames) : 0.0;
	float kk = c.z;
	float col = mod(kk, per_row);
	float row = floor(kk / per_row);
	v_uv = vec2((col * frames + fr + UV.x) / (frames * per_row), (row * dirs + dir_i + UV.y) / (ceil(kinds / per_row) * dirs));
}

void fragment() {
	vec4 col = texture(atlas, v_uv);
	if (col.a < 0.5) { discard; }
	ALBEDO = col.rgb;
	ROUGHNESS = 1.0;
}
