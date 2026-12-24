#pragma once
// Floor plans of the generated houses (src/housegen.cpp). Each one is a small drawing: columns and rows with a
// range of sizes, and a letter per cell. The generator picks the sizes, mirrors the drawing and turns it, so one
// plan gives many houses.
//
// The proportions follow what a survey of small town houses, in Project Zomboid and in real plans, shows again
// and again: outlines with notches instead of plain rectangles, the living room as the hub every room opens on,
// the kitchen in a corner and open to it, bathrooms of 2 x 3 m wedged between bedrooms, walk-in closets, and
// stairs against a wall with a powder room beside them and a hall that turns around the stairwell upstairs.
//
// Letters (the same one in neighbouring cells is one room, of any shape):
//   L living  K kitchen  D dining  H hall  M master bedroom  A C E bedrooms  O office  B Q bathrooms  P powder room
//   W laundry  S X closets  T storage  R workshop  Z landing of the basement stairs  . outside
//   ^ stairs up and v stairs down: 150 x 350 cm. The body goes up towards the back of the house (the first row).
//   % on the ground floor: stairs up with the basement flight under them, entered from the room behind (a door
//     when that room is another one). Without a basement it is ^. The basement draws its v in the same column.
// A small letter is the same room, kept free of furniture: the way through. These ways and the halls are 150 cm
// between wall axes, 135 cm between their faces.
//
// Links: "A-B" a door, "A=B" a framed opening without a leaf, 3 to 5 doors wide, "A*B" one or the other,
// "A>" the front door, "A<" a back door, not always there. Links with a missing room do nothing.
// Rows go from the back to the street and are separated by spaces. Sizes are centimetres in steps of 50.
struct Plan {
    const char *name, *columns, *rows, *ground, *links;
    const char *upper = nullptr, *upperLinks = "";
    // Under the ground floor, on the same grid. Without a basement Z and v become the closet X.
    const char *cellar = nullptr, *cellarLinks = "";
};
constexpr Plan plans[] = {
    // ---- One storey ----
    {"wing", "350-400 100 200 300-350", "200 150 300-350 150-250",
     "KBBA KllA LLMM LL..", "K=L B-L A-L M-L L> K<"},
    {"ranch", "400-500 200-250 300-400", "300-400 150 350-400",
     "KBA lll LLM", "K=L B-L A-L M-L L> K<"},
    {"closet", "300-350 200 150 350-400", "200 150 150 350-400 150-250",
     "ABSM ABMM llll LLLK LL..", "K*L A-L B-L M-L S-M L> K<"},
    {"family", "350-400 350 200 300-350", "350-400 150 350-400",
     "KDBA llll LLMM", "K=D D=L K-L B-L A-L M-L L> K<"},
    {"trailer", "300-350 300 350-400 300-350", "200 200-250",
     "MBLK MlLK", "K=L B-L M-L L> K<"},
    {"narrow", "350-400 200-250 200", "350-400 150 150 200 200",
     "KMM llB ALB ALL .LL", "K=L M-L B-L A-L L> K<"},
    {"long", "350-450 200-250 200 150-200 300-350", "300-350 150 350",
     "KWAAC lllll LLBMM", "K=L W-K A-L C-L B-L M-L L> K<"},
    {"split", "300-350 200 350-400 300-350", "100 300 150 350-400",
     "..DK ABDK llll MMLL", "K=D D=L A-L B-L M-L L> K<"},
    {"cottage", "350 200 350-400", "250 150 300-350",
     "MBK MlK LLL", "K*L M-L B-L L> K<"},
    {"hub", "300-350 400-450 200 200", "350-400 150 200 200-250",
     "AKMM llLB .LLB .LLL", "K=L A-L M-L B-L L> K<"},
    {"zigzag", "300-350 350-400 300-350", "300 150 200 200-250",
     "AKM llM LLB .LL", "K=L A-L M-L B-L L> K<"},
    {"foyer", "400-450 150 200 300-350", "350-400 150 350-400",
     "KKBA Lhhh LHMM", "K*L L=H K-H B-H A-H M-H H> K<"},
    {"three", "400-450 300-350 200 350-400", "300-350 150 300 150",
     "KABC llll LLMM LLSQ", "K=L A-L B-L C-L M-L Q-M S-M L> K<"},
    {"porch", "300-350 200 150 350-400", "300-350 150 350-400 200",
     "ABKK llll MMLL ..LL", "K=L A-L B-L M-L L> K<"},
    {"pantry", "350-450 150 200 150 200-250", "150 200 150 350-400",
     "KZBAA KvBAA Kvlll LLLMM", "K=L Z-K X-K B-L A-L M-L L> K<", nullptr, "",
     "WWTT. WvTT. WvTT. RRRR.", "R-W R-T"},
    {"stairway", "400-500 150 200 300-350", "350-400 150 350 150-250",
     "KKBA llll LvMM LL..", "K=L X-L B-L A-L M-L L> K<", nullptr, "",
     ".... TTTT RvTT RR..", "R-T"},
    // ---- Two storeys ----
    {"townhouse", "350-400 200 150 150", "350 150 150 200 300-350",
     "DKKK DKKK LP%S LP%S LLLL", "K=D D=L S-L P-L L> K<",
     "ABCC hhhh QM^S QM^S MMMM", "A-H B-H C-H M-H Q-M S-H",
     "..WW ..WW TTvW TTvW RRRR", "R-T R-W"},
    {"colonial", "150 150 200 200 200-250", "350 150 50 300 150",
     "KKKDD ShPDD ^hPLL ^hLLL HhLLL", "K=D D=L H=L K-H P-H S-H H> K<",
     "CCBAA hhhhh ^hMMQ ^hMMQ hhMMM", "A-H B-H C-H M-H Q-M"},
    {"gallery", "350-400 150 150 350-400", "350 150 350 200",
     "KWWD llll L%LO LLLB", "K=L D=L W-K O-L B-L L> K<",
     "CBBA hhhh M^SE MMQQ", "C-H B-H A-H E-H S-H M-H Q-M",
     ".... .... WvRR WWRR", "W-R"},
    {"salon", "150 350 200 400-450", "300-350 150 350 150",
     "KKB. KKKL ^DDL HHHL", "K=D D=L B-K H-D H-L H> K<",
     "AAB. hhh. ^MM. MMM.", "A-H B-H M-H"},
    {"center", "400-450 150 150 200 200", "350-400 150 350 150",
     "LKKKB LShKK L^hDD LHhDD", "K=L D=K D*H L-H S-H B-K K-H H> K<",
     "ABBCC hhhhh M^hEE MhhEE", "A-H B-H C-H M-H E-H"},
    {"suite", "350-400 200 150 350-400", "300-350 150 350 150-200",
     "KKKM lllM BL^. LLL.", "K=L M-L B-L L> K<",
     "CAA. hhh. BM^. MMM.", "C-H A-H M-H B-H"},
    {"square", "350-400 150 200 200", "300 150 350 200",
     "KKDD KKDD L^PW LLLL", "K=D K=L P-L W-L L> K<",
     "AABB hhhh M^CC MMCC", "A-H B-H M-H C-H"},
    {"terrace", "350-400 150 150 200", "350-400 150 350 150",
     "LLLL LLLL K^hB KHhh", "K=L K-H B-H L-H H> L<",
     "AACC hhhh M^SB M...", "A-H C-H M-H B-H S-H"},
    {"manor", "400-450 150 150 200 300-350", "350 150 350 200",
     "KKDDD lllll L%LBO LLLB.", "K=D K=L D=L B-L O-L L> K<",
     "CCBBA hhhhh M^SEE MMQQ.", "C-H B-H A-H M-H S-H E-H Q-M",
     "..... ..... WvRTT WWRRR", "W-R R-T"},
};
