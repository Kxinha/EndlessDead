// Roaming horde: every instance wanders around its home, computed here only.
// light_only: a zombie is seen only where the survivor's sight (a shadowed light) reaches.
shader_type canvas_item;
render_mode light_only;

uniform float clock = 0.0;
uniform vec2 players[10];
uniform float hide_r = 640.0;
uniform float wobble = 1.0;

const float R = 90.0;

void vertex() {
	vec4 c = INSTANCE_CUSTOM;
	vec2 home = c.xy;
	float ph = c.z;
	float pk = c.w;
	float kind = mod(pk, 8.0);
	float alive = floor(mod(pk, 16.0) / 8.0);
	float spd = floor(pk / 16.0) / 16.0 + 0.35;
	float t = clock * spd * 0.05 + ph;
	vec2 off = vec2(sin(t * 1.3 + ph * 5.0), cos(t * 0.9 + ph * 3.0)) * R;
	vec2 vel = vec2(cos(t * 1.3 + ph * 5.0) * 1.3, -sin(t * 0.9 + ph * 3.0) * 0.9);
	vec2 local = home + off;
	vec2 world = (MODEL_MATRIX * vec4(local, 0.0, 1.0)).xy;
	float hide = 0.0;
	for (int i = 0; i < 10; i++) {
		if (distance(world, players[i]) < hide_r) { hide = 1.0; }
	}
	float sc = 1.0;
	vec3 tint = vec3(1.0);
	if (kind > 1.5 && kind < 2.5) { sc = 0.95; tint = vec3(1.0, 0.92, 0.85); }
	else if (kind > 2.5 && kind < 3.5) { sc = 1.3; tint = vec3(0.75, 0.8, 0.7); }
	else if (kind > 3.5 && kind < 4.5) { sc = 1.75; tint = vec3(1.0, 0.55, 0.5); }
	else if (kind > 4.5 && kind < 5.5) { sc = 0.97; tint = vec3(1.3, 1.25, 1.25); }
	else if (kind > 5.5 && kind < 6.5) { sc = 0.75; tint = vec3(0.7, 0.65, 0.8); }
	else if (kind > 6.5) { sc = 1.0; tint = vec3(0.45, 0.32, 0.28); }
	float ang = atan(vel.y, vel.x) + sin(clock * 6.0 * spd + ph) * 0.12 * wobble;
	mat2 rot = mat2(vec2(cos(ang), sin(ang)), vec2(-sin(ang), cos(ang)));
	VERTEX = local + rot * (VERTEX * sc);
	if (alive < 0.5 || hide > 0.5) { VERTEX = vec2(0.0); }
	COLOR = vec4(tint, 1.0);
}

void fragment() {
	COLOR = texture(TEXTURE, UV) * COLOR;
}
