R"GLSL(
// Walls and furniture in 3D. Each vertex carries a ground point (texture coordinate, in metres) chosen by
// src/props.cpp: just outside a solid face, on the eye's side of a solid top, a little inside a low piece.
// The face is lit as much as the character sees that point of the floor, or as much as it was seen before.
// The alpha of the colour is the material: its grey detail comes from detailA (1 to 4) or detailB (5 to 8).
// With rich lighting the light map tints it, faces darken near the floor and glazed, metal and stone ones shine.
varying vec4 fragColor;
varying vec3 fragPosition;
varying vec3 fragNormal;
uniform float opacity;
uniform sampler2D detailA;
uniform sampler2D detailB;
uniform sampler2D paintMap; // Paint of the walls in each room: colour, and the material in alpha.
// The 2x2 Bayer ranks are 0, 2 on the first row and 3, 1 on the second.
float bayer2(vec2 p) {
    return 2. * p.x + 3. * p.y - 4. * p.x * p.y;
}
void main() {
    // Depth pass of the see-through furniture (Room::frame): no colour is written.
    if (opacity == 0.) {
        gl_FragColor = vec4(0.);
        return;
    }
    vec2 spot = fragTexCoord;
    vec2 uv = clamp((spot - bounds.xy) / bounds.zw, .001, .999);
    // A piece is drawn once part of it was seen. Its faces never seen stay dim, not black:
    // next to lit ones, black stripes and squares read as defects.
    // Walls carry 128 more: furniture never shades them, or its outline would be drawn on the wall behind.
    float id = floor(fragColor.a * 255. + .5);
    bool wall = id > 127.;
    if (wall) id -= 128.;
    vec2 open = shadowsAt(spot).rg, known = texture2D(texture0, uv).rg;
    float light = max(max(visibility(spot, wall ? open.g : open.r), (wall ? known.g : known.r) * remembered), .5 * remembered);
    if (id == 15.) light = .35 + .6 * remembered; // Tops of walls: one tone, whoever looks.
    vec3 n = normalize(fragNormal);
    float shade = mix(.7 + .1 * n.x - .1 * n.z, 1., clamp(n.y, 0., 1.)); // Slanted faces in between.
    // Two metres per repeat, on the plane of the face.
    vec2 st = (n.y > .5 ? fragPosition.xz : vec2(fragPosition.x + fragPosition.z, -fragPosition.y)) * .5;
    vec3 base = fragColor.rgb;
    bool lamp = id == 10.;
    if (lamp) id = 4.;
    float px = fwidth(fragPosition.y); // Metres in a pixel, up the face.
    if (id == 9.) { // Inner face of a wall: the paint of the room in front of it, or plain plaster.
        vec4 paint = texture2D(paintMap, uv);
        base = paint.a > 0. ? paint.rgb : base;
        id = paint.a > 0. ? floor(paint.a * 255. + .5) : 1.;
    }
    // The materials of the furniture borrow a texture at their own scale: what they are stays the same over a face,
    // so the mipmaps stay right.
    float kind = id, gain = 1.;
    if (id > 15.5) {
        if (id < 16.5) st *= vec2(.8, 1.5), gain = 1.25, id = 3.;
        else if (id < 17.5) st = st.yx * vec2(.8, 1.5), gain = 1.25, id = 3.;
        else if (id < 18.5) st *= 3., gain = .75, id = 7.;
        else if (id < 19.5) st *= .8, gain = 1.1, id = 4.;
        else if (id < 20.5) st *= vec2(.12, 3.), gain = .24, id = 3.;
        else if (id < 21.5) st *= 1.3, gain = .5, id = 7.;
        else if (id < 22.5) st *= 4., gain = .9, id = 7.;
        else if (id < 23.5) st *= .9, gain = .8, id = 8.;
        else if (id < 24.5) id = 11.;
        else id = 7.; // Concrete blocks.
    }
    if (kind == 7.) st *= .5; // Bare concrete is cast in large, soft patches.
    // Both fetches always: a branch around them would break the mipmaps at the edges of faces.
    vec4 a = texture2D(detailA, st), b = texture2D(detailB, st);
    float grain = id < .5 ? .5 : dot(a, vec4(equal(vec4(id), vec4(1., 2., 3., 4.)))) +
                                 dot(b, vec4(equal(vec4(id), vec4(5., 6., 7., 8.))));
    // Keep only a faint suggestion of plaster and timber. Glazed wall tiles keep their grout.
    if (id == 1.) grain = mix(.5, grain, .38);
    if (id == 2.) base = mix(base, vec3(.40, .38, .34), .8 * smoothstep(.56, .70, grain)); // Mortar is grey, not brick.
    if (kind == 6.) { // Tiles: above the middle grey the texture is the grout.
        base = mix(base, vec3(.47, .46, .44), clamp(grain * 2. - 1., 0., 1.));
        grain = min(grain, .5) * 1.08;
    }
    if (kind == 7. || kind == 25.) grain = .5 + (grain - .5) * .42 + (a.r - .5) * .8;
    // Panels of the walls: shuttering of concrete with the holes of its ties, slabs of stone, sheets of metal or glass.
    if (wall && n.y < .5 && (kind == 5. || kind == 7. || kind == 8. || kind > 23.)) {
        bool poured = kind == 7., slabs = kind == 8., blocks = kind == 25.;
        vec2 size = poured ? vec2(1.2, 1.35) : slabs ? vec2(1.2, .675) : blocks ? vec2(.4, .2) : vec2(1.2, .9);
        vec2 at = vec2(fragPosition.x + fragPosition.z, fragPosition.y) / size;
        if (slabs || blocks) at.x += .5 * mod(floor(at.y), 2.);
        if (slabs) grain = mix(.5, grain, .3);
        vec2 in01 = fract(at), away = min(in01, 1. - in01) * size;
        float line = 1. - smoothstep(blocks ? .005 : .003, (blocks ? .005 : .003) + 1.6 * px, min(away.x, away.y));
        line *= clamp(.012 / px, .25, 1.); // Thinner than a pixel from afar.
        float tone = fract(sin(dot(floor(at), vec2(12.9898, 78.233))) * 437.585);
        base *= (1. + (tone - .5) * (slabs || blocks ? .13 : .06)) * (1. - (poured || slabs ? .28 : .36) * line);
        if (poured) {
            float tie = length((abs(in01 - .5) - vec2(.25, .27)) * size);
            base *= 1. - .34 * (1. - smoothstep(.012, .012 + 1.6 * px, tie));
        }
    }
    if (id == 3. && kind < 4.) grain = mix(.5, grain, wall ? .22 : .5);
    if (id == 13.) {
        grain = mix(.5, b.r, .18); // Enamel keeps the metal highlight with less mottling.
        id = 5.;
    }
    if (id == 11. || id == 15.) grain = .5; // Smooth porcelain, plain cuts.
    if (id == 12.) {
        // Broad diagonal reflections in the blue silvering, fixed to the world.
        float stripe = fract((fragPosition.x + fragPosition.z - fragPosition.y * .63) * 1.18);
        grain = .49 + .065 * (1. - smoothstep(.10, .26, abs(stripe - .5)));
    }
    if (kind > 15.5) {
        float raw = grain;
        grain = .5 + (grain - .5) * gain;
        if (kind == 21.) { // Rust comes through where the paint is thin, more of it near the ground.
            float rust = smoothstep(.45, .37, raw - .035 * smoothstep(.9, 0., fragPosition.y) + .02);
            base = mix(base, vec3(.36, .22, .14), .75 * rust);
        }
        if (kind == 24.) { // The room on a varnished face, as a soft light band.
            float band = fract((fragPosition.x - fragPosition.z) * .5 + fragPosition.y * .35);
            grain = .47 + .10 * smoothstep(.30, .5, band) * (1. - smoothstep(.5, .78, band));
        }
    }
    // Furniture is darker next to the floor it stands on.
    if (!wall && n.y < .5 && kind != 14.) shade *= mix(.82, 1., smoothstep(0., .45, fragPosition.y));
    // Tops overlap where walls meet: the same place needs the same light, or they flicker.
    vec3 lighting = light * tint(id == 15. ? fragPosition.xz : spot);
    vec3 color = base * (2. * grain) * shade * lighting;
    if (rich > .5) {
        // Less light reaches the foot of walls and furniture.
        float low = n.y > .5 ? 1. : mix(.66, 1., smoothstep(0., .7, fragPosition.y));
        // Broad highlights on horizontal surfaces from a light across the room.
        vec3 between = normalize(vec3(-.4, .9, -.5) + vec3(.61, .5, .61));
        float shine = id == 11. ? .13 : id == 5. ? .23 : id == 6. ? .14 : id == 8. ? .10 : id == 3. ? .025 : 0.;
        if (kind > 15.5) shine = kind == 20. ? .22 : kind == 23. ? .2 : kind == 24. ? .26 : kind == 18. ? .08 : kind < 17.5 ? .05 : .02;
        float spec = shine * pow(max(dot(n, between), 0.), 28.);
        color = color * low + spec * lighting;
        if (lamp)
            color += vec3(.85, .62, .30) * light * (grain + .5);
    }
    // A locator LED emits its own light, still subject to sight and exploration.
    if (id == 14.) color = base * min(1., light * 2.);
    // Keep five of sixteen pixels. Discard after texture reads to preserve mipmap derivatives.
    if (opacity < 0.) {
        vec2 p = mod(floor(gl_FragCoord.xy), 4.);
        if (4. * bayer2(mod(p, 2.)) + bayer2(floor(p * .5)) >= 5.) discard;
    }
    gl_FragColor = vec4(color, abs(opacity));
}
)GLSL"
