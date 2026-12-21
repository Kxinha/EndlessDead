R"GLSL(
// Walls and furniture in 3D. Each vertex carries a ground point just outside its face (texture
// coordinate, in metres): the face is lit as much as the character sees that point of the floor, or
// as much as it was seen before. So a wall face lights exactly where the floor in front of it does.
varying vec4 fragColor;
uniform float opacity;
void main() {
    vec2 spot = fragTexCoord;
    // Tops of opaque pieces: alpha below 1 asks to look that far towards the eye, past the shadow core.
    float push = (1. - fragColor.a) * 2.55;
    vec2 back = eye.xy - spot;
    float far = length(back);
    if (push > 0. && far > .001)
        spot += back / far * min(push, far);
    vec2 uv = clamp((spot - bounds.xy) / bounds.zw, .001, .999);
    // A piece is drawn once part of it was seen. Its faces never seen stay very dark, not black,
    // so they read as the unknown side of something known instead of a hole.
    float light = max(max(visibility(spot), texture2D(texture0, uv).r * remembered), .16 * remembered);
    gl_FragColor = vec4(fragColor.rgb * light, opacity);
}
)GLSL"
