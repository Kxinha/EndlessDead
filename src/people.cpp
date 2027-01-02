#include "people.h"
#include "simulation.h"
#include <cstring>

namespace {
constexpr int faceSize = 256, wholeW = 640, wholeH = 1040;
constexpr const char *file = "character.ini";
constexpr float left = 95, wide = 474, top = 154, gap = 12;
constexpr Rectangle stage{690, 60, 440, 560};
constexpr Color wall{58, 56, 54, 255}; // Behind the faces.
} // namespace

void Identity::load() {
    if (FILE *f = fopen(file, "r")) {
        char line[256], value[200];
        while (fgets(line, sizeof line, f)) {
            if (sscanf(line, "look = %199[^\r\n]", value) == 1)
                look = value;
            else if (sscanf(line, "name = %199[^\r\n]", value) == 1)
                name = value;
            else if (sscanf(line, "address = %199[^\r\n]", value) == 1)
                address = value;
        }
        fclose(f);
    }
}
void Identity::save() const {
    if (FILE *f = fopen(file, "w")) {
        fprintf(f, "look = %s\nname = %s\n", look.c_str(), name.c_str());
        if (!address.empty())
            fprintf(f, "address = %s\n", address.c_str());
        fclose(f);
    }
}

void People::open(Cast &from, bool remember) {
    cast = &from;
    if (remember)
        who.load();
    // A file edited by hand may hold anything: letter by letter, up to the limit and only what the font draws.
    field.clear();
    int letters = 0;
    for (const char *at = who.name.c_str(); *at && letters < longest; letters++) {
        int bytes = 0;
        const int code = GetCodepointNext(at, &bytes);
        if (code >= 32 && code < 256 && code != 127 && !(code == '?' && *at != '?'))
            strncat(field.text, at, bytes);
        at += bytes;
    }
    who.name = field.text;
    field.caret = int(strlen(field.text));
    pick = -1;
    choose(who.look);
    for (int i = 0; pick < 0 && i < int(cast->characters.size()); i++)
        if (cast->characters[i].group)
            pick = i, group = cast->characters[i].group;
}
void People::choose(const std::string &look) {
    for (int i = 0; i < int(cast->characters.size()); i++)
        if (cast->characters[i].group && cast->characters[i].name == look)
            pick = i, group = cast->characters[i].group;
}
const char *People::name() const {
    return !who.name.empty() ? who.name.c_str() : chosen() ? chosen()->title.c_str() : "";
}
std::vector<int> People::listed() const {
    std::vector<int> list;
    for (int i = 0; i < int(cast->characters.size()); i++)
        if (cast->characters[i].group == group)
            list.push_back(i);
    return list;
}
bool People::dress(int i) {
    if (worn == i && body.body)
        return true;
    const std::string wrong = cast->dress(body, cast->characters[i]);
    if (!wrong.empty())
        error = wrong;
    worn = wrong.empty() ? i : -1;
    return wrong.empty();
}
void People::shoot(RenderTexture2D &photo, int w, int h, float turn, bool face) {
    if (!photo.id) {
        photo = LoadRenderTexture(w, h);
        SetTextureFilter(photo.texture, TEXTURE_FILTER_BILINEAR);
    }
    const float height = cast->characters[worn].stats.height;
    const Player still = standing(cast->characters[worn].stats, 0, 0, turn * RAD2DEG);
    const Vector3 eyes = body.update(still);
    const Vector3 at = face ? Vector3{eyes.x * .4f, eyes.y - .005f, 0} : Vector3{0, height * .5f, 0};
    BeginTextureMode(photo);
    ClearBackground(BLANK);
    BeginMode3D({at + Vector3{0, face ? .6f : 1.f, 10}, at, {0, 1, 0}, face ? .36f : height * 1.1f, CAMERA_ORTHOGRAPHIC});
    body.draw(still);
    EndMode3D();
    EndTextureMode();
}
void People::prepare() {
    if (pick < 0)
        return;
    faces.resize(cast->characters.size());
    // One new face per frame, so opening the page never stops the window.
    for (int i : listed())
        if (!faces[i].id && dress(i)) {
            shoot(faces[i], faceSize, faceSize, .35f, true);
            break;
        }
    if (dress(pick))
        shoot(whole, wholeW, wholeH, yaw, false);
}
People::Answer People::draw(const Canvas &c, bool esc) {
    if (pick < 0) { // characters.txt has nobody to choose: straight to the maps.
        return esc ? Back : Next;
    }
    c.label("CHOOSE YOUR CHARACTER", left, 62, 19, c.accent);

    const char *groups[] = {"Male", "Female"};
    int side = group;
    for (int i : {Character::Man, Character::Woman})
        if (c.button(groups[i - 1], left + (i - 1) * 164.f, 100, 152, true, group == i))
            side = i;
    if (!c.blocked && IsKeyPressed(KEY_TAB))
        side = group == Character::Man ? Character::Woman : Character::Man;
    if (side != group) {
        const int before = group;
        group = side;
        const auto others = listed();
        others.empty() ? void(group = before) : void(pick = others[0]);
    }

    const std::vector<int> list = listed();
    const int count = int(list.size()), columns = std::max(3, (count + 1) / 2);
    const float card = (wide - gap * (columns - 1)) / columns;
    int at = int(std::find(list.begin(), list.end(), pick) - list.begin());
    if (!c.blocked)
        at = (at + IsKeyPressed(KEY_DOWN) - IsKeyPressed(KEY_UP) + count) % count;
    for (int i = 0; i < count; i++) {
        const Rectangle r{left + i % columns * (card + gap), top + i / columns * (card + 28 + gap), card, card + 28};
        const bool over = c.hover(r.x, r.y, r.width, r.height);
        if (over && c.click)
            at = i;
        DrawRectangleRec(r, fill);
        DrawRectangleRec({r.x, r.y, card, card}, wall); // Dark hair and skin must stand out.
        const RenderTexture2D &photo = faces.empty() ? whole : faces[list[i]];
        if (!faces.empty() && photo.id)
            DrawTexturePro(photo.texture, {0, 0, faceSize, -faceSize}, {r.x, r.y, card, card}, {0, 0}, 0, WHITE);
        DrawRectangleLinesEx(r, i == at ? 2 : c.line, i == at ? c.accent : over ? muted : edge);
        c.centered(cast->characters[list[i]].title.c_str(), r.x + card / 2, r.y + card + 3, 19, i == at || over ? paper : muted);
    }
    pick = list[at];

    // The whole body. Dragging turns it.
    const bool over = c.hover(stage.x, stage.y, stage.width, stage.height);
    if (over && c.click)
        turning = true, grabbed = c.mouse.x;
    turning = turning && IsMouseButtonDown(0);
    if (turning)
        yaw += (c.mouse.x - grabbed) * .013f, grabbed = c.mouse.x;
    if (over && !turning)
        yaw += GetMouseWheelMove() * .3f;
    yaw = wrap(yaw);
    DrawEllipse(int(stage.x + stage.width / 2), int(stage.y + stage.height - 24), 110, 17, Color{26, 26, 26, 255});
    if (whole.id) {
        const float w = stage.height * wholeW / wholeH;
        DrawTexturePro(whole.texture, {0, 0, wholeW, -wholeH}, {stage.x + (stage.width - w) / 2, stage.y, w, stage.height}, {0, 0}, 0, WHITE);
    }
    c.centered("Drag to turn", stage.x + stage.width / 2, stage.y + stage.height + 14, 16, faint);

    c.label("Name", left, 552, 19, muted);
    const Rectangle box{left + 64, 544, wide - 64, 34};
    if (!c.blocked)
        field.type(longest);
    DrawRectangleRec(box, fill);
    DrawRectangleLinesEx(box, c.line, c.accent);
    field.draw(c, box, 20, true, cast->characters[pick].title.c_str(), paper, faint);

    Answer answer = esc ? Back : Stay;
    if (c.button("Back", left, 612, 152))
        answer = Back;
    if (c.button(next, left + wide - 190, 612, 190, true, true) || (!c.blocked && IsKeyPressed(KEY_ENTER)))
        answer = Next;
    if (!error.empty())
        c.label(error.c_str(), left, 662, 16, c.accent);
    if (answer != Stay) {
        // Spaces around a name would only push it out of the middle.
        std::string typed = field.text;
        typed.erase(0, std::min(typed.find_first_not_of(' '), typed.size()));
        typed.erase(typed.find_last_not_of(' ') + 1);
        who.look = cast->characters[pick].name, who.name = typed;
    }
    return answer;
}
void People::close() {
    for (RenderTexture2D &photo : faces)
        if (photo.id)
            UnloadRenderTexture(photo);
    faces.clear();
    if (whole.id)
        UnloadRenderTexture(whole);
    whole = {};
    body.close();
    worn = -1;
}
