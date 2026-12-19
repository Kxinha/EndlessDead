R"GLSL(
void main() {
    if (passId == 1) { // Accumulate the best view of each spot with MAX blending.
        vec2 spot = bounds.xy + gl_FragCoord.xy / density;
        // The floor under the body is always known. Walls still block it.
        float open = smoothstep(0., 1., texture2D(shadowMap, (spot - bounds.xy) / bounds.zw).r);
        float under = open * (1. - smoothstep(.36, .46, length(spot - eye.xy)));
        gl_FragColor = vec4(vec3(max(visibility(spot), under)), 1.);
        return;
    }
    // Walls around the region reuse the visibility of the nearest floor.
    vec2 inset = .02 / bounds.zw;
    vec2 uv = clamp(fragTexCoord, inset, 1. - inset);
    float seen = texture2D(texture0, uv).r;
    float light = max(visibility(bounds.xy + uv * bounds.zw), seen * remembered);
    gl_FragColor = vec4(0., 0., 0., 1. - light);
}
)GLSL"
