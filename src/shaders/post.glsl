R"GLSL(#version 120
// Rich lighting, over the whole 3D image (Room::frame draws it into a texture first): a soft glow around
// bright parts, a tone curve, a slight vignette and smoothed edges, since that texture has no MSAA.
varying vec2 fragTexCoord;
uniform sampler2D texture0; // The image, with mipmaps for the glow.
uniform vec2 texel;          // One pixel, in texture coordinates.
vec3 fetch(vec2 uv) {
    return texture2D(texture0, uv).rgb;
}
float luma(vec3 c) {
    return dot(c, vec3(.299, .587, .114));
}
void main() {
    vec2 uv = fragTexCoord;
    // FXAA, the short form: blend along an edge where brightness jumps.
    vec3 middle = fetch(uv);
    float nw = luma(fetch(uv + vec2(-1., -1.) * texel)), ne = luma(fetch(uv + vec2(1., -1.) * texel));
    float sw = luma(fetch(uv + vec2(-1., 1.) * texel)), se = luma(fetch(uv + vec2(1., 1.) * texel));
    float lm = luma(middle);
    float lo = min(lm, min(min(nw, ne), min(sw, se))), hi = max(lm, max(max(nw, ne), max(sw, se)));
    vec2 dir = vec2(-((nw + ne) - (sw + se)), (nw + sw) - (ne + se));
    float reduce = max((nw + ne + sw + se) * .03125, .0078125);
    dir = clamp(dir / (min(abs(dir.x), abs(dir.y)) + reduce), -8., 8.) * texel;
    vec3 a = .5 * (fetch(uv - dir / 6.) + fetch(uv + dir / 6.));
    vec3 b = .5 * a + .25 * (fetch(uv - dir * .5) + fetch(uv + dir * .5));
    float lb = luma(b);
    vec3 color = lb < lo || lb > hi ? a : b;
    // Glow: the small mipmaps are the image blurred.
    vec3 blur = .4 * texture2D(texture0, uv, 3.).rgb + .35 * texture2D(texture0, uv, 4.5).rgb +
                .25 * texture2D(texture0, uv, 6.).rgb;
    color += .45 * max(blur - .5, 0.);
    if (lm == 0.) color = vec3(0.); // Never spill glow into unexplored floor.
    // A soft shoulder keeps the highlights from clipping, a gentle S adds contrast. The darks only get
    // darker: what the character does not see must stay hidden.
    color *= 1.1;
    vec3 over = max(color - .7, 0.);
    color = min(color, .7) + .3 * (1. - exp(-over / .3));
    color = mix(color, color * color * (3. - 2. * color), .3);
    // A touch more colour, warmer lights and cooler shadows.
    float l = luma(color);
    color = mix(vec3(l), color, 1.1) * mix(vec3(.97, .99, 1.04), vec3(1.03, 1., .96), l);
    // Corners a little darker.
    vec2 c = uv - .5;
    color *= mix(1., .8, smoothstep(.25, .75, dot(c, c) * 1.6));
    gl_FragColor = vec4(color, 1.);
}
)GLSL"
