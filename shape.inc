// The mod's own shape of the butt, the hips and the breasts (0.34.0), on top of the game's controls: how far each bone's skin is moved, turned and
// made larger. Only arithmetic here, so that it can be tried outside the game; binding and posing are in living_large.cpp. Needs hip_rings.inc.
// Space: the skeleton at rest, metres: x to the left, y back, z up, the pelvis at 0. All for the left side; the right is the mirror image.
namespace shape {
// (0.73.21) C_UPS .. C_LOWH, L_UPS .. L_LOWH, R_UPS .. R_LOWH: the upper and the lower part of the breast (its top and bottom bones), size and height.
// Every breast row stays from C_SIZE on (Breast Slider Strength and Chest Shape Under Tops take all of those), and a right row is its left one + (R_FAT - L_FAT).
// (0.73.39) C_UNS, C_UNH and each side's: the underside's arc (Breast Bottom); the rows before them named LOW are shown as Breast Front.
enum Ex { B_UP, B_SIDE, B_LOW, B_BACK, B_UPH, B_LOWH, H_ROUND, BL_UNDER, BL_ROUND, C_SIZE, C_ROUND, C_UPS, C_UPH, C_LOWS, C_LOWH, C_UNS, C_UNH,
          L_FAT, L_SIZE, L_ROUND, L_HEIGHT, L_SPACE, L_UPS, L_UPH, L_LOWS, L_LOWH, L_UNS, L_UNH,
          R_FAT, R_SIZE, R_ROUND, R_HEIGHT, R_SPACE, R_UPS, R_UPH, R_LOWS, R_LOWH, R_UNS, R_UNH, EXS };
struct Row { const char* key; float lo, hi; };
const Row kRows[EXS] = {{"shape.butt_up", -50, 200}, {"shape.butt_side", -50, 200}, {"shape.butt_low", -50, 200}, {"shape.butt_back", -50, 200}, {"shape.butt_up_height", -100, 200}, {"shape.butt_low_height", -100, 200}, {"shape.hip_round", 0, 150},
                        {"shape.belly_under", -50, 200}, {"shape.belly_under_round", 0, 200},
                        {"shape.breast_size", -100, 200}, {"shape.breast_round", -100, 200},  // (not rows of a file: from body.breast_size, body.breast_round)
                        {"shape.breast_upper_size", -100, 300}, {"shape.breast_upper_height", -200, 200}, {"shape.breast_bottom_size", -100, 300}, {"shape.breast_bottom_height", -200, 200},  // (0.73.28: wider)
                        {"shape.breast_under_size", -100, 300}, {"shape.breast_under_height", -200, 200},  // (0.73.39)
                        {"shape.left_fat", -100, 100}, {"shape.left_size", -100, 100}, {"shape.left_round", -100, 100}, {"shape.left_height", -100, 100}, {"shape.left_spacing", -100, 100},
                        {"shape.left_upper_size", -200, 200}, {"shape.left_upper_height", -200, 200}, {"shape.left_bottom_size", -200, 200}, {"shape.left_bottom_height", -200, 200},
                        {"shape.left_under_size", -200, 200}, {"shape.left_under_height", -200, 200},
                        {"shape.right_fat", -100, 100}, {"shape.right_size", -100, 100}, {"shape.right_round", -100, 100}, {"shape.right_height", -100, 100}, {"shape.right_spacing", -100, 100},
                        {"shape.right_upper_size", -200, 200}, {"shape.right_upper_height", -200, 200}, {"shape.right_bottom_size", -200, 200}, {"shape.right_bottom_height", -200, 200},
                        {"shape.right_under_size", -200, 200}, {"shape.right_under_height", -200, 200}};
static_assert(R_FAT - L_FAT == R_UPS - L_UPS && R_LOWH - L_LOWH == R_FAT - L_FAT && R_UNH - L_UNH == R_FAT - L_FAT && C_UPS > C_SIZE, "the breast rows' order");
using Vals = std::array<float, EXS>;  // 1: 100 %
// What a bone does to the skin it carries: larger by S (0: as it is), turned by tilt about x, moved by T, all about its own place.
struct Field { float S[3] = {}, tilt = 0, T[3] = {}; };
int ringBone(const char* name) { for (int i = 0; i < kRingBones; ++i) if (!strcmp(kRingBone[i], name)) return i; return -1; }

// The butt, by the names of hip_rings.inc. Up and Bottom bring that half of the cheek out: it is tilted about the hip joint, and what the tilt
// lowers or raises it by is taken back. Side keeps the inner edge where it is.
Field butt(const char* bone, const Vals& v) {
    Field f;
    const float U = v[B_UP], L = v[B_SIDE], B = v[B_LOW], K = v[B_BACK], H = 0.25f * v[B_UPH], D = 0.25f * v[B_LOWH];  // (H, D: taller from the middle up, and down)
    auto is = [&](const char* n) { return !strcmp(bone, n); };
    if (is("mh_l_butt")) {
        f.S[0] = 0.40f * L, f.S[1] = 0.22f * U + 0.16f * B + 0.42f * K, f.S[2] = 0.06f * (U + B) + H + D;
        f.tilt = std::min(0.45f, std::max(-0.45f, 0.20f * B - 0.25f * U));
        f.T[0] = 0.030f * L, f.T[1] = 0.009f * U + 0.004f * B, f.T[2] = -0.10f * f.tilt + 0.006f * (U - B) + 0.09f * (H - D);
    } else if (is("bm_pelvisrear")) f.S[1] = 0.16f * K, f.T[1] = 0.014f * U + 0.004f * B, f.T[2] = 0.05f * (H - D);
    else if (is("bm_l_rearspine0")) f.T[1] = 0.022f * U, f.T[0] = 0.004f * L, f.T[2] = 0.10f * H;
    else if (is("bm_rearspine1")) f.T[1] = 0.010f * U;
    else if (is("mh_l_hipside")) f.T[0] = 0.012f * L, f.T[1] = 0.004f * L;
    else if (is("mh_l_thigh")) f.T[0] = 0.008f * L, f.T[1] = 0.026f * B + 0.010f * K, f.T[2] = -0.006f * B - 0.07f * D;
    for (float& s : f.S) s = std::min(1.f, std::max(-0.4f, s));
    return f;
}
// (0.71.6) Belly Under: the lower belly fuller and hanging lower, its underside further ahead; the bones of the lower belly by the names of
// hip_rings.inc. Its skin is made larger about each bone, so what lies below the bone goes down further than what lies above it.
Field belly(const char* bone, const Vals& v) {
    Field f;
    const float U = v[BL_UNDER];
    auto is = [&](const char* n) { return !strcmp(bone, n); };
    if (is("bm_stomach_low")) f.S[0] = 0.10f * U, f.S[1] = 0.22f * U, f.S[2] = 0.18f * U, f.T[1] = -0.008f * U, f.T[2] = -0.012f * U;
    else if (is("bm_stomach_l_low")) f.S[0] = 0.12f * U, f.S[1] = 0.18f * U, f.S[2] = 0.15f * U, f.T[0] = 0.004f * U, f.T[1] = -0.006f * U, f.T[2] = -0.010f * U;
    else if (is("bm_stomach")) f.S[1] = 0.05f * U, f.T[1] = -0.002f * U, f.T[2] = -0.004f * U;
    else if (is("bm_pelvisfront")) f.T[1] = -0.003f * U, f.T[2] = -0.004f * U;
    for (float& s : f.S) s = std::min(1.f, std::max(-0.4f, s));
    return f;
}
// What a bone of the rings does: the butt's or the belly's.
Field ring(const char* bone, const Vals& v) { return !strncmp(bone, "bm_stomach", 10) || !strcmp(bone, "bm_pelvisfront") ? belly(bone, v) : butt(bone, v); }
// A breast, side 0 left, 1 right (as a left one). Fat: larger all round, heavier below. Size: fuller, more above. Round (0.36.0): pressed into a
// ball. Nothing of it goes ahead: what Fat and Size bring out to a point is drawn in, and goes up, down and to the sides; the upper and lower
// parts filled, the tip broad and blunt. The rest of it is done on the game's own shape as it is at the time (ballOf, ballSize, ballIn).
enum Part { BASE, TOP, MID, BOT };
// How strong the breasts' sliders are (0.56.0, Breast Slider Strength): 1 as before. Above it they count for more (strong), earlier in the stages
// (soon), roundness takes less of a side's own fat and size away, and the largest sizes run out slowly instead of stopping at once.
std::atomic<float> g_strong{2.f};
float strong() { return g_strong.load(std::memory_order_relaxed); }
float soon(float part) { return part <= 0 || part >= 1 ? part : std::pow(part, 1.f / (1.f + 0.6f * (strong() - 1.f))); }
// fat: the Chest Fat slider, which the game's own body takes; a part of it goes here as well.
void stronger(Vals& v, float part, float fat) {
    const float x = strong(), p = soon(part);
    for (int i = C_SIZE; i < EXS; ++i) v[size_t(i)] *= p * (i == C_ROUND || i == L_ROUND || i == R_ROUND ? 1.f : x);
    v[L_FAT] += 0.5f * (x - 1.f) * fat * p, v[R_FAT] += 0.5f * (x - 1.f) * fat * p;
}
Field breast(int side, Part p, const Vals& v) {
    Field f;
    const int o = side ? R_FAT - L_FAT : 0;
    const float own = std::min(2.5f, std::max(-1.5f, v[L_SIZE + o])), F = std::min(2.5f, std::max(-1.5f, v[L_FAT + o])), Z = std::min(3.f, std::max(-2.f, v[C_SIZE] + own)), more = std::min(1.f, strong() - 1.f), R = v[C_ROUND] + v[L_ROUND + o];
    const float r = std::min(1.f, std::max(0.f, R)), q = std::min(1.5f, R);  // (beyond 150 % nothing is left to press)
    if (p == BASE) {
        f.S[0] = 0.12f * Z + 0.17f * q + 0.12f * F, f.S[1] = (0.05f * Z + 0.15f * own + 0.18f * F) * (1.f - (0.6f - 0.35f * more) * r) - 0.12f * q, f.S[2] = 0.14f * Z + 0.17f * q + 0.10f * F;
        for (int a = 0; a < 3; ++a) f.S[a] = std::max(-0.35f, more <= 0 ? std::min(0.8f, f.S[a]) : f.S[a] <= 0.5f ? f.S[a] : 0.5f + 0.55f * (1.f - std::exp((0.5f - f.S[a]) / 0.55f)));
        f.T[0] = 0.035f * f.S[0] + std::min(0.04f, std::max(-0.03f, 0.018f * v[L_SPACE + o]));
        f.T[2] = 0.006f * Z - 0.010f * F * (1.f - 0.7f * r) + std::min(0.045f, std::max(-0.045f, 0.020f * v[L_HEIGHT + o]));
    } else if (p == TOP) f.T[1] = -0.012f * Z * (1.f - 0.4f * r) - 0.010f * q, f.T[2] = 0.003f * Z + 0.007f * q, f.S[0] = f.S[2] = 0.12f * q;
    else if (p == MID) f.T[1] = 0.008f * q, f.S[0] = f.S[2] = 0.28f * q, f.S[1] = -0.18f * q;
    else f.T[1] = -0.003f * Z - 0.010f * q, f.T[2] = -0.006f * F * (1.f - r) - 0.003f * q, f.S[0] = f.S[2] = 0.10f * q;
    // (0.73.21) Upper and Bottom Size and Height: the top bone (bm_*_top_breast) and the bottom one (bm_*_bot_breast) by themselves, both sides'
    // row and this side's together. Size: that part's skin larger and a little further ahead (the clothes over it take the latter); the bottom
    // one also a little lower, as a fuller lower part sits. Height: that part higher or lower. 0: nothing.
    if (p == TOP || p == BOT) {
        const bool up = p == TOP;
        // (0.73.28) wider: the sum, after Breast Slider Strength, up to 4 for size (was 2.5) and 3 either way for height (was 2)
        const float S = std::min(4.f, std::max(-1.5f, v[up ? C_UPS : C_LOWS] + v[(up ? L_UPS : L_LOWS) + o])), H = std::min(3.f, std::max(-3.f, v[up ? C_UPH : C_LOWH] + v[(up ? L_UPH : L_LOWH) + o]));
        if (S != 0 || H != 0) {  // (0.73.27) about two and a half times as much as 0.73.21's, which was too little to see: larger by 35 % at 100 %, 2.5 cm ahead, 3.5 cm up
            f.S[0] += 0.35f * S, f.S[1] += 0.25f * S, f.S[2] += 0.30f * S;
            for (float& a : f.S) a = std::min(1.6f, std::max(-0.5f, a));
            f.T[1] -= std::min(0.08f, std::max(-0.04f, 0.025f * S));
            f.T[2] += std::min(0.09f, std::max(-0.09f, 0.035f * H)) - (up ? 0.f : 0.007f * std::max(0.f, S));
        }
    }
    // (0.73.39) Breast Bottom: the underside's arc, on the bottom bone, never ahead (Breast Front, the rows above, brings the lower part ahead
    // and makes it pointed). Size: the arc fuller and lower, wider and deeper, its skin taller downwards. Height: where the fold under it sits;
    // above 0 the underside shorter and higher, below 0 taller and lower. 0: nothing.
    if (p == BOT) {
        const float U = std::min(4.f, std::max(-1.5f, v[C_UNS] + v[L_UNS + o])), G = std::min(3.f, std::max(-3.f, v[C_UNH] + v[L_UNH + o]));
        if (U != 0 || G != 0) {
            f.S[0] += 0.18f * U, f.S[1] += 0.12f * U, f.S[2] += 0.32f * U - 0.16f * G;
            for (float& a : f.S) a = std::min(1.6f, std::max(-0.5f, a));
            f.T[2] += std::min(0.04f, std::max(-0.08f, -0.022f * U)) + std::min(0.05f, std::max(-0.05f, 0.020f * G));
            f.T[1] += std::min(0.01f, std::max(0.f, 0.003f * U));  // (a touch back: the fuller arc stays round, not a point)
        }
    }
    return f;
}
// (0.73.44) Breast Upper, Front and Bottom on the skin. The bones those rows are put on above carry next to none of it: the top bone none at all
// (it hangs alone under bm_*_breast) and the bottom one about 6 % of the skin under it, so 200 % looked like 0 on the body (the clothes take
// those bones' moves, and still do). These are the bones the breast's skin does hang on: the full breast (what hangs below it, the tip and the
// bottom bone, goes along), the tip, and the two chest muscles. What each does for 1 of each row (100 % at a strength of 1) was found once, by
// least squares over her skin model (hand_fr1_000_nude_cull) with her own skeleton's places and axes, as near to the asked shape as these bones
// bring it with their sizes and turns kept small. Asked: Upper Size the upper slope 2.5 cm ahead, Upper Height it 3.5 cm up; Front Size the
// lower front 2.5 cm ahead, Front Height it 3.5 cm up; Bottom Size the arc underneath 2.2 cm further out, Bottom Height it 2 cm up. They reach
// about half of that (Bottom Size about a quarter: the skin under the breast hangs mostly on the ribs and the belly, left alone). For the left
// side, as the rest here: the right one is its mirror image. Each bone's sum is held within limits, so a large value runs out, never folds.
enum SkinBone { SB_FULL, SB_TIP, SB_PEC, SB_PECLO, SBS };
inline const char* const kSkinBone[SBS][2] = {{"sec_l_full_breast", "sec_r_full_breast"}, {"sec_l_mid_breast", "sec_r_mid_breast"},
                                              {"bm_l_pectoralis", "bm_r_pectoralis"}, {"bm_l_pectoralislo", "bm_r_pectoralislo"}};
inline constexpr Field kSkinBy[6][SBS] = {  // larger along x, y, z; turned about x (radians); moved (metres), each for 1 of the row
    {{{0.0072f, 0.0497f, 0.0369f}, 0.1380f, {-0.00063f, -0.00531f, 0.00478f}}, {{-0.0393f, -0.0216f, -0.0725f}, 0.0796f, {-0.00077f, -0.00098f, 0.00690f}}, {{-0.0257f, 0.2106f, -0.0617f}, -0.0167f, {-0.00354f, -0.00244f, 0.00332f}}, {{0.1288f, 0.0635f, 0.0112f}, 0.0043f, {-0.00273f, -0.00179f, -0.00793f}}},  // upper size
    {{{-0.0022f, -0.0295f, 0.3898f}, -0.0293f, {-0.00085f, 0.00252f, 0.02069f}}, {{0.0100f, 0.0181f, 0.5490f}, 0.0356f, {0.00049f, 0.00135f, 0.00756f}}, {{-0.0360f, 0.0732f, -0.0094f}, -0.0289f, {0.00117f, -0.00297f, -0.00151f}}, {{0.1585f, -0.0016f, 0.0235f}, -0.0356f, {-0.00083f, -0.00320f, -0.00546f}}},  // upper height
    {{{0.0327f, 0.3205f, 0.0160f}, -0.0588f, {-0.00533f, 0.00166f, -0.00205f}}, {{0.0202f, 0.0535f, 0.2086f}, -0.0591f, {-0.00410f, -0.00793f, -0.00829f}}, {{0.0026f, -0.0926f, 0.1168f}, -0.0304f, {0.00372f, -0.00358f, -0.00566f}}, {{-0.0756f, -0.0097f, 0.0667f}, 0.0073f, {-0.00453f, 0.00526f, 0.00650f}}},  // front size
    {{{-0.0050f, 0.0350f, -0.1759f}, -0.1230f, {0.00027f, 0.00293f, -0.00191f}}, {{-0.0027f, 0.0284f, -0.5857f}, -0.0318f, {-0.00035f, 0.00106f, 0.01564f}}, {{-0.0080f, 0.1134f, -0.2248f}, -0.0223f, {-0.00368f, -0.00323f, 0.01774f}}, {{0.0331f, -0.0273f, -0.0624f}, -0.0301f, {0.00141f, -0.00113f, -0.00820f}}},  // front height
    {{{0.0719f, 0.0004f, 0.1526f}, -0.0492f, {-0.00062f, -0.00308f, -0.00544f}}, {{-0.0312f, -0.0320f, -0.0119f}, -0.0164f, {0.00027f, 0.00300f, 0.00343f}}, {{0.0018f, -0.0340f, -0.0486f}, 0.0111f, {0.00071f, 0.00094f, -0.00027f}}, {{-0.0637f, -0.0206f, -0.0635f}, 0.0041f, {0.00081f, 0.00272f, 0.00405f}}},  // bottom size
    {{{-0.0000f, -0.0066f, -0.2549f}, -0.0031f, {0.00008f, -0.00040f, 0.00780f}}, {{0.0061f, -0.0145f, -0.0142f}, 0.0060f, {0.00098f, 0.00012f, -0.00990f}}, {{-0.0016f, -0.0359f, 0.0866f}, 0.0055f, {0.00096f, 0.00012f, -0.00073f}}, {{0.0669f, 0.0005f, 0.0794f}, 0.0180f, {-0.00221f, -0.00077f, -0.00505f}}}};  // bottom height
// One of those bones, for one side: the six rows (both sides' and this side's together, within the same limits as the rows above) added up.
// Nothing at all with the six at 0.
Field breastSkin(int side, int bone, const Vals& v) {
    Field f;
    if (bone < 0 || bone >= SBS) return f;
    const int o = side ? R_FAT - L_FAT : 0;
    auto sum = [&](int c, int l, float lo, float hi) { return std::min(hi, std::max(lo, v[size_t(c)] + v[size_t(l + o)])); };
    const float u[6] = {sum(C_UPS, L_UPS, -1.5f, 4.f), sum(C_UPH, L_UPH, -3.f, 3.f), sum(C_LOWS, L_LOWS, -1.5f, 4.f), sum(C_LOWH, L_LOWH, -3.f, 3.f), sum(C_UNS, L_UNS, -1.5f, 4.f), sum(C_UNH, L_UNH, -3.f, 3.f)};
    bool any = false;
    for (int r = 0; r < 6; ++r) {
        if (u[r] == 0 || !std::isfinite(u[r])) continue;
        const Field& b = kSkinBy[r][bone];
        for (int a = 0; a < 3; ++a) f.S[a] += u[r] * b.S[a], f.T[a] += u[r] * b.T[a];
        f.tilt += u[r] * b.tilt, any = true;
    }
    if (!any) return Field{};
    for (float& a : f.S) a = std::min(1.2f, std::max(-0.45f, a));
    for (float& a : f.T) a = std::min(0.08f, std::max(-0.08f, a));
    f.tilt = std::min(0.6f, std::max(-0.6f, f.tilt));
    return f;
}
inline Field plus(Field a, const Field& b) {
    for (int i = 0; i < 3; ++i) a.S[i] += b.S[i], a.T[i] += b.T[i];
    a.tilt += b.tilt;
    return a;
}

// The ball, of a breast the game has made longer than wide. How much of it, 0-1: both roundness sliders.
float ballOf(int side, const Vals& v) { return 0.85f * std::min(1.f, std::max(0.f, v[C_ROUND] + v[L_ROUND + (side ? R_FAT - L_FAT : 0)])); }
// The sizes (along its own axes) brought near one another, with as much in it as before: by how much each is multiplied.
void ballSize(const float* s, float ball, float* by) {
    by[0] = by[1] = by[2] = 1.f;
    if (ball <= 0 || !(s[0] > 0.2f && s[1] > 0.2f && s[2] > 0.2f)) return;
    const float g = std::cbrt(s[0] * s[1] * s[2]);
    for (int a = 0; a < 3; ++a) by[a] = std::min(1.5f, std::max(0.6f, std::pow(g / s[a], ball)));
}
// And how far it is drawn in, when the game has it this far ahead of its place at rest (metres). part: the base goes less than the tip.
float ballIn(float ahead, float ball, float part) { return std::isfinite(ahead) ? std::min(0.04f, std::max(0.f, ahead) * ball * part) : 0.f; }

// ---- the rounder hip: the skin's way out at each point of the rings, spread over the rings above and below until the edge is a curve, and
// the few bones' places that come closest to it (least squares, worked out once)
struct Way { const char* bone; int axis; };
const Way kWays[] = {{"mh_l_hipside", 0}, {"mh_l_hipside", 1}, {"bm_l_thigh", 0}, {"bm_l_thigh", 1}, {"mh_l_butt", 0}, {"mh_l_butt", 1},
                     {"bm_l_spine0", 0}, {"bm_l_spine0", 1}, {"bm_l_rearspine0", 0}, {"bm_l_rearspine0", 1}, {"mh_l_hipfront", 0}};
constexpr int kNW = int(sizeof kWays / sizeof kWays[0]);
// (0.71.6) Belly Under Round: the same for the underside of the belly, on the two front columns of the rings (the front, and the front of
// the side), from the belly down over the groin and the top of the thigh: ahead and back, and to the side where the bone is a side's.
const Way kBWays[] = {{"bm_stomach_l_low", 0}, {"bm_stomach_l_low", 1}, {"bm_stomach_low", 1}, {"bm_pelvisfront", 1}, {"mh_l_hipfront", 0}, {"mh_l_hipfront", 1}, {"bm_l_thigh", 1}};
constexpr int kBNW = int(sizeof kBWays / sizeof kBWays[0]);
void outward(const RingPoint& p, float* n) {
    const float x = p.at[0] - 60.f, y = p.at[1] * 1.f, l = std::sqrt(x * x + y * y);
    n[0] = l > 1 ? x / l : 1.f, n[1] = l > 1 ? y / l : 0.f;
}
// NW ways (Ws), on the columns C0 to C0 + kCols - 1 of the rings. top: the first ring's points are held where they are (the belly's) instead
// of being drawn towards how far she comes out 5 cm above it (the hip's).
template <int NW, const Way* Ws, int C0, int kCols, bool top> struct RounderOf {
    static constexpr int kRowsN = kRings * kCols;
    bool ok = false;
    float g[NW][kRowsN] = {};
    void make(const RingPoint (*ring)[kRingPoints]) {
        static double a[kRowsN][NW], m[NW][NW + kRowsN];
        memset(a, 0, sizeof a), memset(m, 0, sizeof m);
        for (int r = 0; r < kRings; ++r)
            for (int c = 0; c < kCols; ++c) {
                float n[2];
                outward(ring[r][c + C0], n);
                for (int u = 0; u < NW; ++u)
                    for (const auto& b : ring[r][c + C0].by) if (b.share && b.bone == ringBone(Ws[u].bone)) a[r * kCols + c][u] += b.share * 0.01 * n[Ws[u].axis];
            }
        for (int i = 0; i < NW; ++i) {
            for (int j = 0; j < NW; ++j) for (int p = 0; p < kRowsN; ++p) m[i][j] += a[p][i] * a[p][j];
            m[i][i] += 0.06;  // none of them far for little
            for (int p = 0; p < kRowsN; ++p) m[i][NW + p] = a[p][i];
        }
        for (int i = 0; i < NW; ++i) {  // (symmetric and positive: no pivoting)
            const double d = m[i][i];
            for (int j = 0; j < NW + kRowsN; ++j) m[i][j] /= d;
            for (int k = 0; k < NW; ++k)
                if (k != i && m[k][i] != 0) { const double q = m[k][i]; for (int j = 0; j < NW + kRowsN; ++j) m[k][j] -= q * m[i][j]; }
        }
        for (int i = 0; i < NW; ++i) for (int p = 0; p < kRowsN; ++p) g[i][p] = float(m[i][NW + p]);
        ok = true;
    }
    // out: how far each point of the rings has come out (metres); above: the same 5 cm above the first ring. way: how far each of kWays goes.
    void solve(const float out[kRings][kRingPoints], const float above[kRingPoints], float* way) const {
        float want[kRowsN];
        for (int c = 0; c < kCols; ++c) {
            float h[kRings + 2], t[kRings + 2];
            h[0] = top ? out[0][c + C0] : above[c + C0], h[kRings + 1] = out[kRings - 1][c + C0];
            for (int r = 0; r < kRings; ++r) h[r + 1] = out[r][c + C0];
            memcpy(t, h, sizeof t);
            for (int i = 0; i < 14; ++i) {
                float q[kRings + 2];
                memcpy(q, t, sizeof q);
                for (int r = 1; r <= kRings; ++r) t[r] = 0.25f * q[r - 1] + 0.5f * q[r] + 0.25f * q[r + 1];
            }
            for (int r = 0; r < kRings; ++r) want[r * kCols + c] = t[r + 1] - h[r + 1];
        }
        for (int u = 0; u < NW; ++u) {
            float s = 0;
            for (int p = 0; p < kRowsN; ++p) s += g[u][p] * want[p];
            way[u] = std::isfinite(s) ? std::min(0.06f, std::max(-0.06f, s)) : 0.f;
        }
    }
};
using Rounder = RounderOf<kNW, kWays, 1, kRingPoints - 1, false>;  // (the front column is the belly's)
using BellyRounder = RounderOf<kBNW, kBWays, 0, 2, true>;
// What the skin around a place (either side) hangs on: the share of each ring bone, over the nearest points of the rings. False: too far off.
bool around(const RingPoint (*ring)[kRingPoints], const float* p, float* weight) {
    float w[kRings][kRingPoints], least = 1e9f, all = 0;
    for (int i = 0; i < kRingBones; ++i) weight[i] = 0;
    for (int pass = 0; pass < 2; ++pass)
        for (int r = 0; r < kRings; ++r)
            for (int c = 0; c < kRingPoints; ++c) {
                const float d[3] = {std::fabs(p[0]) - ring[r][c].at[0] * 0.001f, p[1] - ring[r][c].at[1] * 0.001f, p[2] - ring[r][c].at[2] * 0.001f};
                const float l = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
                if (pass == 0) { least = std::min(least, l); continue; }
                w[r][c] = std::exp(-(l - least) * (l - least) / (0.03f * 0.03f));  // 3 cm around
                all += w[r][c];
                for (const auto& b : ring[r][c].by) if (b.share) weight[b.bone] += w[r][c] * b.share * 0.01f;
            }
    if (least > 0.12f || all <= 0) return false;
    for (int i = 0; i < kRingBones; ++i) weight[i] /= all;
    return true;
}
}  // namespace shape
