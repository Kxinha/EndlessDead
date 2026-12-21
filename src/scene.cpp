#include "scene.h"
#include "carrier.h"
#include <sstream>

std::string readScene(const std::string &text, World &world, Start &start, Items *items) {
    Items unused;
    Items &things = items ? *items : unused;
    Place holder; // Where "dentro" puts things.
    constexpr int step = grid::tileCm;
    std::istringstream lines(text);
    std::string line;
    bool room = false, entry = false, basement = false;
    int x0 = 0, z0 = 0, x1 = 0, z1 = 0;
    for (int number = 1; std::getline(lines, line); number++) {
        auto fail = [&](const std::string &why) { return "cena, linha " + std::to_string(number) + ": " + why; };
        std::istringstream in(line.substr(0, line.find('#')));
        std::string word, name;
        if (!(in >> word))
            continue;
        if (!room && word != "sala")
            return fail("a primeira linha deve ser sala X Z X Z");
        if (word == "sala" || word == "porao") {
            if (basement || (word == "sala" && room))
                return fail("sala repetida");
            if (!(in >> x0 >> z0 >> x1 >> z1))
                return fail("use sala X Z X Z");
            if (x0 % step || z0 % step || x1 % step || z1 % step)
                return fail("os limites da sala devem ser múltiplos de 50");
            // The view mask covers the whole room in one texture.
            if (x1 - x0 < 200 || z1 - z0 < 200 || x1 - x0 > 10000 || z1 - z0 > 10000)
                return fail("cada lado da sala deve ter de 2 a 100 m");
            basement = word == "porao";
            if (basement && (!entry || !world.stairs[0] || x0 * .01f < world.limits.right + 2))
                return fail("o porão precisa de início e escada no térreo e 2 m de separação à direita");
            holder = {};
            world.limits = world.levels[basement] = {x0 * .01f, z0 * .01f, x1 * .01f, z1 * .01f};
            for (int j = 0; j < (z1 - z0) / step; j++)
                for (int i = 0; i < (x1 - x0) / step; i++)
                    world.setTile(x0 / step + i, z0 / step + j,
                                  84 + (i / 2 * 13 + j / 2 * 57 + i / 2 * j / 2 * 7) % 8);
            room = true;
        } else if (word == "inicio") {
            if (basement)
                return fail("inicio deve ficar no térreo");
            float x, z, aim;
            if (!(in >> x >> z >> aim))
                return fail("use inicio X Z OLHAR");
            if (x < x0 + 32 || x > x1 - 32 || z < z0 + 32 || z > z1 - 32)
                return fail("inicio fora da sala");
            start = {x * .01f, z * .01f, aim};
            entry = true;
        } else if (word == "piso") {
            int x, z, w, d, tone;
            if (!(in >> x >> z >> w >> d >> name))
                return fail("use piso X Z LARGURA PROFUNDIDADE TOM");
            const char *materials[] = {"grama", "madeira", "azulejo", "ardosia", "passadeira",
                                       "tapete", "pedra", "cimento", "capacho"};
            tone = -1;
            for (int i = Lawn; i <= Mat; ++i)
                if (name == materials[i - Lawn])
                    tone = i, world.house = true;
            if (tone < 0) {
                std::istringstream number(name);
                if (!(number >> tone) || !number.eof() || tone < 0 || tone > 240)
                    return fail("piso desconhecido");
            }
            if (x % step || z % step || w % step || d % step || w <= 0 || d <= 0)
                return fail("piso usa múltiplos de 50 e tom de 0 a 240");
            if (x < x0 || z < z0 || x + w > x1 || z + d > z1)
                return fail("piso fora da sala");
            for (int j = 0; j < d / step; j++)
                for (int i = 0; i < w / step; i++)
                    world.setTile(x / step + i, z / step + j, tone);
        } else if (word == "parede" || word == "fachada") {
            int a, b, c, d, thick = 0;
            if (!(in >> a >> b >> c >> d))
                return fail("use " + word + " X Z X Z [ESPESSURA]");
            if (!(in >> thick))
                in.clear(), thick = 0;
            if (!grid::on(a) || !grid::on(b) || !grid::on(c) || !grid::on(d))
                return fail("paredes ficam na grade de 10 cm");
            if (thick && (thick < 5 || thick > 40 || thick % 5))
                return fail("espessura de 5 a 40 cm, de 5 em 5");
            Kind kind = word == "parede" ? Wall : Facade;
            float t = (thick ? thick : catalog[kind].depth) * .005f + .001f;
            const Box &r = world.limits;
            if (std::min(a, c) * .01f < r.x - t || std::max(a, c) * .01f > r.right + t ||
                std::min(b, d) * .01f < r.z - t || std::max(b, d) * .01f > r.front + t)
                return fail("parede fora da sala");
            if (!addWall(world, kind, a, b, c, d, thick))
                return fail("a parede deve ser reta, na horizontal ou na vertical, e sem móveis no caminho");
        } else if (word == "porta" || word == "janela") {
            int x, z, width = 0;
            if (!(in >> x >> z))
                return fail("use " + word + (word == "porta" ? " X Z" : " X Z [LARGURA]"));
            if (word == "janela" && !(in >> width))
                in.clear(), width = 0;
            if (!grid::on(x) || !grid::on(z) || !grid::on(width) || width < 0 || width > 400)
                return fail("portas e janelas ficam na grade de 10 cm");
            auto id = word == "porta" ? addDoor(world, x, z) : addWindow(world, x, z, width);
            if (!id)
                return fail("o centro do vão deve ficar sobre uma parede que cubra todo o vão");
            holder = {};
        } else if (word == "movel" || word == "girado") {
            int x, z, width = 0, depth = 0;
            float turn = 0;
            if (!(in >> name >> x >> z))
                return fail("use " + word + " NOME X Z [GIRO [LARGURA PROFUNDIDADE]]");
            if (in >> turn)
                if (in >> width && !(in >> depth))
                    return fail("falta a profundidade");
            if (width < 0 || depth < 0 || width > 10000 || depth > 10000)
                return fail("medida inválida");
            if (!grid::on(x) || !grid::on(z) || !grid::on(width) || !grid::on(depth))
                return fail("posições e medidas ficam na grade de 10 cm");
            int kind = 0;
            while (kind < KindCount && name != catalog[kind].name)
                kind++;
            if (kind == KindCount)
                return fail("móvel desconhecido '" + name + "'");
            if (kind == Wall || kind == Facade || kind == Door || kind == Pane || kind == Jamb)
                return fail("use parede X Z X Z, porta X Z ou janela X Z");
            bool angled = word == "girado";
            if (!angled && (turn != int(turn) || turn < 0 || turn > 3))
                return fail("movel usa giro de 0 a 3 quartos de volta. Use girado para outros ângulos");
            auto id = angled ? placeAngled(world, Kind(kind), x, z, turn, width, depth)
                             : place(world, Kind(kind), x, z, int(turn), width, depth);
            if (!id)
                return fail("o lugar está ocupado ou este móvel não aceita o ângulo");
            if (kind == Stairs || kind == Steps) {
                if (world.stairs[basement] || (kind == Steps) != basement)
                    return fail("use uma escada de descer no térreo e uma de subir no porão");
                world.stairs[basement] = id;
            }
            auto b = world.get(id).box;
            constexpr float slack = .001f;
            if (b.x < world.limits.x - slack || b.z < world.limits.z - slack ||
                b.right > world.limits.right + slack || b.front > world.limits.front + slack)
                return fail("móvel fora da sala");
            holder = Place::furniture(id);
        } else if (word == "item" || word == "veste" || word == "dentro") {
            int count = 1;
            float x = 0, z = 0;
            if (!(in >> name) || (word == "item" && !(in >> x >> z)))
                return fail(word == "item" ? "use item NOME X Z [QUANTIDADE]" : "use " + word + " NOME [QUANTIDADE]");
            int type = findItemType(name);
            if (type < 0)
                return fail("item desconhecido '" + name + "'");
            if (!(in >> count))
                in.clear(), count = 1;
            const ItemType &t = itemTypes[type];
            if (count < 1 || count > (t.stacks() ? Items::maxCount : 1))
                return fail("quantidade inválida");
            if (word == "item" && (x < x0 || x > x1 || z < z0 || z > z1))
                return fail("item fora da sala");
            if (word == "dentro" && !holder.kind)
                return fail("dentro vem depois de um móvel ou recipiente");
            // It starts on the floor and then follows the same rules as in the game.
            ItemId id = things.add(type, count, Place::floor(x * .01f, z * .01f));
            if (word != "item") {
                Place to = word == "veste" ? Place::worn(t.wear == NoSlot ? MainHand : things.spot(type)) : holder;
                if (const char *why = things.refuse(id, 0, to, Carrier::storage(world, to)))
                    return fail(name + ": " + why);
                things.put(id, 0, to);
            }
            if (t.capacity)
                holder = Place::inside(id);
        } else
            return fail("palavra desconhecida '" + word + "'");
        in.clear();
        if (in >> word)
            return fail("sobrou '" + word + "'");
    }
    if (!room)
        return "cena sem sala";
    if (!entry)
        return "cena sem inicio";
    if (world.stairs[0] && !world.stairs[1])
        return "faltou a escada do porão";
    world.selectLevel(0);
    return {};
}
