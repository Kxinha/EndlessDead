R"GLSL(
void main() {
    if (passId == 1) { // Accumulate the best view of each spot with MAX blending.
        vec2 spot = bounds.xy + gl_FragCoord.xy / density;
        // The floor under the body is always known. Walls still block it.
        vec2 open = shadowsAt(spot).rg;
        float under = 1. - smoothstep(.36, .46, length(spot - eye.xy));
        gl_FragColor = vec4(max(visibility(spot, open.r), smoothstep(0., 1., open.r) * under),
                            max(visibility(spot, open.g), smoothstep(0., 1., open.g) * under), 0., 1.);
        return;
    }
    // Walls around the region reuse the visibility of the nearest floor.
    vec2 inset = .02 / bounds.zw;
    vec2 uv = clamp(fragTexCoord, inset, 1. - inset);
    float seen = texture2D(texture0, uv).r;
    vec2 spot = bounds.xy + uv * bounds.zw;
    float light = max(visibility(spot, shadowsAt(spot).r), seen * remembered);
    // Multiplied with the floor under it (Vision::draw).
    gl_FragColor = vec4(tint(spot) * light, 1.);
}
)GLSL"
