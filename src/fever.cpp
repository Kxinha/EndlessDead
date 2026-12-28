#include "fever.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <vector>
namespace {
constexpr int wide = 768, high = 432;
struct Growth {
    std::vector<float> vein = std::vector<float>(wide * high), when = std::vector<float>(wide * high, 1);
    unsigned seed = 31;
    float roll() {
        seed = seed * 1664525u + 1013904223u;
        return float(seed >> 8) / 16777216.f;
    }
    void dot(float x, float y, float radius, float at) {
        const int r = int(radius + 2);
        for (int j = std::max(0, int(y) - r); j <= std::min(high - 1, int(y) + r); j++)
            for (int i = std::max(0, int(x) - r); i <= std::min(wide - 1, int(x) + r); i++) {
                const float much = std::clamp(1.15f * (1 - hypotf(float(i) - x, float(j) - y) / (radius + 1)), 0.f, 1.f); // Round, with soft edges.
                float &here = vein[j * wide + i];
                if (much > here)
                    here = much, when[j * wide + i] = at;
            }
    }
    // Wanders towards where it was going, thinner and thinner, and splits.
    void grow(float x, float y, float angle, float length, float radius, float at, int depth) {
        const float goal = angle;
        for (float gone = 0; gone < length; gone += 1.5f) {
            angle += (roll() - .5f) * .42f + .05f * (goal - angle);
            x += cosf(angle) * 1.5f, y += sinf(angle) * 1.5f;
            const float part = gone / length, now = at + .62f * gone / float(high);
            dot(x, y, radius * (1 - .75f * part), now);
            if (depth < 3 && roll() < .024f)
                grow(x, y, angle + (roll() < .5f ? -1 : 1) * (.45f + .6f * roll()), length * (1 - part) * (.45f + .3f * roll()), radius * (1 - .6f * part) * .7f, now, depth + 1);
        }
    }
};
constexpr const char *paint = R"(#version 120
uniform sampler2D texture0;
uniform float sick, pulse, red, lid;
varying vec2 fragTexCoord;
void over(inout vec4 under, vec3 color, float a) { under = vec4(mix(under.rgb * under.a, color, a), 1.0 - (1.0 - under.a) * (1.0 - a)); under.rgb /= max(under.a, 0.001); }
void main() {
    vec4 t = texture2D(texture0, fragTexCoord);
    vec2 p = (fragTexCoord - 0.5) * 2.0;
    float edge = dot(p * vec2(0.80, 0.86), p * vec2(0.80, 0.86));
    vec4 c = vec4(0.0);
    over(c, vec3(0.26, 0.31, 0.05), 0.30 * smoothstep(0.03, 0.9, sick) * (0.65 + 0.35 * t.b));
    float corner = smoothstep(1.15 - 0.85 * sick, 1.75 - 0.75 * sick, edge + 0.35 * (t.b - 0.5) + 0.10 * pulse);
    over(c, vec3(0.055, 0.035, 0.01), corner * (0.55 + 0.40 * sick) * min(1.0, sick * 12.0));
    // The skin around them, dark: the same picture, blurred.
    float bruise = texture2D(texture0, fragTexCoord, 3.6).r * smoothstep(t.g - 0.25, t.g + 0.25, sick) * (1.0 - smoothstep(0.35, 0.95, t.g) * 0.8);
    bruise = max(bruise, texture2D(texture0, fragTexCoord, 5.0).r * smoothstep(0.1, 0.9, sick));
    over(c, vec3(0.12, 0.05, 0.12), min(0.62, 1.7 * bruise));
    float reached = smoothstep(t.g, t.g + 0.10, sick * 1.05 + 0.02 * pulse);
    over(c, vec3(0.13 + 0.13 * pulse, 0.02, 0.07), 0.62 * smoothstep(0.05, 1.0, t.r) * reached * (1.0 - 0.75 * smoothstep(0.35, 0.95, t.g)));
    over(c, vec3(0.42, 0.0, 0.0), red * smoothstep(0.35, 1.5, edge + 0.4 * (t.b - 0.5)));
    float shut = smoothstep(1.04 - 1.10 * lid, 1.22 - 1.10 * lid, abs(p.y) + 0.12 * p.x * p.x);
    over(c, vec3(0.0), shut * min(1.0, lid * 20.0));
    gl_FragColor = c;
}
)";
} // namespace
void Fever::prepare() {
    Growth g;
    for (int i = 0; i < 46; i++) { // From all around, towards the middle.
        const float around = (float(i) + .8f * g.roll()) / 46 * 2 * (wide + high);
        float x, y;
        if (around < wide)
            x = around, y = 0;
        else if (around < wide + high)
            x = wide, y = around - wide;
        else if (around < 2 * wide + high)
            x = 2 * wide + high - around, y = high;
        else
            x = 0, y = 2 * (wide + high) - around;
        const float in = atan2f(high * .5f - y, wide * .5f - x);
        g.grow(x, y, in + (g.roll() - .5f) * .9f, high * (.20f + .26f * g.roll()), 1.5f + 1.7f * g.roll(), .04f + .30f * g.roll(), 0);
    }
    Image stains = GenImagePerlinNoise(wide, high, 40, 90, 5);
    std::vector<Color> all(wide * high);
    const Color *noise = static_cast<Color *>(stains.data);
    for (int i = 0; i < wide * high; i++)
        all[i] = {(unsigned char)(255 * g.vein[i]), (unsigned char)(255 * std::min(1.f, g.when[i])), noise[i].r, 255};
    UnloadImage(stains);
    veins = LoadTextureFromImage({all.data(), wide, high, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8});
    GenTextureMipmaps(&veins);
    SetTextureFilter(veins, TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(veins, TEXTURE_WRAP_CLAMP);
    shader = LoadShaderFromMemory(nullptr, paint);
    sickLoc = GetShaderLocation(shader, "sick"), pulseLoc = GetShaderLocation(shader, "pulse");
    redLoc = GetShaderLocation(shader, "red"), lidLoc = GetShaderLocation(shader, "lid");
}
void Fever::draw(int width, int height, const Sight &now, float elapsed) {
    clock += elapsed;
    beat = fmodf(beat + elapsed * (1.15f + 1.0f * now.sick), 1);
    const float red = std::min(1.f, .55f * now.teeth + (now.bite < 1.2f ? .95f * (1 - now.bite / 1.2f) : 0));
    if (now.sick <= 0 && red < .01f && now.dead < 0)
        return;
    if (!shader.id)
        prepare();
    // Two knocks, like a heart. The eyes close for a moment now and then, and for good at the end.
    const float knock = expf(-9 * beat) + .6f * expf(-9 * fabsf(beat - .28f)), late = std::clamp((now.sick - .78f) / .22f, 0.f, 1.f);
    float lid = late * powf(std::max(0.f, sinf(1.05f * clock) * sinf(.37f * clock + 1)), 3) * 1.1f;
    if (now.dead >= 0)
        lid = std::max(lid * std::max(0.f, 1 - now.dead), .55f * std::clamp((now.dead - .8f) / 1.6f, 0.f, 1.f));
    const float pulse = knock * std::min(1.f, 3 * now.sick);
    lid = std::min(lid, 1.f);
    BeginShaderMode(shader);
    SetShaderValue(shader, sickLoc, &now.sick, SHADER_UNIFORM_FLOAT);
    SetShaderValue(shader, pulseLoc, &pulse, SHADER_UNIFORM_FLOAT);
    SetShaderValue(shader, redLoc, &red, SHADER_UNIFORM_FLOAT);
    SetShaderValue(shader, lidLoc, &lid, SHADER_UNIFORM_FLOAT);
    DrawTexturePro(veins, {0, 0, wide, high}, {0, 0, float(width), float(height)}, {}, 0, WHITE);
    EndShaderMode();
}
void Fever::close() {
    if (veins.id)
        UnloadTexture(veins);
    if (shader.id)
        UnloadShader(shader);
    veins = {}, shader = {};
}
