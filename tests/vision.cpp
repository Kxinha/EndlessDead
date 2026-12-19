#undef NDEBUG
#include "cutaway.h"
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
            v.draw(1, v.area);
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
    // Cutaway: at the side, the upper left covers visible floor and the lower right does not.
    Vision col;
    col.init({-10, -8, 10, 8});
    auto look = [&](float x, float z, float heading) {
        BeginDrawing();
        ClearBackground(WHITE);
        col.update(world, x, z, heading);
        BeginMode2D({{320, 256}, {}, 0, 128});
        col.drawObject(1, world.get(id), true);
        EndMode2D();
        Image im = LoadImageFromScreen();
        EndDrawing();
        return im;
    };
    Image side = look(-1, 0, PI / 2);
    assert(GetImageColor(side, 275, 135).r > 220);
    assert(GetImageColor(side, 366, 174).r < 180);
    assert(GetImageColor(side, 320, 256).r < 180);
    UnloadImage(side);
    Image front = look(0, 2, PI);
    assert(GetImageColor(front, 275, 135).r < 180);
    // The collision boundary at z = -0.5 must not draw a seam on solid pixels.
    for (int y = 189; y <= 195; ++y)
        assert(GetImageColor(front, 320, y).r == GetImageColor(front, 320, 200).r);
    UnloadImage(front);
    Image angled = look(1.3f, 2.9f, -2.65f);
    for (int y = 189; y <= 195; ++y)
        assert(GetImageColor(angled, 320, y).r == GetImageColor(angled, 320, 200).r);
    UnloadImage(angled);
    Image rear = look(0, -3, 0);
    assert(GetImageColor(rear, 275, 135).r > 220);
    assert(GetImageColor(rear, 320, 256).r < 180);
    UnloadImage(rear);
    // Bubble: with the eye in front nothing is cut, so only the bubble may clear the object.
    col.update(world, 0, 2, PI);
    auto sample = [&](ObjectId item, float open, float x, float z) {
        BeginDrawing();
        ClearBackground(WHITE);
        world.setOpen(item, open);
        col.setBubble(1, {x, z, 1});
        BeginMode2D({{320, 256}, {}, 0, 128});
        col.drawObject(1, world.get(item), true);
        EndMode2D();
        Image im = LoadImageFromScreen();
        EndDrawing();
        return im;
    };
    auto red = [](const Image &im, int x, int y) { return int(GetImageColor(im, x, y).r); };
    Image whole = sample(id, 0, 0, -.8f), cut = sample(id, 1, 0, -.8f), far = sample(id, 1, 3, -.8f);
    for (int y = 0; y < 320; y++)
        for (int x = 250; x < 390; x++)
            assert(red(whole, x, y) == red(far, x, y));
    for (int y = 185; y <= 195; ++y) // No seam at the collision boundary.
        assert(red(whole, 320, y) == red(whole, 320, 200));
    assert(red(whole, 320, 120) < 180 && red(cut, 320, 120) > 220); // Upper part opens.
    Image low = sample(id, 1, 0, -.3f); // The base keeps its colour inside the bubble.
    for (int y = 196; y < 320; y++)
        assert(red(low, 320, y) == red(whole, 320, y));
    UnloadImage(low);
    assert(red(cut, 320, 315) == red(whole, 320, 315));             // Beyond the bubble.
    assert(red(cut, 320, 188) < red(cut, 320, 160) - 20); // The bubble closes gradually.
    for (int y = 161; y <= 190; y++)
        assert(abs(red(cut, 320, y) - red(cut, 320, y - 1)) < 12);
    // Seen from behind, the cutaway works alone and the bubble only adds to it.
    col.update(world, 0, -3, 0);
    Image alone = sample(id, 0, 0, -.8f), apart = sample(id, 1, 5, -.8f), both = sample(id, 1, 0, .6f);
    assert(red(alone, 320, 120) > 220 && red(alone, 320, 200) < 180);
    assert(red(apart, 320, 120) == red(alone, 320, 120));
    assert(red(both, 320, 70) > 220);
    // Walking up to the object never makes a clear part solid again.
    for (float z = 3; z > -1; z -= .25f) {
        Image step = sample(id, 1, 0, z);
        for (int y = 20; y < 190; y += 2) // Above the solid base.
            if (red(alone, 320, y) > 220)
                assert(red(step, 320, y) >= red(alone, 320, y) - 2);
        UnloadImage(step);
    }
    UnloadImage(alone);
    UnloadImage(apart);
    UnloadImage(both);
    UnloadImage(whole);
    UnloadImage(cut);
    UnloadImage(far);
    // Only objects between the body and the camera open.
    const auto &box = world.get(id);
    constexpr float tilt = .59f;
    assert(Bubble(0, -.8f, tilt).covers(box));
    assert(Bubble(.7f, -.8f, tilt).covers(box));
    assert(!Bubble(0, .8f, tilt).covers(box));  // Object behind.
    assert(!Bubble(.8f, 0, tilt).covers(box));  // Beside.
    assert(!Bubble(0, -2.4f, tilt).covers(box)); // Too far to hide the feet.
    assert(!Bubble(2, -.8f, tilt).covers(box));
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
        col.draw(1, col.area);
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
    soft.draw(1, soft.area);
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
    // A 45 degree box: solid base, see-through upper part, empty bounding corners.
    auto diagonal = world.add(turnedBox(0, 0, 1.4f, 1.4f, 45, 1, Opaque | Cutaway));
    Vision turnedView;
    turnedView.init({-10, -8, 10, 8});
    BeginDrawing();
    ClearBackground(WHITE);
    turnedView.update(world, 0, -3, 0);
    BeginMode2D({{320, 256}, {}, 0, 128});
    turnedView.draw(1, turnedView.area);
    world.setOpen(diagonal, 1);
    turnedView.setBubble(1, {0, -.8f, 1});
    turnedView.drawObject(1, world.get(diagonal), true);
    EndMode2D();
    Image shape = LoadImageFromScreen();
    EndDrawing();
    assert(GetImageColor(shape, 320, 256).r < 180);       // Base.
    assert(GetImageColor(shape, 320, 60).r > 200);        // Opened over visible floor.
    assert(GetImageColor(shape, 200, 12).r > 250);        // Outside the silhouette.
    assert(GetImageColor(shape, 320, 256 + 220).r == 0);  // Its shadow.
    UnloadImage(shape);
    turnedView.close();
    world.remove(diagonal);
    // Reloading: the project files work, and a broken or missing one keeps the previous shaders.
    const std::string files = std::string(SOURCE_DIR) + "/src/shaders", copy = "shaders-teste";
    assert(col.loadShaders(files));
    unsigned int kept = col.shader.id, keptObstacle = col.obstacle.id;
    MakeDirectory(copy.c_str());
    for (std::string name : {"common", "floor", "object"}) {
        std::string text;
        assert(readText(files + "/" + name + ".glsl", text));
        if (name == "floor")
            text.insert(text.find("void main"), "void broken(\n");
        assert(writeText(copy + "/" + name + ".glsl", text));
    }
    assert(!col.loadShaders(copy) && !col.loadShaders("nada"));
    assert(col.shader.id == kept && col.obstacle.id == keptObstacle);
    BeginDrawing();
    col.update(world, 0, 0, 1);
    EndDrawing();
    col.close();
    CloseWindow();
}
