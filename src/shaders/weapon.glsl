R"GLSL(
#version 120
// Weapons, in the hands and on the floor: one texture read. The light is the same as on the characters
// (Avatar::update). Alpha of the texture is the shine: it adds a reflection of a plain room and a highlight.
varying vec2 uv;
varying vec3 normal;
uniform sampler2D texture0;
uniform vec4 colDiffuse; // Black and see-through draws the shadow on the floor.
void main() {
    if (colDiffuse.r == 0.) {
        gl_FragColor = colDiffuse;
        return;
    }
    vec4 skin = texture2D(texture0, uv);
    vec3 n = normalize(normal);
    float light = clamp(.77 + .36 * dot(n, vec3(-.51, .78, .36)) + .066 * n.y, 0., 1.2);
    // The camera always looks from the same side (Vision::pitch), so the reflection needs no position.
    const vec3 eye = vec3(.612, .5, .612);
    vec3 away = 2. * dot(n, eye) * n - eye;
    float room = .28 + .95 * smoothstep(-.35, .75, away.y);
    float spark = max(dot(away, vec3(-.51, .78, .36)), 0.);
    spark *= spark;
    spark *= spark;
    vec3 color = skin.rgb * mix(light, room * 1.12, skin.a * .75) + spark * spark * skin.a * .30;
    gl_FragColor = vec4(color, 1.);
}
)GLSL"
