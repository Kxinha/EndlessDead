#pragma once
#include "grid.h"
#include "world.h"

// Universal placement for walls, doors, windows and furniture. Positions and sizes are whole
// centimetres on the 10 cm grid (src/grid.h), so map data stays integer and exact. Heights are real.
enum Kind : uint8_t {
    Column,
    Wall,
    Facade,
    Jamb,
    Door,
    Pane,
    Stairs,
    Steps,
    Table,
    Cabinet,
    Couch,
    Armchair,
    Coffee,
    Television,
    Shelf,
    Fern,
    Bed,
    Single,
    Wardrobe,
    Nightstand,
    Desk,
    Chair,
    Dining,
    Fridge,
    Sink,
    Stove,
    Counter,
    Tub,
    Basin,
    Toilet,
    Washer,
    Bench,
    Rack,
    Crate,
    Boiler,
    Hedge,
    Flowers,
    FloorLamp,
    Console,
    Island,
    Stool,
    SideTable,
    Laundry,
    Dresser,
    Bin,
    ToolChest,
    Wardrobe4,
    Wardrobe6,
    Wardrobe2,
    Shelves,
    Couch2,
    Couch4,
    OvalCoffee,
    SquareSide,
    DoubleFridge,
    Stove6,
    Dishwasher,
    UpperSink,
    UpperCounter,
    UpperBasin,
    DoubleBasin,
    BathCounter,
    Pedestal,
    SquareBin,
    Shower,
    CounterCorner,
    UpperCorner,
    // ---- Buildings (src/props_city.cpp) ----
    Workstation, OfficeChair, MeetingTable, Whiteboard, Copier, FileCabinet, WaterCooler, Vending, Reception,
    Turnstile, Seats, ServerRack, Divider, Lectern, Teller, Detector, Flag, Archive, Dais, StallPanel, Urinal,
    Mailboxes, Treadmill, Weights, PoolTable, BikeRack, Lounger, Grill,
    Car, Motorcycle, Barrier, Cone, Bollard, Shutter, Stripe,
    Transformer, Switchgear, Generator, Pump, Tank, Pipes, Extinguisher, FireHose, AirUnit, Lockers, CleaningCart,
    Scaffold, Bricks, CementBags, Rebar, Mixer, Barrow, SandPile, Plywood, SafetyRail, PortableToilet, Prop, Drum,
    PipeStack, Mast, RebarColumn, Parapet, SolarPanel, Pool, Dish, StoreySign, Helipad,
    // ---- What gives a room its life (src/props_decor.cpp, placed by src/house_decor.cpp) ----
    // Hung on a wall, over the low furniture.
    WallShelf, KitchenShelf, WallClock, Painting, Photos, Poster, WallMirror, MedicineCabinet, TowelRack, CoatRack,
    Noteboard, Calendar, WallPhone, WallLamp, DeerTrophy, Dartboard, Pegboard, Diploma, FirstAidBox, RangeHood,
    NeonSign, MenuBoard,
    // On a counter.
    Microwave, CoffeeMaker, Radio,
    // On the floor.
    GrandfatherClock, Piano, Fireplace, WoodStove, Jukebox, Arcade, PopcornMachine, Dryer, ChestFreezer, Ottoman,
    BarCounter, DisplayCase, ClothesRack, MagazineStand, Dumpster, Vanity, Safe,
    Speaker, Ficus, Gurney, HandTruck,
    // In a yard.
    PicnicTable, DogHouse, BirdBath, Gnome, SwingSet,
    // ---- Not furniture: made with walls, stairs and lifts ----
    Rail,
    Arch,
    Well,
    LiftDoor,
    Cabin,
    KindCount
};
static_assert(KindCount < 255, "Fixture::piece is the kind plus one, in a byte");
constexpr bool applianceFinish(int kind) {
    return kind == Fridge || kind == DoubleFridge || kind == Stove || kind == Stove6 ||
           kind == Dishwasher || kind == Washer || kind == Dryer || kind == Boiler || kind == Bin || kind == SquareBin;
}
struct Piece {
    const char *name;              // Used by scene files.
    uint16_t width, depth, height; // Centimetres before rotation.
    unsigned flags;
    bool anyAngle = false; // Buildings stay on right angles.
    unsigned color = 0x8a8f8c; // Main material, 0xRRGGBB.
    // Furniture that stores items. Empty it before removing it from the world.
    const char *title = "";
    float litres = 0;
    uint16_t opening = 0; // Longest item in centimetres. Poles lie over a shelf and stand in a cart.
    uint16_t above = 0; // Hung or standing on something: it starts at this height, over whatever is lower.
};
// Floor materials, in the order of their names in scene files (surfaceNames) and of their photos
// (src/decor.cpp). Tones below Lawn are plain greys.
enum Surface { Lawn = 241, Oak, Tile, Slate, Runner, Rug, Paving, Concrete, Mat, Parquet, Walnut, Rustic, WhiteTile,
               DarkTile, Carpet, Gravel, FittedCarpet,
               // Buildings and their surroundings.
               Asphalt, Marble, OfficeCarpet, Terrazzo, Epoxy, SteelPlate, Roofing, Dirt, SurfaceEnd };
constexpr const char *surfaceNames[] = {"grass",  "wood",    "tile",   "slate",  "runner",     "rug",
                                        "stone",  "concrete", "mat",   "parquet", "walnut",    "rustic",
                                        "white_tile", "dark_tile", "carpet", "gravel", "fitted_carpet",
                                        "asphalt", "marble", "office_carpet", "terrazzo", "epoxy", "steel_plate", "roofing", "dirt"};
static_assert(sizeof(surfaceNames) / sizeof(*surfaceNames) == SurfaceEnd - Lawn, "one name per surface");
inline bool outdoors(int tone) {
    return tone == Lawn || tone == Paving || tone == Gravel || tone == Asphalt || tone == Roofing || tone == Dirt;
}
constexpr unsigned high = Solid | Opaque | StopsShot | Cutaway, low = Solid;
// Units with a wall cabinet above: the counter is open to the eyes, so they cast no shadow on the walls beside.
constexpr unsigned hung = high & ~Opaque;
constexpr unsigned thin = Solid | Cutaway; // Tall, but the eyes pass around it.
using grid::ceilingCm;
// Real measures, rounded to the 10 cm grid. Add new furniture here, in the order of Kind.
constexpr Piece catalog[KindCount] = {
    {"column", 100, 100, ceilingCm, high, false, 0x6b7577},
    {"wall", 100, grid::innerCm, ceilingCm, high, false, 0xd8d2c4},
    {"facade", 100, grid::outerCm, ceilingCm, high, false, 0xa86d52},
    {"jamb", grid::frameCm, grid::innerCm, ceilingCm, high, false, 0xe8e2d6},
    {"door", grid::leafCm, grid::innerCm, grid::doorCm, high, false, 0x8a5634},
    {"window", 120, grid::outerCm, ceilingCm, Solid | Glass | Cutaway, false, 0xe8e2d6},
    // Stairs are walked on: only their railings (Rail, added with them) are solid. See flight below.
    {"downstairs", 100, 300, 0, 0, false, 0x5a4a3c},
    {"upstairs", 100, 300, grid::storeyCm, Cutaway, false, 0x7a6450},
    {"table", 160, 90, 75, Solid | Cutaway, true, 0x9a6a44},
    {"cabinet", 100, 50, 190, high, true, 0x7c6a58, "Cabinet", 250, 160},
    {"sofa", 200, 90, 85, low, false, 0x5d6f7c},
    {"armchair", 80, 80, 85, low, false, 0x7c5d4e},
    {"coffee_table", 100, 50, 45, low, false, 0x7a5236},
    {"tv", 160, 40, 120, low, false, 0x3a3532, "TV stand", 55, 50},
    {"bookcase", 100, 40, 200, high, false, 0x8a6a4a, "Bookcase", 120, 50},
    {"plant", 50, 50, 110, low, false, 0x4f7a43},
    {"bed", 140, 200, 100, low, false, 0xd9d4c8},
    {"single_bed", 90, 200, 100, low, false, 0xc8d0d8},
    {"wardrobe", 160, 60, 220, high, false, 0xa88a68, "Wardrobe", 320, 160},
    {"nightstand", 50, 40, 55, low, false, 0x9a7656, "Nightstand", 15, 32},
    {"desk", 120, 60, 75, low, false, 0xb08c64, "Desk", 45, 38},
    {"chair", 50, 50, 90, low, true, 0x8a6446},
    {"dining_table", 160, 90, 75, low, false, 0x8a5c3a},
    {"fridge", 70, 70, 180, high, false, 0xe4e6e4, "Refrigerator", 280, 60},
    {"sink", 120, 60, 90, low, false, 0xd8d4cc, "Sink cabinet", 80, 50},
    {"stove", 60, 60, 90, low, false, 0xd0d2d0, "Oven", 50, 45},
    {"counter", 100, 60, 90, low, false, 0xd8d4cc, "Counter", 105, 65},
    {"bathtub", 170, 70, 55, low, false, 0xf0f0ec},
    {"basin", 60, 50, 85, low, false, 0xf0f0ec, "Bathroom cabinet", 38, 35},
    {"toilet", 40, 70, 80, low, false, 0xf0f0ec},
    {"washer", 60, 60, 90, low, false, 0xe8eaea, "Washing machine", 55, 35},
    {"workbench", 200, 60, 90, low, false, 0x8a6a48, "Workbench", 185, 125},
    {"shelf", 120, 50, 200, high, false, 0x6a7072, "Shelf", 360, 210},
    {"crate", 100, 60, 60, low, false, 0x9a7a52, "Crate", 150, 115},
    {"boiler", 80, 70, 180, high, false, 0xb8bcbc},
    {"hedge", 100, 50, 100, low, false, 0x3f6a36},
    {"flowerbed", 100, 50, 40, low, false, 0x6a4a34},
    {"lamp", 40, 40, 160, low, false, 0x3a3836},
    {"sideboard", 120, 40, 80, low, false, 0x7a5236, "Sideboard", 75, 70},
    {"island", 160, 90, 90, low, false, 0xd8d4cc, "Island", 120, 70},
    {"stool", 40, 40, 70, low, true, 0x6a4a34},
    {"side_table", 50, 50, 50, low, false, 0x7a5236},
    {"hamper", 50, 40, 60, low, false, 0xb8a078, "Laundry hamper", 52, 65},
    {"dresser", 100, 50, 90, low, false, 0x9a7656, "Dresser", 145, 80},
    {"bin", 30, 30, 50, low, false, 0x5a6266, "Trash bin", 22, 28},
    {"tool_cart", 70, 50, 100, low, false, 0xa83a32, "Tool cart", 96, 80},
    {"wardrobe4", 240, 60, 220, high, false, 0xa88a68, "Wardrobe", 480, 160},
    {"wardrobe6", 320, 60, 220, high, false, 0xa88a68, "Wardrobe", 640, 160},
    {"wardrobe2", 100, 60, 220, high, false, 0xa88a68, "Wardrobe", 200, 160},
    {"shelves", 120, 40, 180, high, false, 0xa88a68, "Shelves", 140, 80},
    {"sofa2", 150, 90, 85, low},
    {"sofa4", 270, 90, 85, low},
    {"oval_coffee", 120, 60, 42, low},
    {"square_side", 50, 50, 55, low},
    {"fridge2", 100, 70, 190, high, false, 0xa88a68, "Refrigerator", 450, 70},
    {"stove6", 90, 60, 90, low, false, 0xd0d2d0, "Large oven", 80, 65},
    {"dishwasher", 60, 60, 90, low, false, 0xa88a68, "Dishwasher", 55, 50},
    {"sink_upper", 120, 60, 215, hung, false, 0xa88a68, "Sink cabinet", 165, 50},
    {"counter_upper", 100, 60, 215, hung, false, 0xa88a68, "Counter", 180, 65},
    {"basin_upper", 60, 50, 215, hung, false, 0xa88a68, "Bathroom cabinet", 62, 35},
    {"double_basin", 140, 50, 85, low, false, 0xf0f0ec, "Double vanity", 90, 45},
    {"bath_counter", 90, 50, 85, low, false, 0xf0f0ec, "Bathroom cabinet", 60, 40},
    {"pedestal_sink", 60, 50, 85, low, false, 0xf0f0ec},
    {"square_bin", 30, 30, 50, low, false, 0x5a6266, "Trash bin", 22, 28},
    {"shower", 90, 90, 210, Solid | Cutaway, false, 0xfafaf8},
    {"counter_corner", 60, 60, 90, low, false, 0xa88a68},
    {"corner_upper", 60, 60, 215, hung, false, 0xa88a68},
    // ---- Buildings ----
    {"workstation", 140, 70, 120, low, false, 0xd8d4cc, "Desk", 45, 38},
    {"office_chair", 60, 60, 100, low, true, 0x2e3032},
    {"meeting_table", 240, 120, 75, low, false, 0x8a5c3a},
    {"whiteboard", 180, 10, 200, 0, false, 0xf4f4f2}, // Hangs on the wall: nothing to bump into.
    {"copier", 70, 60, 110, low, false, 0xd8dadc, "Copier", 20, 40},
    {"file_cabinet", 50, 60, 130, low, false, 0x8c908e, "File cabinet", 90, 45},
    {"water_cooler", 40, 40, 130, low, false, 0xe8eaea, "Water cooler", 20, 40},
    {"vending", 100, 80, 190, high, false, 0xa83a32, "Vending machine", 200, 32},
    {"reception_desk", 240, 80, 110, low, false, 0x6b4a33, "Reception desk", 120, 60},
    {"turnstile", 30, 120, 100, low, false, 0xb4b8ba},
    {"waiting_seats", 200, 60, 85, low, false, 0x3e4c62},
    {"server_rack", 60, 100, 210, high, false, 0x1e2022},
    {"divider", 100, 10, 130, low, false, 0x7a8894},
    {"lectern", 60, 50, 115, low, false, 0x6b4a33},
    {"teller", 160, 80, 190, low, false, 0xb0a48c, "Service counter", 60, 45},
    {"metal_detector", 90, 60, 220, Cutaway, false, 0xc8ccce}, // Walked through.
    {"flag", 40, 40, 240, low, false, 0x2e5a3a},
    {"archive_shelf", 120, 40, 220, high, false, 0x6a7072, "Archive", 300, 45},
    {"dais", 300, 80, 120, low, false, 0x6b4a33, "Bench drawers", 80, 60},
    {"stall_panel", 10, 150, 190, high, false, 0x8c908e},
    {"urinal", 40, 40, 120, low, false, 0xf4f4f2},
    {"mailboxes", 160, 40, 170, high, false, 0xb4b8ba, "Mailboxes", 60, 32},
    {"treadmill", 80, 180, 140, low, false, 0x2e3032},
    {"weight_bench", 130, 170, 110, low, false, 0x2e3032},
    {"pool_table", 260, 140, 85, low, false, 0x2e6a4a},
    {"bike_rack", 180, 70, 100, low, false, 0xb4b8ba},
    {"lounger", 70, 190, 60, low, false, 0xe8e4dc},
    {"grill", 110, 60, 110, low, false, 0x2e3032},
    {"car", 180, 440, 150, low, false, 0x8a8f8c, "Car trunk", 350, 160},
    {"motorcycle", 80, 210, 110, low, false, 0xa83a32},
    {"boom_barrier", 320, 30, 110, low, false, 0xe8b030},
    {"cone", 40, 40, 70, low, true, 0xe0702a},
    {"bollard", 20, 20, 90, low, false, 0xe8b030},
    {"shutter", 400, 20, ceilingCm, high, false, 0x9a9ea0},
    {"stripe", 10, 100, 1, 0, false, 0xe8e6e0}, // Painted on the floor.
    {"transformer", 220, 160, 220, high, false, 0x6a7a70},
    {"switchgear", 80, 70, 210, high, false, 0xb8bab6, "Electrical panel", 30, 40},
    {"generator", 320, 130, 180, high, false, 0xc8a030},
    {"pump", 100, 60, 90, low, false, 0x2e5a7a},
    {"water_tank", 200, 200, 240, high, false, 0x3a6a8a},
    {"pipes", 200, 20, 230, Solid | Cutaway, false, 0x8a8f8c},
    {"extinguisher", 20, 20, 100, low, false, 0xb02a22},
    {"fire_hose", 70, 20, 160, low, false, 0xb02a22},
    {"air_unit", 200, 120, 160, low, false, 0xc8ccca},
    {"lockers", 120, 50, 190, high, false, 0x5a7896, "Lockers", 200, 90},
    {"cleaning_cart", 60, 100, 110, low, false, 0xd8b030, "Cleaning cart", 60, 160},
    {"scaffold", 200, 100, 250, Solid | Cutaway, false, 0xb4b8ba},
    {"brick_pallet", 120, 100, 100, low, false, 0xa86d52},
    {"cement_bags", 100, 80, 70, low, false, 0xb8b2a4},
    {"rebar", 400, 40, 30, low, false, 0x7a5a48},
    {"cement_mixer", 100, 130, 140, low, false, 0xe0902a},
    {"wheelbarrow", 70, 140, 70, low, true, 0x3a7a4a},
    {"sand", 200, 200, 80, low, false, 0xc8ac78},
    {"plywood", 240, 120, 60, low, false, 0xb8905a},
    {"safety_rail", 200, 10, 110, low, false, 0xe0702a},
    {"portable_toilet", 110, 110, 230, high, false, 0x2e6a8a},
    {"steel_prop", 20, 20, 270, low, false, 0xb0503a},
    {"drum", 60, 60, 90, low, false, 0x2e5a7a, "Drum", 60, 40},
    {"pipe_stack", 300, 80, 60, low, false, 0xb8bcbc},
    {"mast", 160, 160, 270, Solid | Cutaway, false, 0xe0b030},
    {"rebar_column", 60, 60, 200, low, false, 0x9a9c98},
    {"parapet", 100, 20, 110, low, false, 0xa8a8a2},
    {"solar_panel", 200, 110, 110, low, false, 0x1e2a44},
    {"pool", 500, 300, 30, low, false, 0x4aa0b8},
    {"satellite_dish", 120, 120, 170, low, false, 0xd8dadc},
    {"storey_sign", 60, 10, 190, 0, false, 0x24405e}, // On the wall. Its style is the storey, from B3 at 0 and L at 3.
    {"helipad", 600, 600, 1, 0, false, 0xe8e6e0},     // Painted on the roof.
    // ---- What gives a room its life ----
    {"wall_shelf", 100, 20, 180, 0, false, 0xa98058, "Wall shelf", 22, 40, 140},
    {"kitchen_shelf", 80, 20, 190, 0, false, 0xa98058, "Kitchen shelf", 18, 32, 145},
    {"wall_clock", 40, 10, 210, 0, false, 0xf2f1ec, "", 0, 0, 170},
    {"painting", 80, 10, 190, 0, false, 0x6b4a33, "", 0, 0, 130},
    {"photos", 100, 10, 190, 0, false, 0x2e2c2a, "", 0, 0, 130},
    {"poster", 60, 10, 200, 0, false, 0xa83a32, "", 0, 0, 115},
    {"wall_mirror", 50, 10, 190, 0, false, 0xb8964a, "", 0, 0, 100},
    {"medicine_cabinet", 50, 20, 190, 0, false, 0xf2f1ec, "Medicine cabinet", 12, 25, 135},
    {"towel_rack", 60, 10, 135, 0, false, 0xb4b8ba, "", 0, 0, 95},
    {"coat_rack", 100, 20, 180, 0, false, 0xa98058, "", 0, 0, 90},
    {"noteboard", 100, 10, 190, 0, false, 0xb0875a, "", 0, 0, 120},
    {"calendar", 30, 10, 180, 0, false, 0xf2f1ec, "", 0, 0, 135},
    {"wall_phone", 20, 10, 165, 0, false, 0xe4dcc4, "", 0, 0, 125},
    {"wall_lamp", 20, 20, 200, 0, false, 0xb8964a, "", 0, 0, 165},
    {"deer_trophy", 60, 40, 225, 0, false, 0x8a6446, "", 0, 0, 145},
    {"dartboard", 50, 10, 195, 0, false, 0x2e2c2a, "", 0, 0, 145},
    {"pegboard", 120, 10, 200, 0, false, 0xb89a70, "", 0, 0, 115},
    {"diploma", 40, 10, 185, 0, false, 0x6b4a33, "", 0, 0, 140},
    {"first_aid_box", 40, 20, 180, 0, false, 0xf2f1ec, "First aid box", 9, 25, 140},
    {"range_hood", 60, 50, 220, 0, false, 0xb4b8ba, "", 0, 0, 150},
    {"neon_sign", 100, 10, 215, 0, false, 0xe0508a, "", 0, 0, 165},
    {"menu_board", 160, 10, 215, 0, false, 0x2a2e2c, "", 0, 0, 145},
    {"microwave", 50, 40, 120, 0, false, 0xd8dadc, "Microwave", 14, 32, 90},
    {"coffee_maker", 30, 30, 125, 0, false, 0x2e3032, "", 0, 0, 90},
    {"radio", 40, 20, 115, 0, false, 0x6b4a33, "", 0, 0, 90},
    {"grandfather_clock", 50, 30, 210, high, false, 0x6b4a33},
    {"piano", 150, 60, 120, low, false, 0x3a302a},
    {"fireplace", 120, 40, 120, low, false, 0xa86d52},
    {"wood_stove", 70, 60, 90, low, false, 0x2e3032},
    {"jukebox", 90, 60, 150, low, false, 0xa83a32},
    {"arcade", 70, 80, 180, high, false, 0x2e4a7a},
    {"popcorn_machine", 60, 60, 170, thin, false, 0xb02a22},
    {"dryer", 60, 60, 90, low, false, 0xe8eaea, "Clothes dryer", 55, 35},
    {"chest_freezer", 120, 70, 90, low, false, 0xf0f0ec, "Chest freezer", 220, 100},
    {"ottoman", 50, 50, 45, low, false, 0x5d6f7c},
    {"bar_counter", 150, 60, 110, low, false, 0x6b4a33, "Bar", 140, 60},
    {"display_case", 120, 50, 110, low, false, 0x6b4a33, "Display case", 90, 60},
    {"clothes_rack", 120, 50, 160, thin, false, 0xb4b8ba, "Clothes rack", 160, 120},
    {"magazine_stand", 80, 40, 150, thin, false, 0x5a5e60},
    {"dumpster", 180, 110, 130, low, false, 0x2e5a3a, "Dumpster", 600, 160},
    {"vanity", 100, 50, 170, thin, false, 0xa98058, "Vanity", 60, 45},
    {"safe", 60, 60, 90, low, false, 0x4a4e52, "Safe", 70, 45},
    {"speaker", 40, 40, 110, low, false, 0x2a2a2c},
    {"ficus", 60, 60, 190, thin, false, 0x4f7a43},
    {"gurney", 80, 200, 90, low, false, 0xe4e8ea},
    {"hand_truck", 60, 50, 120, low, false, 0xb02a22},
    {"picnic_table", 180, 160, 75, low, false, 0xa98058},
    {"dog_house", 80, 100, 90, low, false, 0xa83a32},
    {"bird_bath", 60, 60, 90, low, false, 0xb8b6b0},
    {"garden_gnome", 30, 30, 60, low, false, 0xb02a22},
    {"swing_set", 300, 160, 200, thin, false, 0xb02a22},
    {"railing", 10, 100, 100, low, false, 0x5a4636},
    // The lintel over a doorway without a leaf (addDoorway). The body walks under it, so it is not solid.
    {"archway", 100, grid::innerCm, ceilingCm, Cutaway, false, 0xe8e2d6},
    // One turn of a stairwell, see wellAt. Walked on, like a flight: only its railings are solid.
    {"stairwell", 280, 350, grid::storeyCm / 2, Cutaway, false, 0x9a9c98},
    {"lift_door", 110, grid::outerCm, grid::doorCm, high, false, 0xb4b8ba},
    {"cabin", 170, 170, 0, 0, false, 0xb4b8ba},
};
// Optional alignment for editors: nearest multiple of step, also for negative values.
inline int snap(int cm, int step) {
    return int(std::floor(float(cm) / step + .5f)) * step;
}
// Walls and what is cut into them: they separate rooms.
inline bool isMasonry(int piece) {
    return (piece >= Wall + 1 && piece <= Pane + 1) || piece == Arch + 1 || piece == LiftDoor + 1;
}
// What shades walls in the view, and is shaded as one: they ignore furniture (Vision::castShadows, solid.glsl).
inline bool shadesWalls(int piece) { return piece <= Pane + 1 || isMasonry(piece); }
inline bool isWall(int piece) { return piece == Wall + 1 || piece == Facade + 1; }
// x and z are the minimum corner. Odd turns swap width and depth. A positive width or
// depth replaces the catalog size.
inline Fixture makePiece(Kind kind, int x, int z, int turn = 0, int width = 0, int depth = 0) {
    const Piece &p = catalog[kind];
    int w = width > 0 ? width : p.width, d = depth > 0 ? depth : p.depth;
    if (turn & 1)
        std::swap(w, d);
    Fixture item{{x * .01f, z * .01f, (x + w) * .01f, (z + d) * .01f}, p.height * .01f, p.flags};
    item.piece = uint8_t(kind + 1);
    item.turn = turn & 3;
    return item;
}
inline bool isStairs(int piece) { return piece == Stairs + 1 || piece == Steps + 1; }
// Fixture::visual of a flight that is a ramp for cars (bit 0 marks stacked flights, see stackFlights).
constexpr uint16_t rampFlight = 2, rampRail = 2; // rampRail: high byte of the visual of its railings.
inline bool isWalkedOn(int piece) { return isStairs(piece) || piece == Well + 1; }
// Hung on the wall behind it: it goes see-through when that wall comes down (Room::frame).
inline bool hangsOnWall(int piece) {
    return (piece > WallShelf && piece <= MenuBoard + 1) || piece == Whiteboard + 1 || piece == StoreySign + 1;
}
inline bool isFree(const World &world, const Fixture &item) {
    // Touching sides are allowed, overlapping ones are not. Stairs are walked on, but nothing stands on them.
    constexpr float gap = .001f;
    bool free = true;
    const float above = item.piece ? catalog[item.piece - 1].above * .01f : 0;
    world.visit(item.box, [&](ObjectId, const Fixture &o) {
        free = free && !((!above || o.rise > above) && (o.flags & Solid || isWalkedOn(o.piece) || o.piece == Cabin + 1 || o.piece == Arch + 1) && overlap(item, o, gap));
    });
    return free;
}
// Stairs: one flight seen from both floors. The piece of the upper one (downstairs) goes down from its entry, the
// front edge along local +Z, towards the back. The piece of the lower one (upstairs) goes up from its own entry. Placed
// half a turn apart, they are the same flight: a point on one is the point of the other moved by the
// difference of their centres. Walking past the middle of the flight changes the floor (Simulation::climb).
constexpr float flightRise = grid::storeyCm * .01f;
constexpr float railCm = 10; // Railings take this much of each side and of the back of the flight.
// Fractions of the piece: u across its width, v from the back (0) to the entry (1). Outside is below 0 or above 1.
inline Ground stairLocal(const Fixture &s, float x, float z) {
    float fx = (x - s.box.x) / (s.box.right - s.box.x), fz = (z - s.box.z) / (s.box.front - s.box.z);
    switch (s.turn & 3) {
    case 1: return {fz, 1 - fx};
    case 2: return {1 - fx, 1 - fz};
    case 3: return {1 - fz, fx};
    }
    return {fx, fz};
}
// The inverse: a rectangle of the piece in those fractions, as world bounds.
inline Box stairPart(const Fixture &s, float u0, float v0, float u1, float v1) {
    auto at = [&](float u, float v) {
        float fx = u, fz = v;
        switch (s.turn & 3) {
        case 1: fx = 1 - v, fz = u; break;
        case 2: fx = 1 - u, fz = 1 - v; break;
        case 3: fx = v, fz = 1 - u; break;
        }
        return Ground{s.box.x + (s.box.right - s.box.x) * fx, s.box.z + (s.box.front - s.box.z) * fz};
    };
    Ground a = at(u0, v0), b = at(u1, v1);
    return {std::min(a.x, b.x), std::min(a.z, b.z), std::max(a.x, b.x), std::max(a.z, b.z)};
}
// Share of the way down, from 0 at the entry of the upper floor to 1 at the entry of the lower one. Negative when off it.
inline float flightDepth(const Fixture &s, float x, float z) {
    Ground l = stairLocal(s, x, z);
    if (l.x < 0 || l.x > 1 || l.z < 0 || l.z > 1)
        return -1;
    return s.piece == Steps + 1 ? l.z : 1 - l.z;
}
// Solid railings on both sides and at the back of the flight, inside its footprint. tag goes to the high byte
// of the railing's visual (see stackFlights).
inline void addRails(World &world, ObjectId stairs, bool back = true, uint16_t tag = 0) {
    const Fixture s = world.get(stairs);
    float wide = s.turn & 1 ? s.box.front - s.box.z : s.box.right - s.box.x;
    float deep = s.turn & 1 ? s.box.right - s.box.x : s.box.front - s.box.z;
    float side = railCm * .01f / wide, depth = railCm * .01f / deep;
    const Box parts[] = {stairPart(s, 0, 0, side, 1), stairPart(s, 1 - side, 0, 1, 1), stairPart(s, side, 0, 1 - side, depth)};
    for (int i = 0; i < (back ? 3 : 2); ++i) {
        Fixture rail{parts[i], catalog[Rail].height * .01f, catalog[Rail].flags};
        rail.piece = Rail + 1;
        rail.turn = s.turn;
        rail.visual = uint16_t(s.piece | tag << 8); // The flight it belongs to, for the drawing.
        world.add(rail);
    }
}
// Stacked flights: on the ground floor the basement flight runs under the one going up, in the same footprint
// and half a turn from it. The one going up is entered from the street side, the one going down from behind
// (Simulation::climb picks by where the body came in). Neither keeps its back railing, which would close the
// entry of the other. Both keep their side railings; those of the basement flight (tag 1) draw only the shaft.
inline bool stacked(const Fixture &s) { return isStairs(s.piece) && (s.visual & 1); }
inline ObjectId stackPartner(const World &world, const Fixture &item) {
    ObjectId found = 0;
    constexpr float e = .001f;
    world.visit(item.box, [&](ObjectId id, const Fixture &o) {
        if (isStairs(o.piece) && o.piece != item.piece && o.turn == ((item.turn + 2) & 3) && fabsf(o.box.x - item.box.x) < e &&
            fabsf(o.box.z - item.box.z) < e && fabsf(o.box.right - item.box.right) < e && fabsf(o.box.front - item.box.front) < e)
            found = id;
    });
    return found;
}
inline void stackFlights(World &world, ObjectId a, ObjectId b) {
    std::vector<ObjectId> rails;
    world.visit(world.get(a).box, [&](ObjectId id, const Fixture &o) {
        if (o.piece == Rail + 1 && (o.visual & 255) == world.get(a).piece)
            rails.push_back(id);
    });
    for (ObjectId id : rails)
        world.remove(id);
    for (ObjectId id : {a, b}) {
        world.setVisual(id, 1);
        addRails(world, id, false, world.get(id).piece == Stairs + 1);
    }
}
// The landing is outside the lowest tread, along the furniture's local +Z axis.
inline Ground landing(const Fixture &stairs) {
    Ground p = stairs.center();
    if (stairs.turn == 0)
        p.z = stairs.box.front + .67f;
    else if (stairs.turn == 1)
        p.x = stairs.box.x - .67f;
    else if (stairs.turn == 2)
        p.z = stairs.box.z - .67f;
    else
        p.x = stairs.box.right + .67f;
    return p;
}
// Stairwell of a tall building: two half flights side by side and a landing between them, the same footprint on
// every storey. The entry is the front (local +Z). Seen from any storey, the first lane (u below one half) goes up
// from it to the landing, half a storey higher, and the second one goes down to the landing, half a storey lower.
// So the landing belongs to both: crossing it from the first lane to the second is reaching the storey above,
// and from the second to the first, the one below (Simulation::climb).
enum : uint16_t { WellUp = 1, WellDown = 2 }; // Fixture::visual: the lanes that lead somewhere.
constexpr float wellLanding = 126.f / 350, wellRailCm = 20;
// Height of the feet above the floor of the storey, for a point of the well in the fractions of stairLocal.
inline float wellLift(Ground at) {
    float up = flightRise / 2 * std::clamp((1 - at.z) / (1 - wellLanding), 0.f, 1.f);
    return at.x < .5f ? up : -up;
}
// The well of a storey under a point, by its number, or -1.
inline int wellAt(const World &world, float x, float z) {
    const auto &wells = world.wells[world.level];
    for (size_t k = 0; k < wells.size(); ++k) {
        Ground l = stairLocal(world.get(wells[k]), x, z);
        if (l.x >= 0 && l.x <= 1 && l.z >= 0 && l.z <= 1)
            return int(k);
    }
    return -1;
}
inline ObjectId addWell(World &world, int x, int z, int turn, unsigned lanes) {
    Fixture item = makePiece(Well, x, z, turn);
    if (!isFree(world, item))
        return 0;
    item.visual = uint16_t(lanes);
    const ObjectId id = world.add(item);
    const float half = wellRailCm / 2 / catalog[Well].width;
    // The railing between the lanes. A lane that leads nowhere, at both ends of the building, is closed.
    Box parts[3] = {stairPart(item, .5f - half, wellLanding, .5f + half, 1)};
    int count = 1;
    if (!(lanes & WellUp))
        parts[count++] = stairPart(item, 0, wellLanding, .5f - half, 1);
    if (!(lanes & WellDown))
        parts[count++] = stairPart(item, .5f + half, wellLanding, 1, 1);
    for (int i = 0; i < count; ++i) {
        Fixture rail{parts[i], catalog[Rail].height * .01f, catalog[Rail].flags};
        rail.piece = Rail + 1;
        rail.turn = item.turn;
        rail.visual = uint16_t((Well + 1) | (i ? 1 : 0) << 8 | lanes << 9); // High byte: closes a lane, and the lanes.
        world.add(rail);
    }
    world.wells[world.level].push_back(id);
    return id;
}
// Furniture and columns. Returns zero when another solid object occupies the space.
inline ObjectId place(World &world, Kind kind, int x, int z, int turn = 0, int width = 0,
                      int depth = 0) {
    if (kind == Door || kind == Pane || kind == Jamb || kind >= Rail)
        return 0; // Openings are cut into walls, see addDoor and addWindow. Railings come with stairs.
    auto item = makePiece(kind, x, z, turn, width, depth);
    const ObjectId partner = kind == Stairs || kind == Steps ? stackPartner(world, item) : 0;
    if (!partner && !isFree(world, item))
        return 0;
    ObjectId id = world.add(item);
    if (partner)
        stackFlights(world, partner, id);
    else if (kind == Stairs || kind == Steps)
        addRails(world, id);
    return id;
}
// x and z are the centre in centimetres. Pieces without anyAngle accept right angles only.
inline ObjectId placeAngled(World &world, Kind kind, int x, int z, float degrees, int width = 0,
                            int depth = 0) {
    const Piece &p = catalog[kind];
    if (kind <= Steps || kind >= Rail)
        return 0;
    auto item = turnedBox(x * .01f, z * .01f, (width > 0 ? width : p.width) * .01f,
                          (depth > 0 ? depth : p.depth) * .01f, degrees, p.height * .01f, p.flags);
    item.piece = uint8_t(kind + 1);
    item.turn = int(std::round(degrees / 90)) & 3;
    return (p.anyAngle || !item.turned()) && isFree(world, item) ? world.add(item) : 0;
}
// A wall lies centred on a grid line from (x0, z0) to (x1, z1), both ends extended by half its
// thickness, so corners close and crossing walls overlap. Walls may overlap each other, never
// furniture. Returns zero for a slanted or empty line.
inline ObjectId addWall(World &world, Kind kind, int x0, int z0, int x1, int z1, int thick = 0) {
    if (!isWall(kind + 1) || (x0 != x1 && z0 != z1) || (x0 == x1 && z0 == z1))
        return 0;
    float t = (thick > 0 ? thick : catalog[kind].depth) * .005f;
    Fixture item{{std::min(x0, x1) * .01f - t, std::min(z0, z1) * .01f - t, std::max(x0, x1) * .01f + t,
                  std::max(z0, z1) * .01f + t},
                 catalog[kind].height * .01f, catalog[kind].flags};
    item.piece = uint8_t(kind + 1);
    item.turn = x0 == x1;
    bool free = true;
    world.visit(item.box, [&](ObjectId, const Fixture &o) {
        free = free && (isWall(o.piece) || (!(o.flags & Solid) && !isWalkedOn(o.piece) && o.piece != Arch + 1) || !overlap(item, o, .001f));
    });
    return free ? world.add(item) : 0;
}
// Removes width centimetres of the wall that runs through the point (x, z), centred on it, and
// returns the bounds of the gap. Fails (empty box) when no single wall crosses the whole gap.
inline Box cutWall(World &world, int x, int z, int width, Kind &kind, bool &turned) {
    float px = x * .01f, pz = z * .01f, half = width * .005f;
    ObjectId found = 0;
    world.visit({px, pz, px, pz}, [&](ObjectId id, const Fixture &o) {
        bool along = o.turn ? o.box.z <= pz - half && o.box.front >= pz + half
                            : o.box.x <= px - half && o.box.right >= px + half;
        if (isWall(o.piece) && along)
            found = id;
    });
    if (!found)
        return {};
    Fixture wall = world.get(found);
    kind = Kind(wall.piece - 1);
    turned = wall.turn;
    world.remove(found);
    Box gap = wall.box, before = wall.box, after = wall.box;
    if (wall.turn) {
        gap.z = before.front = pz - half;
        gap.front = after.z = pz + half;
    } else {
        gap.x = before.right = px - half;
        gap.right = after.x = px + half;
    }
    for (Box b : {before, after})
        if (b.right - b.x > .001f && b.front - b.z > .001f) {
            wall.box = b;
            world.add(wall);
        }
    return gap;
}
// Bits of the visual of an opening above the wall kind. Glazing: a pane from the floor to the ceiling, for offices
// and glass partitions. Glass door: seen through also when closed.
// Bare: a window without curtains, for machine rooms and works. Barred: bare, with bars, for cells.
constexpr uint16_t sashWindow = 4, glazedPane = 8, glassDoor = 16, bareWindow = 32, barredWindow = 64;
// Of a door: the one of a stairwell, painted steel. Marked by readScene.
constexpr uint16_t fireDoor = 32;
// Of a door, where its leaf goes (hangDoor): towards +X or +Z instead of -X or -Z, hinged at the end of higher
// coordinate instead of the lower one. hungDoor: the side is known, from the generator or the scene file.
constexpr uint16_t hingeFar = 64, swingPlus = 128, hungDoor = 1024;
constexpr float leafThick = .045f;
// The place of the leaf while open: a quarter turn around its hinge, into the room.
inline Box openLeaf(const Fixture &door) {
    const Ground c = door.center();
    const Box &b = door.box;
    const bool plus = door.visual & swingPlus, far = door.visual & hingeFar;
    if (door.turn) {
        const float wide = b.front - b.z, z = far ? b.front - leafThick : b.z;
        return {plus ? c.x : c.x - wide, z, plus ? c.x + wide : c.x, z + leafThick};
    }
    const float wide = b.right - b.x, x = far ? b.right - leafThick : b.x;
    return {x, plus ? c.z : c.z - wide, x + leafThick, plus ? c.z + wide : c.z};
}
// Hangs a door so that it opens into the room on that side and ends beside the nearest wall across, as real ones do.
// The walls of that room must be there already.
inline void hangDoor(World &world, ObjectId id, bool plus) {
    const Fixture door = world.get(id);
    const bool z = door.turn;
    constexpr float reach = 8;
    const float lo = z ? door.box.z : door.box.x, hi = z ? door.box.front : door.box.right;
    // What the open leaf could rest beside, past half of its width: a stub before a passage is no wall.
    const float n0 = (z ? door.center().x : door.center().z) + (plus ? .55f : -.55f), n1 = n0 + .01f;
    float before = reach, after = reach;
    world.visit(z ? Box{n0, lo - reach, n1, hi + reach} : Box{lo - reach, n0, hi + reach, n1}, [&](ObjectId, const Fixture &o) {
        if (!(isWall(o.piece) || o.piece == Pane + 1 || o.piece == Jamb + 1 || o.piece == Door + 1) || o.turn == door.turn)
            return;
        const float a = z ? o.box.z : o.box.x, b = z ? o.box.front : o.box.right;
        if (b <= lo + .01f)
            before = std::min(before, lo - b);
        if (a >= hi - .01f)
            after = std::min(after, a - hi);
    });
    const unsigned look = door.visual & ~unsigned(hingeFar | swingPlus);
    world.setVisual(id, uint16_t(look | hungDoor | (plus ? swingPlus : 0) | (after < before - .01f ? hingeFar : 0)));
}
// What a door is while closed.
inline unsigned doorFlags(const Fixture &door) {
    return door.visual & glassDoor ? unsigned(Solid | Glass | StopsShot | Cutaway) : catalog[Door].flags;
}
// visual keeps the kind of the wall around the opening, for its lintel and sill.
inline Fixture openingPiece(Kind kind, Box b, bool turned, Kind wall) {
    Fixture item{b, catalog[kind].height * .01f, catalog[kind].flags};
    item.piece = uint8_t(kind + 1);
    item.visual = uint16_t(wall + 1);
    item.turn = turned;
    return item;
}
// A door centred on (x, z) inside a wall: a 100 cm opening with two fixed 10 cm jambs and the
// 80 x 210 cm leaf, all as thick as the wall. Only the leaf opens. Returns the leaf.
inline ObjectId addDoor(World &world, int x, int z, bool glass = false) {
    Kind kind;
    bool turned;
    Box g = cutWall(world, x, z, grid::doorWidthCm, kind, turned);
    if (g.right <= g.x)
        return 0;
    float f = grid::frameCm * .01f;
    Box a = g, b = g, leaf = g;
    if (turned) {
        a.front = leaf.z = g.z + f;
        b.z = leaf.front = g.front - f;
    } else {
        a.right = leaf.x = g.x + f;
        b.x = leaf.right = g.right - f;
    }
    world.add(openingPiece(Jamb, a, turned, kind));
    world.add(openingPiece(Jamb, b, turned, kind));
    auto door = openingPiece(Door, leaf, turned, kind);
    if (glass) {
        door.visual |= glassDoor;
        door.flags = doorFlags(door);
    }
    return world.add(door);
}
// An opening without a leaf, width centimetres centred on (x, z): a 10 cm jamb on each side and a lintel at
// the height of the doors, for open plans between rooms. Returns false when no single wall spans it.
inline bool addDoorway(World &world, int x, int z, int width) {
    Kind kind;
    bool turned;
    Box g = cutWall(world, x, z, width, kind, turned);
    if (g.right <= g.x)
        return false;
    float f = grid::frameCm * .01f;
    Box a = g, b = g, over = g;
    if (turned) {
        a.front = over.z = g.z + f;
        b.z = over.front = g.front - f;
    } else {
        a.right = over.x = g.x + f;
        b.x = over.right = g.right - f;
    }
    world.add(openingPiece(Jamb, a, turned, kind));
    world.add(openingPiece(Jamb, b, turned, kind));
    world.add(openingPiece(Arch, over, turned, kind));
    world.passages.push_back(g);
    return true;
}
// A fixed window starts with open curtains. Closing them adds Opaque without changing collision. look: the bits above.
inline ObjectId addWindow(World &world, int x, int z, int width = 0, unsigned look = 0) {
    Kind kind;
    bool turned;
    Box g = cutWall(world, x, z, width > 0 ? width : catalog[Pane].width, kind, turned);
    if (g.right <= g.x)
        return 0;
    auto pane = openingPiece(Pane, g, turned, kind);
    pane.visual |= uint16_t(look);
    return world.add(pane);
}
// A lift door centred on (x, z) inside a wall, with the cabin behind it, on the side given by a step of -1, 0 or 1
// along each axis. Every storey where the lift stops has both. Returns the door.
constexpr float slideSteps = 63; // Of the leaves, in the high bits of the visual: see slideOf.
inline float slideOf(const Fixture &door) { return (door.visual >> 10) / slideSteps; }
inline ObjectId addLift(World &world, int x, int z, int sideX, int sideZ) {
    Kind kind;
    bool turned;
    Box g = cutWall(world, x, z, catalog[LiftDoor].width, kind, turned);
    if (g.right <= g.x || turned != (sideX != 0) || (sideX != 0) == (sideZ != 0))
        return 0;
    const int half = catalog[Cabin].width / 2, away = half + 15; // Behind the face of the wall.
    Fixture cabin = makePiece(Cabin, x + sideX * away - half, z + sideZ * away - half);
    cabin.turn = uint8_t(sideZ < 0 ? 0 : sideX > 0 ? 1 : sideZ > 0 ? 2 : 3); // Its front, at the door.
    if (!isFree(world, cabin))
        return 0;
    const ObjectId inside = world.add(cabin);
    const ObjectId door = world.add(openingPiece(LiftDoor, g, turned, kind));
    world.stops[world.level].push_back({inside, door});
    return door;
}

// The generator tests curtain access with the same selection rule used by the interaction prompt.
inline ObjectId nearbyOpening(const World &world, float x, float z, bool indoors) {
    // Allow reaching a curtain across a sofa. Doors keep their original reach.
    float best = 1.8f;
    ObjectId found = 0;
    world.visit({x - best, z - best, x + best, z + best}, [&](ObjectId id, const Fixture &o) {
        const bool door = o.piece == Door + 1 || o.piece == LiftDoor + 1;
        if (!door && !(indoors && o.piece == Pane + 1 && !(o.visual & (bareWindow | barredWindow))))
            return;
        auto p = o.nearest(x, z);
        if (o.piece == Pane + 1) {
            // Aim inside the frame so the adjoining wall does not block a sideways reach.
            if (o.turn)
                p.z += (o.center().z - p.z) * .1f;
            else
                p.x += (o.center().x - p.x) * .1f;
        }
        float distance = hypotf(p.x - x, p.z - z);
        if (door && distance >= 1.25f)
            return;
        if (distance < best && world.clearReach(x, z, p.x, p.z, id))
            found = id, best = distance;
    });
    return found;
}
