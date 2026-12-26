// Room in Clothes (0.35.0): the Body Shapes' sliders once more, for the clothes' own bones alone. The skin never moves by these. Only arithmetic here,
// so that it can be tried outside the game. Space: the skeleton at rest, metres: x to the left, y back, z up, the pelvis at 0; the left side, the right
// being its mirror image.
namespace room {
enum Way { AWAY, SIDE, BACK, AHEAD, UP, DOWN, PUFF, SWELL, ARC, DOWNOUT };  // out from the middle of what the bone hangs on; ..; PUFF: ahead and away from the place; SWELL: away from it all round; ARC (0.73.39): out from the breast's middle, below it only; DOWNOUT (0.73.44): down and away from the body's middle, half each
struct Row {
    const char* key;   // the slider's, as Body Shapes names it
    Way way;
    float much;        // metres at 100 %
    float at[3], r[3]; // where, and how far around it fades
    int side;          // 0 both, 1 left, -1 right
    const char* limbs; // not null: no place, but the bones with one of these in their names ("a b"; "a:5": half as much)
};
#define CHEST {0.075f, -0.12f, 0.255f}, {0.11f, 0.12f, 0.11f}
#define HIP {0.165f, 0.f, -0.07f}, {0.07f, 0.09f, 0.12f}
#define CHEEK {0.09f, 0.10f, -0.11f}, {0.09f, 0.07f, 0.11f}
#define CHEEK_UP {0.07f, 0.10f, -0.02f}, {0.10f, 0.07f, 0.075f}
#define CHEEK_LOW {0.09f, 0.09f, -0.18f}, {0.09f, 0.07f, 0.075f}
#define NOWHERE {0.f, 0.f, 0.f}, {1.f, 1.f, 1.f}
// (0.73.28) wider up and down and to the sides (0.06 -> 0.09 m high, 0.10 -> 0.12 m wide): Bottom reached a top's lower chest bones at a third or less
#define CHEST_UP {0.075f, -0.12f, 0.295f}, {0.12f, 0.13f, 0.09f}
#define CHEST_LOW {0.075f, -0.12f, 0.215f}, {0.12f, 0.13f, 0.09f}
// (0.73.39) the underside of the breast, where its arc meets the body: Breast Bottom's rows
#define CHEST_UNDER {0.075f, -0.10f, 0.165f}, {0.12f, 0.12f, 0.07f}
const Row kRows[] = {
    {"body.chest_fat", PUFF, 0.03f, CHEST, 0, nullptr},
    {"body.chest_muscle", AWAY, 0.03f, {0.08f, -0.10f, 0.35f}, {0.12f, 0.08f, 0.10f}, 0, nullptr},
    {"body.breast_size", AHEAD, 0.03f, CHEST, 0, nullptr},
    {"body.breast_height", UP, 0.03f, CHEST, 0, nullptr},
    {"body.breast_spacing", SIDE, 0.03f, CHEST, 0, nullptr},
    {"body.breast_round", SWELL, 0.03f, CHEST, 0, nullptr},
    {"body.cleavage", AHEAD, 0.03f, {0.f, -0.14f, 0.27f}, {0.06f, 0.08f, 0.09f}, 0, nullptr},
    {"body.chest_height", UP, 0.03f, {0.08f, -0.10f, 0.32f}, {0.14f, 0.12f, 0.15f}, 0, nullptr},
    {"body.belly_fat", AWAY, 0.03f, {0.05f, -0.10f, 0.03f}, {0.11f, 0.07f, 0.11f}, 0, nullptr},
    {"body.belly_muscle", AWAY, 0.03f, {0.05f, -0.10f, 0.08f}, {0.08f, 0.06f, 0.07f}, 0, nullptr},
    {"body.belly_round", AHEAD, 0.03f, {0.f, -0.11f, 0.02f}, {0.09f, 0.07f, 0.08f}, 0, nullptr},
    {"body.love_handles", AWAY, 0.03f, {0.13f, 0.02f, 0.05f}, {0.06f, 0.09f, 0.08f}, 0, nullptr},
    {"body.love_handles_muscle", AWAY, 0.03f, {0.12f, 0.f, 0.10f}, {0.05f, 0.07f, 0.07f}, 0, nullptr},
    {"body.hip_fat", AWAY, 0.03f, HIP, 0, nullptr},
    {"body.hip_muscle", AWAY, 0.03f, {0.16f, 0.04f, -0.07f}, {0.06f, 0.06f, 0.08f}, 0, nullptr},
    {"body.hip_width", SIDE, 0.03f, HIP, 0, nullptr},
    {"body.hip_height", UP, 0.03f, HIP, 0, nullptr},
    {"body.butt_fat", AWAY, 0.03f, CHEEK, 0, nullptr},
    {"body.butt_muscle", AWAY, 0.03f, CHEEK_UP, 0, nullptr},
    {"body.butt_size", BACK, 0.03f, CHEEK, 0, nullptr},
    {"shape.butt_up", BACK, 0.03f, CHEEK_UP, 0, nullptr},
    {"shape.butt_side", SIDE, 0.03f, {0.12f, 0.08f, -0.10f}, {0.07f, 0.07f, 0.11f}, 0, nullptr},
    {"shape.butt_low", BACK, 0.03f, CHEEK_LOW, 0, nullptr},
    {"shape.butt_back", BACK, 0.03f, {0.06f, 0.11f, -0.09f}, {0.11f, 0.06f, 0.13f}, 0, nullptr},
    {"shape.butt_up_height", UP, 0.03f, CHEEK_UP, 0, nullptr},
    {"shape.butt_low_height", DOWN, 0.03f, CHEEK_LOW, 0, nullptr},
    // (0.73.7) Butt Tip. (0.73.8) No fixed push any more (much 0: move() leaves it out): it is the strength of Butt Follow for the garment, the
    // cloth behind the butt and the tops of the thighs kept out as far as the skin under it has come (addShape, shapeBones). Kept here for its
    // key: the menu row, rooms.ini and the body files read and write it as before.
    {"clothes.butt_tip", BACK, 0.f, {0.08f, 0.10f, -0.17f}, {0.11f, 0.10f, 0.10f}, 0, nullptr},
    {"shape.hip_round", AWAY, 0.03f, {0.14f, 0.f, 0.03f}, {0.06f, 0.10f, 0.06f}, 0, nullptr},   // above the hip's edge ..
    {"shape.hip_round", AWAY, 0.03f, {0.17f, 0.f, -0.22f}, {0.06f, 0.10f, 0.07f}, 0, nullptr},  // .. and below it
    {"shape.belly_under", AHEAD, 0.03f, {0.f, -0.12f, -0.05f}, {0.11f, 0.07f, 0.07f}, 0, nullptr},  // (0.71.6) the underside: ahead ..
    {"shape.belly_under", DOWN, 0.03f, {0.f, -0.12f, -0.05f}, {0.11f, 0.07f, 0.07f}, 0, nullptr},   // .. and down
    {"shape.belly_under_round", AHEAD, 0.03f, {0.07f, -0.10f, -0.10f}, {0.09f, 0.06f, 0.05f}, 0, nullptr},  // below the belly's edge
    {"body.thigh_fat", AWAY, 0.03f, NOWHERE, 0, "_thigh0 knee:3 thighbutt:5"},
    {"body.thigh_muscle", AWAY, 0.03f, NOWHERE, 0, "_thigh01_cf _thigh02_cf _thigh01_o:5 _thigh02_o:5"},
    {"body.calf_fat", AWAY, 0.03f, NOWHERE, 0, "calf knee:5"},
    {"body.calf_muscle", AWAY, 0.03f, NOWHERE, 0, "calf01"},
    {"body.shoulder_fat", AWAY, 0.03f, NOWHERE, 0, "delt armpit:4 upperarm01:5"},
    {"body.shoulder_muscle", AWAY, 0.03f, NOWHERE, 0, "delt_o delt_f:6 delt_b:6"},
    {"body.upper_arm_fat", AWAY, 0.03f, NOWHERE, 0, "upperarm elbow:5"},
    {"body.upper_arm_muscle", AWAY, 0.03f, NOWHERE, 0, "upperarm02 upperarm01:5"},
    {"body.biceps", AWAY, 0.03f, NOWHERE, 0, "upperarm01_cf upperarm02_cf"},
    {"body.triceps", AWAY, 0.03f, NOWHERE, 0, "upperarm01_cb upperarm02_cb"},
    {"body.forearm_fat", AWAY, 0.03f, NOWHERE, 0, "forearm elbow:5 wrist:5"},
    {"body.forearm_muscle", AWAY, 0.03f, NOWHERE, 0, "forearm01 elbow:3"},
    {"body.back_fat", BACK, 0.03f, {0.06f, 0.055f, 0.24f}, {0.12f, 0.05f, 0.17f}, 0, nullptr},
    {"body.back_muscle", BACK, 0.03f, {0.08f, 0.055f, 0.33f}, {0.10f, 0.05f, 0.09f}, 0, nullptr},
    {"body.neck_fat", AWAY, 0.03f, NOWHERE, 0, "neck _trap:5"},
    {"body.neck_muscle", AWAY, 0.03f, NOWHERE, 0, "_trap neck:3"},
    {"shape.left_fat", PUFF, 0.03f, CHEST, 1, nullptr}, {"shape.left_size", AHEAD, 0.03f, CHEST, 1, nullptr}, {"shape.left_round", SWELL, 0.03f, CHEST, 1, nullptr},
    {"shape.left_height", UP, 0.03f, CHEST, 1, nullptr}, {"shape.left_spacing", SIDE, 0.03f, CHEST, 1, nullptr},
    {"shape.right_fat", PUFF, 0.03f, CHEST, -1, nullptr}, {"shape.right_size", AHEAD, 0.03f, CHEST, -1, nullptr}, {"shape.right_round", SWELL, 0.03f, CHEST, -1, nullptr},
    {"shape.right_height", UP, 0.03f, CHEST, -1, nullptr}, {"shape.right_spacing", SIDE, 0.03f, CHEST, -1, nullptr},
    // (0.73.21) the upper and the lower part of the breast: Size further ahead, Height up (below 0 the other way), both sides, then each side.
    // (0.73.27) Twice as far: 100 % is about 6 cm (was 3, too little to see).
    {"shape.breast_upper_size", AHEAD, 0.06f, CHEST_UP, 0, nullptr}, {"shape.breast_upper_height", UP, 0.06f, CHEST_UP, 0, nullptr},
    {"shape.breast_bottom_size", AHEAD, 0.06f, CHEST_LOW, 0, nullptr}, {"shape.breast_bottom_height", UP, 0.06f, CHEST_LOW, 0, nullptr},
    {"shape.left_upper_size", AHEAD, 0.06f, CHEST_UP, 1, nullptr}, {"shape.left_upper_height", UP, 0.06f, CHEST_UP, 1, nullptr},
    {"shape.left_bottom_size", AHEAD, 0.06f, CHEST_LOW, 1, nullptr}, {"shape.left_bottom_height", UP, 0.06f, CHEST_LOW, 1, nullptr},
    {"shape.right_upper_size", AHEAD, 0.06f, CHEST_UP, -1, nullptr}, {"shape.right_upper_height", UP, 0.06f, CHEST_UP, -1, nullptr},
    {"shape.right_bottom_size", AHEAD, 0.06f, CHEST_LOW, -1, nullptr}, {"shape.right_bottom_height", UP, 0.06f, CHEST_LOW, -1, nullptr},
    // (0.73.39) Breast Bottom: the cloth along the underside's arc out from the breast's middle (Size) or up and down (Height); never straight ahead
    {"shape.breast_under_size", ARC, 0.06f, CHEST_UNDER, 0, nullptr}, {"shape.breast_under_height", UP, 0.06f, CHEST_UNDER, 0, nullptr},
    {"shape.left_under_size", ARC, 0.06f, CHEST_UNDER, 1, nullptr}, {"shape.left_under_height", UP, 0.06f, CHEST_UNDER, 1, nullptr},
    {"shape.right_under_size", ARC, 0.06f, CHEST_UNDER, -1, nullptr}, {"shape.right_under_height", UP, 0.06f, CHEST_UNDER, -1, nullptr},
    // (0.73.23) Lower Sternum: the clothes over the lower sternum, where the chest meets the top of the belly (a hoodie's GM_*_C_Spine3_CF/LF/RF, a little of
    // Spine1's), straight ahead. (0.73.24) Kept apart from the other rows (Shp::Rs) and turned into the parent's own units in the pose; while Cloth Follows
    // Belly is above 0 the GM_*_C_Spine3_CF/LF/RF bones take this room alone into the game's copies too (cloth.inc), so their simulated cloth goes along.
    {"clothes.sternum_low", AHEAD, 0.03f, {0.f, -0.13f, 0.14f}, {0.10f, 0.08f, 0.065f}, 0, nullptr},
    // (0.73.35) Chest Reach: no move of its own (much 0: move() leaves it out as a row). Its value widens where the breast rows above reach for
    // the garment (reach() below): an open top's panel hangs on one bone at the breast's front (GM_*_C_Spine4_LF/RF) and those around it, and
    // the rows' fall-off from their one point gave the bones above, below and at the side a third to a half, so Height moved only the front.
    {"clothes.chest_reach", AHEAD, 0.f, {0.f, 0.f, 0.f}, {1.f, 1.f, 1.f}, 0, nullptr},
    // (0.73.39) for a body under the clothes at all times: the clothes' own bones there, out (or up) for the skin that comes through
    {"clothes.thigh_inner", AWAY, 0.03f, NOWHERE, 0, "thigh01_i thigh02_i:7"}, {"clothes.thigh_outer", AWAY, 0.03f, NOWHERE, 0, "thigh01_o thigh02_o:7"},
    {"clothes.pelvis_size", AWAY, 0.03f, NOWHERE, 0, "_pelvis_"}, {"clothes.pelvis_height", UP, 0.03f, NOWHERE, 0, "_pelvis_"},
    // (0.73.44) Armpit Fix: down and away from the body's middle (DOWNOUT); was AWAY, straight out of what it hangs on (the user: "It should move down and outwards")
    {"clothes.armpit", DOWNOUT, 0.03f, NOWHERE, 0, "armpit delt_b:4"}, {"clothes.shoulder", AWAY, 0.03f, NOWHERE, 0, "delt_ _trap:5"},
    // (0.73.47) Waistband Back: the clothes at the back of the waist straight back, away from the body (the user: "One to push the waistband
    // backwards"). By the place, so trousers' own bones there (GM_L01_C_Spine0_CB/LB/RB on low-rise ones, Spine1's on high-waisted ones; the
    // tops of the butt's Pelvis_CB a sixth or so) and tight bottoms' own vertices both go: the middle of the back at the top of the hips,
    // fading out towards the sides (the hip's side a twentieth), up the back and down onto the butt; nothing at the front.
    {"clothes.waist_back", BACK, 0.03f, {0.f, 0.08f, 0.06f}, {0.13f, 0.06f, 0.09f}, 0, nullptr},
    // (0.73.35) The feet, as Body Shapes' Feet rows, for the shoes alone: no move here either (much 0); addShape() scales the shoe bones every
    // character has (mh_*_foot, _toe, _midtoe, _hitoe: a boot's or a heel's whole foot, a flat shoe's toes), which no skin and no sock hangs on.
    // A shoe has no bones of its own, so it is never a garment under For: these are read from the general values (All other clothes).
    {"feet.size", AWAY, 0.f, {0.f, 0.f, 0.f}, {1.f, 1.f, 1.f}, 0, nullptr}, {"feet.length", AWAY, 0.f, {0.f, 0.f, 0.f}, {1.f, 1.f, 1.f}, 0, nullptr},
    {"feet.width", AWAY, 0.f, {0.f, 0.f, 0.f}, {1.f, 1.f, 1.f}, 0, nullptr}, {"feet.height", AWAY, 0.f, {0.f, 0.f, 0.f}, {1.f, 1.f, 1.f}, 0, nullptr},
    {"feet.toes", AWAY, 0.f, {0.f, 0.f, 0.f}, {1.f, 1.f, 1.f}, 0, nullptr}};
#undef CHEST
#undef HIP
#undef CHEEK
#undef CHEEK_UP
#undef CHEEK_LOW
#undef NOWHERE
#undef CHEST_UP
#undef CHEST_LOW
#undef CHEST_UNDER
constexpr int kN = int(sizeof kRows / sizeof kRows[0]);
constexpr float kMost = 0.12f;           // metres a bone goes at most, all sliders together
// (0.73.28) The breasts' upper and bottom rows (both sides' and each side's) have room of their own on top of that, up to kPartsMost: a garment
// the other chest rows already take to kMost (a dress's chest asked 26 cm) showed nothing of them. With those rows at 0 nothing changes.
constexpr float kPartsMost = 0.08f;
using Vals = std::array<float, kN>;      // 1: 100 %
using Each = std::array<Vals, 3>;        // a set for each layer of clothes: top, bottoms, bra (0.38.0)
// (0.73.8) Butt Tip's place in Vals holds Butt Follow's strength (1: 100 %) instead: kUnset, nobody gave one; kLongTop, a top that follows only if it
// is long (bones down to the thighs). roomsFor() makes it the strength itself, but for kLongTop, which addShape() works out.
constexpr float kUnset = -9.f, kLongTop = -8.f;
constexpr const char* kTipKey = "clothes.butt_tip";
inline int tipRow() {
    static const int at = [] { for (int i = 0; i < kN; ++i) if (!strcmp(kRows[i].key, kTipKey)) return i; return -1; }();
    return at;
}
constexpr const char* kSternumKey = "clothes.sternum_low";  // (0.73.23)
inline int sternumRow() {
    static const int at = [] { for (int i = 0; i < kN; ++i) if (!strcmp(kRows[i].key, kSternumKey)) return i; return -1; }();
    return at;
}
// How much of a limb's slider a bone gets, by its name (lower case).
float limbShare(const char* limbs, const char* name) {
    float best = 0;
    for (const char* p = limbs; *p;) {
        char w[24];
        int n = 0;
        while (*p && *p != ' ' && *p != ':') { if (n < 23) w[n++] = *p; ++p; }
        w[n] = 0;
        float much = 1.f;
        if (*p == ':') much = float(p[1] - '0') * 0.1f, p += 2;
        while (*p == ' ') ++p;
        if (strstr(name, w)) best = std::max(best, much);
    }
    return best;
}
constexpr const char* kReachKey = "clothes.chest_reach";  // (0.73.35)
inline int reachRow() {
    static const int at = [] { for (int i = 0; i < kN; ++i) if (!strcmp(kRows[i].key, kReachKey)) return i; return -1; }();
    return at;
}
// (0.73.35) The shoes' feet rows in Vals, in Body Shapes' order (size, length, width, height, toes; Ankle has no shoe bone of its own): -1 none
constexpr const char* kFeetKeys[5] = {"feet.size", "feet.length", "feet.width", "feet.height", "feet.toes"};
inline int feetRow(int j) {
    static const std::array<int, 5> at = [] {
        std::array<int, 5> a{-1, -1, -1, -1, -1};
        for (int f = 0; f < 5; ++f) for (int i = 0; i < kN; ++i) if (!strcmp(kRows[i].key, kFeetKeys[f])) a[size_t(f)] = i;
        return a;
    }();
    return j >= 0 && j < 5 ? at[size_t(j)] : -1;
}
// (0.73.35) The breast's rows, the ones Chest Reach widens: Chest Fat, the Breast rows, each side's, and the upper and bottom parts'.
inline bool chestRow(int i) {
    static const std::array<bool, kN> is = [] {
        std::array<bool, kN> b{};
        static const char* const kPre[] = {"body.chest_fat", "body.breast_", "shape.left_", "shape.right_", "shape.breast_"};
        for (int j = 0; j < kN; ++j)
            for (const char* pre : kPre) b[size_t(j)] = b[size_t(j)] || !strncmp(kRows[j].key, pre, strlen(pre));
        return b;
    }();
    return i >= 0 && i < kN && is[size_t(i)];
}
inline bool partRow(int i);
// (0.73.35) How much of a breast row a bone at q (|x|, y, z) gets with Chest Reach at s (1: 100 %; 0: exactly as before, exp(-e)). Every bone over
// the breast takes it whole: around the row's point the distance only starts beyond a reach of 7 cm to the sides, 9 cm up and down, from the
// front back to 12 cm behind the point (the side panel and the armpit; past 100 % a little more); then it fades as before to the sides and
// ahead, and faster up, down and behind, so the collar, the belly and the back stay where they are. The upper and bottom parts' rows keep their
// own fall-off towards the breast's middle (kBreastZ), which is what splits them, and reach 6 cm further only on their outer edge (the top of
// the breast for Upper, its underside for Bottom).
constexpr float kBreastZ = 0.255f;  // CHEST's height: the upper part's row lies above it, the bottom part's below
inline float reach(const Row& r, bool part, const float* q, float s) {
    if (!(s > 0)) {
        float e = 0;
        for (int a = 0; a < 3; ++a) { const float d = (q[a] - r.at[a]) / r.r[a]; e += d * d; }
        return std::exp(-e);
    }
    s = std::min(s, 2.f);
    const float in = std::min(s, 1.f), more = std::max(0.f, s - 1.f);
    const float dx = std::max(0.f, std::fabs(q[0] - r.at[0]) - 0.07f * in - 0.02f * more) / r.r[0];
    const float y = q[1] - r.at[1], behind = 0.12f * in + 0.03f * more;
    const float dy = y > 0 ? std::max(0.f, y - behind) / (r.r[1] / (1.f + 2.f * s)) : std::max(0.f, -y - 0.10f * s) / r.r[1];
    const bool outer = r.at[2] > kBreastZ ? q[2] > r.at[2] : q[2] < r.at[2];
    const float dz = part && !outer ? (q[2] - r.at[2]) / r.r[2]
                     : std::max(0.f, std::fabs(q[2] - r.at[2]) - (part ? 0.06f * in + 0.02f * more : 0.09f * in + 0.03f * more)) / (r.r[2] / (1.f + s));
    return std::exp(-(dx * dx + dy * dy + dz * dz));
}
inline bool partRow(int i) {
    static const std::array<bool, kN> is = [] {
        std::array<bool, kN> b{};
        static const char* const kPre[] = {"shape.breast_upper_", "shape.breast_bottom_", "shape.left_upper_", "shape.left_bottom_", "shape.right_upper_", "shape.right_bottom_",
                                           "shape.breast_under_", "shape.left_under_", "shape.right_under_"};  // (0.73.39: and the underside's)
        for (int j = 0; j < kN; ++j)
            for (const char* pre : kPre) b[size_t(j)] = b[size_t(j)] || !strncmp(kRows[j].key, pre, strlen(pre));
        return b;
    }();
    return i >= 0 && i < kN && is[size_t(i)];
}
// Where a clothes' bone goes. name: lower case; p: its place at rest; out: straight out of what it hangs on, there; o: the way, metres.
// (0.73.43) What of the name the rows go by (a limb or not, the top of the upper arm, each limb row's share) comes through limb, upper and
// share(i): worked out from the name here, or once for a name by named() (tight.inc moves thousands of vertices by a few names).
// only, n: the rows to go through (those set), in order; null: all of them (the rows not set add nothing either way)
template <class Share>
bool moveBy(bool limb, bool upper, Share share, const float* p, const float* out, const Vals& v, float* o, const int* only = nullptr, int n = 0) {
    o[0] = o[1] = o[2] = 0;
    float o2[3] = {};  // (0.73.28) the breasts' upper and bottom rows, apart
    const bool middle = std::fabs(p[0]) < 0.02f;
    const float m = p[0] < 0 ? -1.f : 1.f, q[3] = {std::fabs(p[0]), p[1], p[2]};
    // (0.73.35) Chest Reach for this garment (0: none, the rows as they always were). With it the top of the upper arm's front (UpperArm01_*),
    // which carries an open top's cloth at the breast's outer side, takes the breast rows at half; other limbs still never do.
    const int rr = reachRow();
    const float s = rr >= 0 && std::isfinite(v[size_t(rr)]) ? std::max(0.f, std::min(2.f, v[size_t(rr)])) : 0.f;
    const bool armTop = s > 0 && upper;
    for (int k = 0, end = only ? n : kN; k < end; ++k) {
        const int i = only ? only[k] : k;
        const Row& r = kRows[i];
        if (v[size_t(i)] == 0 || r.much == 0) continue;  // (much 0: Butt Tip, Chest Reach and the feet, whose values are something else)
        float w = 0;
        const bool chest = chestRow(i);
        if (r.limbs) w = share(i);
        else if (!limb || (armTop && chest)) {
            w = chest ? reach(r, partRow(i), q, s) : reach(r, false, q, 0.f);
            if (limb) w *= 0.5f;
            if (w < 0.03f) continue;
            if (r.side) w *= middle ? 0.5f : r.side * m > 0 ? 1.f : 0.f;
        }
        if (w <= 0) continue;
        w *= r.much * v[size_t(i)];
        float go[3] = {}, *acc = partRow(i) ? o2 : o;
        switch (r.way) {
            case AWAY: for (int a = 0; a < 3; ++a) acc[a] += out[a] * w; continue;
            case SIDE: go[0] = middle ? 0.f : 1.f; break;
            case BACK: go[1] = 1; break;
            case AHEAD: go[1] = -1; break;
            case UP: go[2] = 1; break;
            case DOWN: go[2] = -1; break;
            case DOWNOUT: go[0] = middle ? 0.f : 0.7071f, go[2] = -0.7071f; break;
            case ARC: {  // (0.73.39) out from the breast's middle (a little behind its front), as much as the bone lies below it: the arc, not the tip
                const float d[3] = {q[0] - r.at[0], q[1] - (-0.07f), q[2] - kBreastZ};
                const float l = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
                if (!(l > 1e-3f)) break;
                const float below = std::max(0.f, -d[2] / l);
                for (int a = 0; a < 3; ++a) go[a] = d[a] / l * below;
                if (middle) go[0] = 0;
                break;
            }
            default: {  // the breast's base lies behind the clothes' bones: from there
                const float d[3] = {q[0] - r.at[0], -0.05f, q[2] - r.at[2]};
                const float f[3] = {r.way == SWELL ? 1.2f : 0.5f, r.way == SWELL ? 0.6f : 1.f, r.way == SWELL ? 1.2f : 0.4f};
                float l = 0;
                for (int a = 0; a < 3; ++a) go[a] = d[a] * f[a] / 0.05f, l += go[a] * go[a];
                l = std::sqrt(l);
                if (l > 1.3f) for (float& g : go) g *= 1.3f / l;
                if (middle) go[0] = 0;
            }
        }
        acc[0] += go[0] * m * w, acc[1] += go[1] * w, acc[2] += go[2] * w;
    }
    const float l = std::sqrt(o[0] * o[0] + o[1] * o[1] + o[2] * o[2]), l2 = std::sqrt(o2[0] * o2[0] + o2[1] * o2[1] + o2[2] * o2[2]);
    if (l > kMost) for (int a = 0; a < 3; ++a) o[a] *= kMost / l;
    if (l2 > kPartsMost) for (int a = 0; a < 3; ++a) o2[a] *= kPartsMost / l2;
    if (l2 > 1e-5f) for (int a = 0; a < 3; ++a) o[a] += o2[a];
    const float lt = std::sqrt(o[0] * o[0] + o[1] * o[1] + o[2] * o[2]);
    return std::isfinite(lt) && lt > 1e-5f;
}
inline bool limbName(const char* name) {
    return strstr(name, "upperarm") || strstr(name, "elbow") || strstr(name, "forearm") || strstr(name, "wrist") || strstr(name, "hand") || strstr(name, "knee") ||
           strstr(name, "calf") || strstr(name, "ankle") || strstr(name, "thigh02");
}
bool move(const char* name, const float* p, const float* out, const Vals& v, float* o) {
    return moveBy(limbName(name), strstr(name, "upperarm01") != nullptr, [&](int i) { return limbShare(kRows[i].limbs, name); }, p, out, v, o);
}
struct Named { bool limb = false, upper = false; std::array<float, kN> share{}; };
inline Named named(const char* name) {
    Named n;
    n.limb = limbName(name), n.upper = strstr(name, "upperarm01") != nullptr;
    for (int i = 0; i < kN; ++i) if (kRows[i].limbs) n.share[size_t(i)] = limbShare(kRows[i].limbs, name);
    return n;
}
inline bool move(const Named& n, const float* p, const float* out, const Vals& v, float* o, const int* only = nullptr, int nOnly = 0) {
    return moveBy(n.limb, n.upper, [&](int i) { return n.share[size_t(i)]; }, p, out, v, o, only, nOnly);
}
}  // namespace room
