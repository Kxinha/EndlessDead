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
// 0 is hidden and 1 is fully visible. Both ramps stay inside the visible side.
float visibility(vec2 point) {
    vec2 ray = point - eye.xy;
    float len = length(ray);
    float cone = dot(ray, eye.zw) - edgeCos * len;
    float lit = smoothstep(0., 1., texture2D(shadowMap, (point - bounds.xy) / bounds.zw).r);
    // Narrow the ramp near the eyes so no dark spot forms at the feet.
    return lit * smoothstep(0., clamp(.06 * len, .002, softness), cone);
}
)GLSL"
