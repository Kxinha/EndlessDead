#pragma once
inline constexpr unsigned applianceColors[] = {0x303030, 0x606060, 0x969696, 0xcacaca, 0xfafafa};
inline constexpr unsigned curtainColors[] = {0xf0e5d1, 0xa93239, 0x6586a3, 0x788f72, 0xc99754};
inline constexpr unsigned curtainColor(unsigned style) { return curtainColors[style % 5]; }

// First shade matches the showroom's numeric floor 132.
inline constexpr unsigned carpetColors[] = {
    0x848e90, 0x605f62, 0x494e55, 0xb2aeaa, 0xbba78e,
    0x9c856d, 0x796456, 0x806d62, 0x839580, 0x586f62,
    0x8096a6, 0x546d83, 0x434f65, 0x844f52, 0x876f80
};
inline constexpr unsigned carpetColor(unsigned style) { return carpetColors[(style >> 8) % 15]; }

inline constexpr unsigned sillStones[] = {
    0xe2dccc, 0xd1c3a8, 0xb5aa98, 0xbdbdb8, 0x969795,
    0x858078, 0x71695e, 0x666c70, 0x505253, 0x383938
};
inline constexpr unsigned sillStone(unsigned style) { return sillStones[(style >> 16) % 10]; }

struct Timber {
    unsigned body, trim;
    const char *name;
};
inline constexpr Timber finishes[] = {
    {0xe8cea1, 0x64432c, "Birch"}, {0xc3996a, 0x59402a, "Pine"},
    {0xb88a5c, 0x583923, "Oak"}, {0x976f4b, 0x473122, "Teak"},
    {0xa16b49, 0x503123, "Cherry"}, {0x95613f, 0x492c1c, "Chestnut"},
    {0x805739, 0x40291d, "Walnut"}, {0x503425, 0x301e17, "Dark walnut"}
};
inline constexpr int timberCount = sizeof(finishes) / sizeof(*finishes);
inline Timber houseTimber(unsigned style) { return finishes[style % timberCount]; }

// Grey detail drawn over the colour of a face, from assets/detail_a.png and detail_b.png (one per
// channel, see scripts/texturas.py). The solid shader reads the number from the alpha of the vertex colour.
enum Finish : unsigned char { Plain, Plaster, Brick, Grain, Cloth, Metal, Glaze, Cement, Stone, Wallpaint, Lampshade,
                              Porcelain, Mirror, Enamel, Indicator, Section,
                              Timbered, Upright, Leather, Weave, Brushed, Worn, Iron, Polished, Gloss, Block };
// From Timbered on, the same textures at another scale and strength (solid.glsl): boards with the grain along them or
// standing, leather, coarse cloth, brushed steel, painted metal with rust, cast iron, polished stone, lacquer and concrete
// blocks. Walls of Cement, Stone, Metal and Gloss also get the joints of their panels in the shader.
// Section: top of a wall and the end where the cutaway sliced it. Its light never depends on the view.
// Wallpaint: plaster that takes the paint of the room in front of the face (the paint map of Room::loadDecor).
// Paints of the walls of a room, by name in scene files ("paint X Z WIDTH DEPTH NAME"). A finish other than
// plaster gives tiles, bare concrete or bare brick to a whole room. The first is the plaster of the catalog.
struct Paint {
    const char *name;
    unsigned color;
    Finish material = Plaster;
};
inline constexpr Paint paints[] = {
    {"plaster", 0xd8d2c4}, {"white", 0xeae8e2}, {"cream", 0xe6dcc4}, {"sand", 0xd2c29e},  {"sage", 0xb2bea2},
    {"mint", 0xbcd6c6},    {"sky", 0xb6c8d6},   {"blush", 0xdec2ba}, {"grey", 0xb2b4b2},  {"lilac", 0xc6bad2},
    {"butter", 0xe6da9e},  {"terracotta", 0xc68e78}, {"navy", 0x56647a}, {"olive", 0x98987a},
    {"concrete", 0xa3a49f, Cement}, {"tiles", 0xe8ecea, Glaze}, {"blue_tiles", 0xb4cad4, Glaze},
    {"green_tiles", 0xa8c4b0, Glaze}, {"brick", 0xa86d52, Brick},
};
// Outside of the facades, by name in scene files ("cladding NAME"). Houses are brick.
inline constexpr Paint claddings[] = {
    {"brick", 0xa86d52, Brick}, {"limestone", 0xc8bda4, Stone}, {"concrete", 0xa6a5a0, Cement},
    {"steel", 0x5e6a74, Metal}, {"white_panel", 0xd8dad6, Metal}, {"dark_glass", 0x2a3a48, Gloss},
    {"granite", 0x6a6a6e, Stone}, {"raw_block", 0x9c9990, Block},
};
inline constexpr int claddingCount = sizeof(claddings) / sizeof(claddings[0]);
inline constexpr int paintCount = sizeof(paints) / sizeof(paints[0]);
