// Room in Clothes (0.35.0): the Body Shapes' sliders once more, for the clothes' own bones alone. The skin never moves by these. Only arithmetic here,
// so that it can be tried outside the game. Space: the skeleton at rest, metres: x to the left, y back, z up, the pelvis at 0; the left side, the right
// being its mirror image.
namespace room {
enum Way { AWAY, SIDE, BACK, AHEAD, UP, DOWN, PUFF, SWELL };  // out from the middle of what the bone hangs on; ..; PUFF: ahead and away from the place; SWELL: away from it all round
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
    // (0.73.23) Lower Sternum: the clothes over the lower sternum, where the chest meets the top of the belly (a hoodie's GM_*_C_Spine3_CF/LF/RF, a little of
    // Spine1's), straight ahead. (0.73.24) Kept apart from the other rows (Shp::Rs) and turned into the parent's own units in the pose; while Cloth Follows
    // Belly is above 0 the GM_*_C_Spine3_CF/LF/RF bones take this room alone into the game's copies too (cloth.inc), so their simulated cloth goes along.
    {"clothes.sternum_low", AHEAD, 0.03f, {0.f, -0.13f, 0.14f}, {0.10f, 0.08f, 0.065f}, 0, nullptr}};
#undef CHEST
#undef HIP
#undef CHEEK
#undef CHEEK_UP
#undef CHEEK_LOW
#undef NOWHERE
#undef CHEST_UP
#undef CHEST_LOW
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
inline bool partRow(int i) {
    static const std::array<bool, kN> is = [] {
        std::array<bool, kN> b{};
        static const char* const kPre[] = {"shape.breast_upper_", "shape.breast_bottom_", "shape.left_upper_", "shape.left_bottom_", "shape.right_upper_", "shape.right_bottom_"};
        for (int j = 0; j < kN; ++j)
            for (const char* pre : kPre) b[size_t(j)] = b[size_t(j)] || !strncmp(kRows[j].key, pre, strlen(pre));
        return b;
    }();
    return i >= 0 && i < kN && is[size_t(i)];
}
// Where a clothes' bone goes. name: lower case; p: its place at rest; out: straight out of what it hangs on, there; o: the way, metres.
bool move(const char* name, const float* p, const float* out, const Vals& v, float* o) {
    o[0] = o[1] = o[2] = 0;
    float o2[3] = {};  // (0.73.28) the breasts' upper and bottom rows, apart
    const bool limb = strstr(name, "upperarm") || strstr(name, "elbow") || strstr(name, "forearm") || strstr(name, "wrist") || strstr(name, "hand") || strstr(name, "knee") ||
                      strstr(name, "calf") || strstr(name, "ankle") || strstr(name, "thigh02");
    const bool middle = std::fabs(p[0]) < 0.02f;
    const float m = p[0] < 0 ? -1.f : 1.f, q[3] = {std::fabs(p[0]), p[1], p[2]};
    for (int i = 0; i < kN; ++i) {
        const Row& r = kRows[i];
        if (v[size_t(i)] == 0 || r.much == 0) continue;  // (much 0: Butt Tip, whose value is something else)
        float w = 0;
        if (r.limbs) w = limbShare(r.limbs, name);
        else if (!limb) {
            float e = 0;
            for (int a = 0; a < 3; ++a) { const float d = (q[a] - r.at[a]) / r.r[a]; e += d * d; }
            w = std::exp(-e);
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
}  // namespace room
