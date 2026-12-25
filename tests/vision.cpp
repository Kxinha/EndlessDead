#undef NDEBUG
#include "cutaway.h"
#include "bubble.h"
#include "route.h"
#include <cassert>
#include <cmath>
#include <initializer_list>
int main() {
    World world;
    auto id = world.add({{-.5f, -.5f, .5f, .5f}, 1.65f, Solid | Opaque | Cutaway});
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(640, 512, "Probe");
    for (int i = 0; i < 4; i++) {
        Vision v;
        v.init({-10, -8, 10, 8});
        float a = i * PI / 2, x = sinf(a), z = cosf(a);
        bool first = true; // Explored floor keeps some light on later frames.
        auto render = [&](float offset) {
            BeginDrawing();
            ClearBackground(WHITE);
            v.update(world, -3 * x + offset * z, -3 * z - offset * x, a);
            BeginMode2D({{320, 256}, {}, 0, 32});
            v.draw(v.area);
            EndMode2D();
            Image im = LoadImageFromScreen();
            if (i == 0 && first) {
                first = false;
                // Sample both edges just inside and outside 95 degrees, plus the area behind.
                for (int side : {-1, 1}) {
                    assert(GetImageColor(im, 320 + side * 128, 154).r > 250);
                    assert(GetImageColor(im, 320 + side * 128, 147).r == 0);
                }
                int under = GetImageColor(im, 320, 157).r; // Floor below the body.
                assert(under > 120 && under < 170);
                assert(GetImageColor(im, 320, 128).r == 0);
            }
            int r = GetImageColor(im, 320 + int(64 * x), 256 + int(64 * z)).r;
            UnloadImage(im);
            EndDrawing();
            return r;
        };
        assert(render(0) == 0);
        assert(render(3) > 250);
        int memory = render(0);
        assert(memory > 120 && memory < 170);
        v.close();
    }
    // A leaning player cannot cast the view from inside or behind thin walls.
    World corridor;
    auto door = corridor.add({{0, -6, .05f, 6}, 2.1f, Opaque | Solid});
    Ground eyes = sightOrigin(corridor, -.32f, 0, 1, 0, .45f);
    assert(eyes.x < -.06f && eyes.x > -.1f);
    Vision close;
    close.init({-10, -8, 10, 8});
    auto nearWall = [&](bool shut) {
        Ground eye = sightOrigin(corridor, -.32f, 0, 1, 0, .45f);
        BeginDrawing();
        ClearBackground(WHITE);
        close.update(corridor, eye.x, eye.z, PI / 2);
        BeginMode2D({{320, 256}, {}, 0, 32});
        close.draw(close.area);
        EndMode2D();
        Image pixels = LoadImageFromScreen();
        EndDrawing();
        assert(GetImageColor(pixels, 315, 128).r > 180 || !shut);
        assert((GetImageColor(pixels, 390, 256).r == 0) == shut);
        UnloadImage(pixels);
    };
    nearWall(true);
    corridor.remove(door);
    nearWall(false);
    // The basement starts unexplored. A return restores exactly the old memory and refreshes shadows.
    Texture2D upstairs = close.memory.texture;
    close.changeFloor(Cellar, {12, -4, 20, 4});
    assert(close.memory.texture.id != upstairs.id && !close.source);
    Image basement = LoadImageFromTexture(close.memory.texture);
    assert(GetImageColor(basement, 128, 128).r == 0);
    UnloadImage(basement);
    close.changeFloor(Street, {-10, -8, 10, 8});
    assert(close.memory.texture.id == upstairs.id && !close.source);
    Image explored = LoadImageFromTexture(close.memory.texture);
    assert(GetImageColor(explored, 390, 256).r > 250);
    UnloadImage(explored);
    // The optional lighting multiplies visible floor without changing the stored view.
    Image tint = GenImageColor(1, 1, {128, 64, 32, 255});
    close.light = LoadTextureFromImage(tint);
    UnloadImage(tint);
    for (bool on : {true, false}) {
        close.setRich(on);
        BeginDrawing();
        ClearBackground(WHITE);
        close.update(corridor, 0, 0, PI / 2);
        BeginMode2D({{320, 256}, {}, 0, 32});
        close.draw(close.area);
        EndMode2D();
        Image pixels = LoadImageFromScreen();
        EndDrawing();
        Color sample = GetImageColor(pixels, 390, 256);
        assert(abs(sample.r - (on ? 128 : 255)) <= 1 && abs(sample.g - (on ? 64 : 255)) <= 1);
        assert(GetImageColor(pixels, 64, 256).r == 0);
        UnloadImage(pixels);
    }
    UnloadTexture(close.light);
    close.close();
    Vision col;
    col.init({-10, -8, 10, 8});
    // Only objects between the body and the camera open.
    // The camera sits at +X +Z: only tall pieces on that side of the body, within reach, are lowered.
    const auto &box = world.get(id);
    assert(Bubble(-.8f, -.8f).covers(box));
    assert(Bubble(-.8f, 0).covers(box));
    assert(!Bubble(.8f, .8f).covers(box));  // The camera sees the body in front of it.
    assert(!Bubble(.8f, -.8f).covers(box)); // Beside, on the diagonal.
    assert(!Bubble(.8f, -.8f, 1.8f).covers(box)); // A larger radius does not reach sideways.
    assert(!Bubble(-9, -9).covers(box));    // Too far.
    assert(!Bubble(-3, 1).covers(box)); // Closer to the camera but far to the side.
    Fixture low = box;
    low.rise = .8f; // Counters and tables never hide a standing body.
    assert(!Bubble(-.8f, -.8f).covers(low));
    auto wall = world.add({{1.5f, -1, 2.5f, 1}, 1, Opaque | Cutaway});
    GroundView view{-2, 0, 1, 0};
    assert(!view.sees(world, wall));
    world.remove(id);
    assert(view.sees(world, wall));
    // Two independent silhouettes, then remove one without moving the camera.
    auto second = world.add({{-.5f, 1, .5f, 2}, 1, Opaque | Cutaway});
    auto checkMask = [&](bool removed) {
        BeginDrawing();
        ClearBackground(WHITE);
        col.update(world, -3, 0, PI / 2);
        BeginMode2D({{320, 256}, {}, 0, 32});
        col.draw(col.area);
        EndMode2D();
        Image pixels = LoadImageFromScreen();
        EndDrawing();
        assert(GetImageColor(pixels, 448, 256).r < 200);
        assert((GetImageColor(pixels, 416, 352).r > 240) == removed);
        assert(GetImageColor(pixels, 416, 160).r > 240);
        UnloadImage(pixels);
    };
    checkMask(false);
    world.remove(second);
    checkMask(true);
    // Both the cone and shadow borders must fade over several pixels, without a jump.
    Vision soft;
    soft.init({-10, -8, 10, 8});
    auto caster = world.add({{-.5f, -.5f, .5f, .5f}, 1, Opaque});
    BeginDrawing();
    ClearBackground(WHITE);
    soft.update(world, -2, 0, PI / 2);
    BeginMode2D({{320, 256}, {}, 0, 128});
    soft.draw(soft.area);
    EndMode2D();
    Image fade = LoadImageFromScreen();
    EndDrawing();
    auto smooth = [&](int x, int y, int dx, int dy, int count) {
        int low = 255, high = 0, jump = 0;
        for (int i = 0, last = -1; i < count; i++) {
            int r = GetImageColor(fade, x + i * dx, y + i * dy).r;
            if (last >= 0)
                jump = std::max(jump, abs(r - last));
            low = std::min(low, r);
            high = std::max(high, r);
            last = r;
        }
        return low == 0 && high > 250 && jump < 60;
    };
    assert(smooth(600, 256, 0, -1, 250)); // Shadow edge.
    assert(smooth(10, 20, 1, 0, 120));    // Cone edge.
    UnloadImage(fade);
    soft.close();
    world.remove(caster);
    // Reloading: the project files work, and a broken or missing one keeps the previous shaders.
    const std::string files = std::string(SOURCE_DIR) + "/src/shaders", copy = "test-shaders";
    assert(col.loadShaders(files));
    unsigned int kept = col.shader.id, keptSolid = col.solid.id, keptPost = col.post.id;
    assert(keptPost);
    MakeDirectory(copy.c_str());
    for (std::string name : {"common", "floor", "solid", "vertex", "post"}) {
        std::string text;
        assert(readText(files + "/" + name + ".glsl", text));
        if (name == "floor")
            text.insert(text.find("void main"), "void broken(\n");
        assert(writeText(copy + "/" + name + ".glsl", text));
    }
    assert(!col.loadShaders(copy) && !col.loadShaders("missing"));
    assert(col.shader.id == kept && col.solid.id == keptSolid && col.post.id == keptPost);
    BeginDrawing();
    col.update(world, 0, 0, 1);
    EndDrawing();
    col.close();
    CloseWindow();
}
