R"GLSL(#version 120
varying vec2 fragTexCoord;
uniform sampler2D texture0;
uniform vec4 eye;
uniform vec4 bounds;
uniform sampler2D shadowMap;
uniform float density;
uniform float edgeCos;
uniform float softness;
uniform float remembered;
uniform int passId;
// Light of each spot of the floor (Room::loadDecor): daylight from the windows, lamps, a dim ambient indoors.
// Basic mode uses the same map for room switches only.
uniform sampler2D lightMap;
uniform float rich; // 1 with the rich lighting option.
vec3 tint(vec2 point) {
    return texture2D(lightMap, (point - bounds.xy) / bounds.zw).rgb;
}
// 0 is hidden and 1 is fully visible. Both ramps stay inside the visible side.
// open: the shadow mask there. Red has every shadow, green only those of walls (Vision::castShadows).
float visibility(vec2 point, float open) {
    if (eye.z == 0. && eye.w == 0.) return 1.; // Showroom.
    vec2 ray = point - eye.xy;
    float len = length(ray);
    float cone = dot(ray, eye.zw) - edgeCos * len;
    float lit = smoothstep(0., 1., open);
    // Narrow the ramp near the eyes so no dark spot forms at the feet.
    return lit * smoothstep(0., clamp(.06 * len, .002, softness), cone);
}
vec4 shadowsAt(vec2 point) {
    return texture2D(shadowMap, (point - bounds.xy) / bounds.zw);
}
)GLSL"
