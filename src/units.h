#pragma once
#include "plans.h"

// Floor plans of the parts of a tall building: flats, offices, lobbies, service rooms (src/unit.h). The same
// drawings as the houses of src/plans.h, with three differences. The last row is the side of the corridor and the
// first one the facade. The sizes are chosen to fill the place exactly. And the letters mean what "uses" says:
// a word sets the use for the letters after it. Without it they mean the same as in a house.
//
// Links, besides those of houses: "A>" a door to the corridor, "A]" a wide opening to it, "A<" a glass door to
// the street, "A{" the main entrance, two of them side by side.
//
// Where: the plate has a ring corridor around the core. Corner: at the end of a long side, its door near the last
// column. Middle: between two corners. Flank: on a short side. Half and Strip: half and all of a long side.
// Service: the rooms inside the core, 8 x 3 m without windows.
enum Where { Corner, Middle, Flank, Half, Strip, Service };
struct UnitPlan {
    Plan plan;
    Where where;
    const char *uses = nullptr;
};

// ---- Homes ----
constexpr UnitPlan flats[] = {
    {{"flat_one", "350-450 150-200 250-300 200-300", "300-350 150 200-250", "LLMM llll KlBS", "K=L M-L B-L S-L L>"}, Middle},
    {{"flat_wide", "250-300 150 350-450 250-350", "300-350 150 200-250", "LLLM lllM BlKK", "K=L M-L B-L L>"}, Middle},
    {{"flat_two", "300-350 150 200-300 300-350", "300-350 150 200-250", "MLLA llll BlKK", "K=L M-L A-L B-L L>"}, Middle},
    {{"corner_two", "300-400 300-350 350-500 150-200", "300-350 150 200-250", "MALL llll BSKl", "K=L M-L A-L B-L S-L L>"}, Corner},
    {{"corner_three", "300-400 250-350 350-500 150-200", "300-350 150 200-250", "MALL llll CBKl", "K=L M-L A-L C-L B-L L>"}, Corner},
    {{"corner_suite", "400-550 200-300 200-350 150-200", "300-350 150 200-250", "LLMM llll KBWl", "K=L M-L B-L W-L L>"}, Corner},
    {{"flank_one", "350-450 150 300-400", "300-450 150 200-250 200-250", "LLM lll KlB KlW", "K=L M-L B-L W-L L>"}, Flank},
    {{"flank_two", "350 150 150 250-300", "300-450 150 200-250 200-250", "MLLA llll KKlB KKlS", "K=L M-L A-L B-L S-L L>"}, Flank},
};
constexpr UnitPlan penthouses[] = {
    {{"penthouse", "350-450 300-400 300-400 350-450 200-450 150-250", "300-350 150 200-250", "MACDLL llllll QBWKSl",
      "K=L D=L M-L A-L C-L Q-L B-L W-L S-L L>"}, Half},
    {{"penthouse_study", "350-450 300-400 350-500 350-450 200-450 150-250", "300-350 150 200-250", "MAODLL llllll QBWKSl",
      "K=L D=L M-L A-L O-L Q-L B-L W-L S-L L>"}, Half},
    {{"flank_one", "350-450 150 300-400", "300-450 150 200-250 200-250", "LLM lll KlB KlW", "K=L M-L B-L W-L L>"}, Flank},
};
// Shared by who lives there.
constexpr UnitPlan amenities[] = {
    {{"gym", "1000-1500 500-800 700-1000 1000-1400", "650-750", "GKPW", "G> K> P> W> P-K"}, Strip, "gym G break K party P washers W"},
    {{"club", "1000-1500 800-1100 400-600 1000-1400", "650-750", "PGFC", "P> G> F> C>"}, Strip, "party P gym G files F classroom C"},
};

// ---- Work ----
constexpr UnitPlan offices[] = {
    {{"open_floor", "350-450 800-1200 350-500 800-1300 350-450", "350-400 300-350", "JNGEK FNYEU", "N> E> J-N F-N G-N Y-E K-E U-E"},
     Strip, "open N E boss J K meeting G break Y files F copy U"},
    {{"partners", "400-500 400-500 400-500 400-500 400-500 400-500 400-500 400-500", "300-350 150 200-250", "ABCDEMMF hhhhhhhh UUWIIIVV",
      "I=H A-H B-H C-H D-H E-H F-H M-H U-H V-H W-H I>"}, Strip, "boss A B C D E F meeting M passage H copy U files W front I files V"},
    {{"studio", "1200-1600 400-500 500-600 1000-1300", "350-400 300-350", "NGJE NGYE", "N> E> G-N J-E Y-E"},
     Strip, "open N E boss J meeting G break Y"},
    {{"training", "1000-1300 700-900 900-1200 400-500 400-500", "350-400 300-350", "ABNJG ABNFU", "A> B> N> J-N F-N G-J U-F"},
     Strip, "classroom A B open N boss J meeting G files F copy U"},
    {{"suite", "550-650 350-450", "300-350 350-400", "NJ NG", "N> J-N G-N"}, Middle, "open N boss J meeting G"},
    {{"agency", "350-400 600-650", "350-400 300-350", "GN IN", "I> I-N G-N"}, Middle, "open N meeting G front I"},
    {{"corner_office", "350-450 800-1000", "300-350 350-400", "JN GN", "N> J-N G-N"}, Corner, "open N boss J meeting G"},
    {{"corner_lab", "400-500 400-500 400-450", "350-400 300-350", "GNN VNN", "N> G-N V-N"}, Corner, "open N meeting G servers V"},
    {{"flank_office", "500-600 300-400", "450-600 400-450", "NG NY", "N> G-N Y-N"}, Flank, "open N meeting G break Y"},
    {{"flank_bosses", "450 450", "400-450 150 300-450", "AB hh UI", "A-H B-H U-H I=H I>"}, Flank, "boss A B passage H copy U front I"},
    {{"flank_data", "500-600 300-400", "450-600 400-450", "NU NV", "N> V-N U-N"}, Flank, "open N servers V copy U"},
};
constexpr UnitPlan canteens[] = {
    {{"canteen", "1500-2000 500-700 1000-1400", "650-750", "CKY", "C> K-C Y> K>"}, Strip, "cafeteria C kitchen K break Y"},
};
// ---- Government ----
constexpr UnitPlan bureaus[] = {
    {{"hearing", "350-450 1200-1500 350-450 1000-1300 350-400", "350-400 300-350", "JAGNB FAUNB", "A> N> J-A F-A G-N U-N B-N"},
     Strip, "boss J B hearing A meeting G files F copy U open N"},
    {{"departments", "400-500 400-500 400-500 400-500 400-500 400-500 400-500 400-500", "300-350 150 200-250", "ABCDEFGJ hhhhhhhh LLWIIIMM",
      "I=H A-H B-H C-H D-H E-H F-H G-H J-H L-H M-H W-H I>"}, Strip, "duo A B C D E F G boss J passage H files L M copy W front I"},
    {{"archive", "1000-1500 1000-1300 1000-1500", "650-750", "ABN", "A> B> N>"}, Strip, "files A B open N"},
    {{"registry", "1400-1900 400-500 1000-1400", "350-400 300-350", "TJN TUN", "T> N> J-N U-N"}, Strip, "tellers T boss J copy U open N"},
    {{"holding", "300-350 300-350 300-350 300-350 300-350 300-350 350-450 1000-1300", "300-350 150 200-250", "ABCDEFGN hhhhhhhN SSSIIIIN",
      "I=H A-H B-H C-H D-H E-H F-H G-H S-H I> N>"}, Strip, "cell A B C D E F boss G passage H security S front I open N"},
    {{"suite", "550-650 350-450", "300-350 350-400", "NJ NG", "N> J-N G-N"}, Middle, "open N boss J meeting G"},
    {{"corner_office", "350-450 800-1000", "300-350 350-400", "JN GN", "N> J-N G-N"}, Corner, "open N boss J meeting G"},
    {{"flank_duo", "450 450", "400-450 150 300-450", "AB hh UI", "A-H B-H U-H I=H I>"}, Flank, "duo A B passage H files U front I"},
    {{"flank_office", "500-600 300-400", "450-600 400-450", "NG NY", "N> G-N Y-N"}, Flank, "open N meeting G break Y"},
    {{"flank_clinic", "350-400 500-550", "450-600 400-450", "JF CF", "F> C-F J-F"}, Flank, "firstaid F copy C boss J"},
};
// ---- Street level ----
constexpr UnitPlan homeLobbies[] = {
    {{"lobby", "1000-1300 1200-1700 350-450 600-800", "650-750", "PLMO", "L{ L] M-L O-M P> O<"}, Strip, "party P lobby L mail M open O"},
    {{"lobby_shop", "900-1200 350-450 1300-1700 600-900", "650-750", "SMLO", "L{ L] M-L O-L S<"}, Strip, "shop S mail M lobby L open O"},
};
constexpr UnitPlan workLobbies[] = {
    {{"lobby_cafe", "900-1200 1400-1900 900-1200", "650-750", "CLS", "L{ L] C< C-L S<"}, Strip, "cafeteria C lobby L shop S"},
    {{"lobby_bank", "1100-1400 1400-1800 700-900", "650-750", "TLO", "L{ L] T< T-L O-L"}, Strip, "tellers T lobby L open O"},
};
constexpr UnitPlan stateLobbies[] = {
    {{"lobby_service", "1200-1500 1300-1600 700-900", "650-750", "TLS", "L{ L] T-L T> S-L"}, Strip, "tellers T lobby L security S"},
};
constexpr UnitPlan groundOffices[] = { // Behind the lobby, on the north side.
    {{"back_rooms", "1000-1400 450-550 450-550 400-500 1000-1400", "650-750", "MOSGF", "M> O> S> G> F>"}, Strip,
     "mail M security O storage S files G firstaid F"},
    {{"back_canteen", "1300-1700 450-600 450-700 1000-1300", "650-750", "CKSM", "C> K-C S> M>"}, Strip, "cafeteria C kitchen K storage S mail M"},
};
// ---- Inside the core ----
constexpr UnitPlan restrooms[] = {
    {{"restrooms", "300 300 200", "300", "MWJ", "M> W> J>"}, Service, "men M women W janitor J"},
};
constexpr UnitPlan homeServices[] = {
    {{"services", "250-350 200-300 200-300", "300", "WEJ", "W> E> J>"}, Service, "waste W electrical E janitor J"},
};
// ---- Under the garages, and half way up ----
constexpr UnitPlan technicalNorth[] = {
    {{"power", "1200-1600 1000-1300 1000-1400", "650-750", "EGM", "E> G> M> E-G"}, Strip, "substation E generators G maintenance M"},
};
constexpr UnitPlan technicalSouth[] = {
    {{"water", "1200-1600 900-1300 1000-1400", "650-750", "PSW", "P> S> W>"}, Strip, "pumps P storage S maintenance W"},
};
constexpr UnitPlan technicalFlank[] = {
    {{"stores", "900", "450-500 400-550", "S W", "W> S-W"}, Flank, "storage S W"},
};
constexpr UnitPlan machineRooms[] = {
    {{"machines", "1500-1900 1500-1900", "650-750", "AB", "A> B> A-B"}, Strip, "machines A B"},
};
