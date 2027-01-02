#include "room.h"

// How the friends are shown in the world: src/session.h says where each one is, and this dresses, poses and draws them.
// Their names and the list are in src/party.h.
void Room::dressFriends() {
    if (guests.size() != mates.size()) {
        for (Mate &m : mates)
            m.avatar.close();
        mates.clear();
        mates.resize(guests.size());
    }
    for (size_t n = 0; n < mates.size(); n++) {
        Mate &m = mates[n];
        const Guest &g = guests[n];
        if (const bool dead = g.here && g.player.daze.dead >= 0; m.fell != dead) {
            m.fell = dead;
            if (!dead) // It lives again, in a clean body.
                m.avatar.wash(), m.avatar.corpse = {}, m.feet = {};
        }
        if (!g.here || (m.avatar.body && m.look == g.look))
            continue;
        m.look = g.look;
        const Character *who = cast.find(g.look);
        for (const Character &c : cast.characters) // One that is not on file here: anybody.
            who = !who && c.group ? &c : who;
        if (who && cast.dress(m.avatar, *who).empty())
            m.avatar.wash();
    }
}
void Room::poseFriends(const Box &shown, Ground eyes) {
    dressFriends();
    for (size_t n = 0; n < mates.size(); n++) {
        Mate &m = mates[n];
        const Guest &g = guests[n];
        m.near = m.seen = false, m.victim = -1;
        if (!g.here || !m.avatar.body)
            continue;
        m.body = g.player;
        bring(m.body, g.storey, g.flight);
        Player &q = m.body;
        m.near = q.x > shown.x - 1 && q.x < shown.right + 1 && q.z > shown.z - 1 && q.z < shown.front + 1;
        if (!m.near)
            continue;
        // The gaze does not matter: whoever plays together knows who is in the same room.
        m.seen = world.showroom || world.clearSight(eyes.x, eyes.z, q.x, q.z) || world.clearSight(player.x, player.z, q.x, q.z);
        int with = -1;
        float least = 9;
        for (size_t i = 0; i < dummies.size(); i++) {
            const Dummy &d = dummies[i];
            if (!figures[i].body)
                continue;
            if (d.player.grasp.by && d.by == int(n) && d.player.grasp.by == q.action) {
                m.victim = with = int(i);
                break;
            }
            // Of several that hold it, it faces the first one.
            if (d.zombie.holding && d.prey == int(n))
                if (const float off = fabsf(wrap(atan2f(d.player.x - q.x, d.player.z - q.z) - q.angle)); off < least)
                    with = int(i), least = off;
        }
        // Its bones first: the hands of one go to the other, as with the player (Room::frame).
        if (m.victim >= 0)
            figures[with].update(dummies[with].player, &world);
        else if (with >= 0)
            figures[with].arrange(dummies[with].player, &world, nullptr, nullptr);
        with >= 0 ? m.avatar.update(q, nullptr, &dummies[with].player, &figures[with]) : m.avatar.update(q, &world);
    }
}
void Room::drawFriends() const {
    for (const Mate &m : mates) {
        const Player &q = m.body;
        if (!m.near || !m.seen)
            continue;
        // In the stairwell of a building, under the floor: only a tone, as the player there.
        if (const size_t n = size_t(&m - mates.data()); guests[n].well >= 0 && q.lift < -.05f) {
            m.avatar.drawVisible(q, sunken);
            continue;
        }
        m.avatar.draw(q);
        for (int j : {0, 1})
            if (const int type = j ? q.other : q.held; type && q.grip > .1f)
                weapons.drawHeld(type - 1, m.avatar.held[j].offset * q.scale + Vector3{q.x, q.lift, q.z}, m.avatar.held[j].y, m.avatar.held[j].z);
    }
}
bool Room::over(int n, Vector2 &at, bool &seen) const {
    if (n >= int(mates.size()) || !guests[n].here || !view.fovy)
        return false;
    const Mate &m = mates[n];
    const Player &q = m.body;
    const Box &here = world.limits;
    if (q.x < here.x - 1 || q.x > here.right + 1 || q.z < here.z - 1 || q.z > here.front + 1)
        return false;
    const float tall = (q.daze.dead >= 0 ? .55f : 1.98f - .5f * q.posture[Crouching]) * q.scale / bodyScale;
    at = GetWorldToScreen({q.x, q.lift + tall, q.z}, view);
    seen = m.seen;
    return true;
}
