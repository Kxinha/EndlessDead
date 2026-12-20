#include "healthpage.h"

float healthPulse(const Simulation &game) { return .5f + .5f * sinf(game.player.time * 5); }
void lifeBar(Rectangle r, float life, float line, float alpha) {
    const float part = life * .01f;
    Rectangle full = r;
    if (r.width > r.height)
        full.width *= part;
    else
        full.y += r.height * (1 - part), full.height *= part;
    DrawRectangleRec(r, Fade({10, 10, 10, 200}, alpha));
    DrawRectangleRec(full, Fade(part > .5f ? ColorLerp(Color{222, 160, 60, 255}, Color{112, 176, 96, 255}, part * 2 - 1)
                                      : ColorLerp(warning, Color{222, 160, 60, 255}, part * 2), alpha));
    DrawRectangleLinesEx(r, line, Fade(faint, alpha));
}
void HealthPage::drawBody(Simulation &game, const Canvas &c, const Anatomy &anatomy, const Pointer &mouse, Rectangle a) {
    const Health &health = game.health;
    constexpr float lifeH = 42, headH = 56;
    const int tab = drawViews(c, a);

    // The life.
    const float x = a.x + 10, w = a.width - 20, y = a.y + a.height - lifeH;
    c.label("VIDA", x, y + 2, 16, c.accent);
    rightLabel(c, TextFormat("%.0f%%", ceilf(health.life)), x + w, y + 2, 16, health.life < 35 ? warning : paper);
    lifeBar({x, y + 23, w, 13}, health.life, c.line);

    const Rectangle model{a.x + 6, a.y + headH, a.width - 12, a.height - lifeH - headH - 4};
    const Figure f = Figure::inside(model);
    if (view == Anatomical)
        drawInsides(game, c, anatomy, mouse, f, model);
    else {
        pointedLayer = -1;
        drawMap(game, c, anatomy, mouse, f, model);
    }
    if (tab >= 0)
        drawViewName(c, a, tab);
}
// Skeleton, organs and wounds.
void HealthPage::drawInsides(Simulation &game, const Canvas &c, const Anatomy &anatomy, const Pointer &mouse, const Figure &f, Rectangle a) {
    const Health &health = game.health;
    const float pulse = healthPulse(game), line = std::max(1.4f * c.line, f.size * 1.5f);

    anatomy.silhouette(f, Fade(WHITE, .6f));
    for (const Wound &w : health.wounds)
        if (w.layer == SkinLayer)
            markPlace(f, SkinLayer, w.place, Fade(severityColor(w.severity), .3f + .25f * pulse), BLANK, 0);
    if (pointedLayer == SkinLayer)
        markPlace(f, SkinLayer, pointedPlace, Fade(WHITE, .16f), BLANK, 0);
    anatomy.insides(f, .95f);
    // Broken bones and damaged organs blink with a red outline.
    for (const Wound &w : health.wounds)
        if (w.layer != SkinLayer)
            markPlace(f, w.layer, w.place, BLANK, Fade({255, 36, 36, 255}, .15f + .85f * pulse), line);
    if (pointedLayer > SkinLayer)
        markPlace(f, Layer(pointedLayer), pointedPlace, BLANK, c.accent, line * .7f);
    pointedLayer = -1;
    if (!c.hover(a.x, a.y, a.width, a.height))
        return;
    int under[Layers];
    for (int l = 0; l < Layers; l++)
        under[l] = placeUnder(f, Layer(l), c.mouse);
    pointedLayer = layerUnder(f, c.mouse);
    if (pointedLayer < 0)
        return;
    pointedPlace = under[pointedLayer];
    const char *name = placeName(Layer(pointedLayer), pointedPlace);
    const float tw = c.width(name, 16) + 14;
    const float tx = std::clamp(c.mouse.x + 14, a.x, a.x + a.width - tw), ty = std::max(a.y, c.mouse.y - 26);
    DrawRectangleRec({tx, ty, tw, 22}, {10, 10, 10, 240});
    DrawRectangleLinesEx({tx, ty, tw, 22}, c.line, edge);
    c.label(name, tx + 7, ty + 3, 16, paper);
    if (mouse.menu) {
        std::copy(under, under + Layers, choices);
        corner = c.mouse;
        menu = true;
    }
}
void HealthPage::drawWounds(Simulation &game, const Canvas &c, const Pointer &mouse, Rectangle a, float scale) {
    Health &health = game.health;
    constexpr float rowH = 38;
    c.label(TextFormat("FERIMENTOS (%d)", int(health.wounds.size())), a.x + 8, a.y + 3, 16, c.accent);
    constexpr const char *names[] = {"Graves", "Leves", "Recentes"};
    float x = a.x + 8;
    for (int i = 0; i < 3; i++) {
        const float w = c.width(names[i], 15) + 14;
        const Rectangle r{x, a.y + 24, w, 22};
        const bool over = c.hover(r.x, r.y, r.width, r.height), on = sort == i;
        DrawRectangleRec(r, on ? Fade(c.accent, .22f) : Fade(WHITE, over ? .1f : .04f));
        DrawRectangleLinesEx(r, c.line, on || over ? c.accent : edge);
        c.label(names[i], r.x + 7, r.y + 3, 15, on || over ? paper : muted);
        if (over && c.click)
            sort = Sort(i);
        x += w + 5;
    }
    order.clear();
    for (size_t i = health.wounds.size(); i-- > 0;)
        order.push_back(i);
    if (sort != Newest)
        std::sort(order.begin(), order.end(), [&](size_t p, size_t q) {
            float s = health.wounds[p].severity, r = health.wounds[q].severity;
            return s != r ? (s > r) == (sort == Worst) : p > q;
        });
    const Rectangle list{a.x, a.y + 52, a.width, a.height - 52};
    if (order.empty())
        fitted(c, "Nenhum ferimento", list.x + 10, list.y + 6, 17, list.width - 20, muted);
    const float total = rowH * float(order.size());
    const bool overList = c.hover(list.x, list.y, list.width, list.height);
    if (overList)
        scroll -= mouse.wheel * rowH;
    scroll = std::clamp(scroll, 0.f, std::max(0.f, total - list.height));
    size_t gone = order.size();
    clip(list, scale);
    for (size_t i = 0; i < order.size(); i++) {
        const Wound &w = health.wounds[order[i]];
        const Rectangle r{list.x + 2, list.y + float(i) * rowH - scroll, list.width - 10, rowH - 3};
        if (r.y + rowH < list.y || r.y > list.y + list.height)
            continue;
        const bool over = overList && CheckCollisionPointRec(c.mouse, r);
        const bool same = pointedLayer == w.layer && pointedPlace == w.place;
        const Color tone = severityColor(w.severity);
        DrawRectangleRec(r, Fade(WHITE, over || same ? .12f : .05f));
        DrawRectangleRec({r.x, r.y, 4, r.height}, tone);
        const char *level = severityName(w.severity);
        fitted(c, placeName(w.layer, w.place), r.x + 12, r.y + 2, 17, r.width - 30 - c.width(level, 15), paper);
        rightLabel(c, level, r.x + r.width - 8, r.y + 3, 15, tone);
        c.label(woundName(w.layer), r.x + 12, r.y + 19, 14, muted);
        bar(r.x + r.width - 68, r.y + 25, 60, 0);
        DrawRectangleRec({r.x + r.width - 68, r.y + 25, 60 * w.severity, 4}, tone);
        if (over) { // Shown in the body too.
            pointedLayer = w.layer, pointedPlace = w.place;
            if (mouse.menu)
                gone = order[i];
        }
    }
    EndScissorMode();
    if (total > list.height)
        DrawRectangleRec({list.x + list.width - 4, list.y + scroll / total * list.height, 3, list.height * list.height / total}, faint);
    if (gone < order.size()) // Only for tests, until there is treatment.
        health.heal(gone);
}
void HealthPage::draw(Simulation &game, const Canvas &c, const Anatomy &anatomy, const Pointer &mouse, Rectangle a, float scale,
                      Options &o, bool &changed) {
    const float status = std::clamp(a.width * .34f, 244.f, 400.f), body = std::clamp(a.width * .32f, 232.f, 360.f), left = status + body + 8;
    drawCondition(game, c, mouse, {a.x, a.y, status, a.height}, scale, o, changed);
    DrawRectangleRec({a.x + status + 2, a.y, c.line, a.height}, edge);
    drawBody(game, c, anatomy, mouse, {a.x + status + 8, a.y, body, a.height});
    DrawRectangleRec({a.x + left + 2, a.y, c.line, a.height}, edge);
    drawWounds(game, c, mouse, {a.x + left + 8, a.y, a.width - left - 8, a.height}, scale);
}
// Until something in the game hurts, this is how the screens are tried.
void HealthPage::drawMenu(Health &health, const Canvas &c, const Pointer &mouse, float scale) {
    if (!menu)
        return;
    constexpr const char *verbs[Layers] = {"Ferir: ", "Quebrar: ", "Danificar: "}, *title = "TESTE: CRIAR FERIMENTO";
    constexpr float row = 28;
    float w = c.width(title, 14) + 24;
    int count = 1;
    for (int l = 0; l < Layers; l++)
        if (choices[l] >= 0)
            w = std::max(w, c.width(verbs[l], 17) + c.width(placeName(Layer(l), choices[l]), 17) + 26), count++;
    const float x = std::min(corner.x, GetScreenWidth() / scale - w - 4), y = std::min(corner.y, GetScreenHeight() / scale - count * row - 4);
    DrawRectangleRec({x, y, w, count * row}, {8, 8, 8, 250});
    c.label(title, x + 12, y + 7, 14, c.accent);
    float top = y + row;
    for (int l = 0; l < Layers; l++) {
        if (choices[l] < 0)
            continue;
        const Rectangle r{x, top, w, row};
        const bool over = CheckCollisionPointRec(mouse.at, r);
        if (over)
            DrawRectangleRec(r, c.accent);
        c.label(verbs[l], r.x + 12, r.y + 5, 17, over ? c.onAccent() : muted);
        c.label(placeName(Layer(l), choices[l]), r.x + 12 + c.width(verbs[l], 17), r.y + 5, 17, over ? c.onAccent() : paper);
        if (over && mouse.pressed) {
            constexpr float levels[] = {.45f, .2f, .9f, .65f}; // One of each, to try the order of the list.
            health.hurt(Layer(l), choices[l], levels[health.wounds.size() % 4]);
        }
        top += row;
    }
    DrawRectangleLinesEx({x, y, w, count * row}, c.line, faint);
    if (mouse.pressed)
        menu = false;
}
