// The mod's own shape of the butt, the hips and the breasts (0.34.0), on top of the game's controls: how far each bone's skin is moved, turned and
// made larger. Only arithmetic here, so that it can be tried outside the game; binding and posing are in living_large.cpp. Needs hip_rings.inc.
// Space: the skeleton at rest, metres: x to the left, y back, z up, the pelvis at 0. All for the left side; the right is the mirror image.
namespace shape {
enum Ex { B_UP, B_SIDE, B_LOW, B_BACK, B_UPH, B_LOWH, H_ROUND, C_SIZE, C_ROUND, L_FAT, L_SIZE, L_ROUND, L_HEIGHT, L_SPACE, R_FAT, R_SIZE, R_ROUND, R_HEIGHT, R_SPACE, EXS };
struct Row { const char* key; float lo, hi; };
const Row kRows[EXS] = {{"shape.butt_up", -50, 200}, {"shape.butt_side", -50, 200}, {"shape.butt_low", -50, 200}, {"shape.butt_back", -50, 200}, {"shape.butt_up_height", -100, 200}, {"shape.butt_low_height", -100, 200}, {"shape.hip_round", 0, 150},
                        {"shape.breast_size", -100, 200}, {"shape.breast_round", -100, 200},  // (not rows of a file: from body.breast_size, body.breast_round)
                        {"shape.left_fat", -100, 100}, {"shape.left_size", -100, 100}, {"shape.left_round", -100, 100}, {"shape.left_height", -100, 100}, {"shape.left_spacing", -100, 100},
                        {"shape.right_fat", -100, 100}, {"shape.right_size", -100, 100}, {"shape.right_round", -100, 100}, {"shape.right_height", -100, 100}, {"shape.right_spacing", -100, 100}};
using Vals = std::array<float, EXS>;  // 1: 100 %
// What a bone does to the skin it carries: larger by S (0: as it is), turned by tilt about x, moved by T, all about its own place.
struct Field { float S[3] = {}, tilt = 0, T[3] = {}; };
void at(const Field& f, const float* d, float* o) {
    for (int a = 0; a < 3; ++a) o[a] = f.S[a] * d[a] + f.T[a];
    o[1] -= f.tilt * d[2], o[2] += f.tilt * d[1];
}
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
    return f;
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
constexpr int kNW = int(sizeof kWays / sizeof kWays[0]), kCols = kRingPoints - 1, kRowsN = kRings * kCols;  // (the front column is the belly's)
void outward(const RingPoint& p, float* n) {
    const float x = p.at[0] - 60.f, y = p.at[1] * 1.f, l = std::sqrt(x * x + y * y);
    n[0] = l > 1 ? x / l : 1.f, n[1] = l > 1 ? y / l : 0.f;
}
struct Rounder {
    bool ok = false;
    float g[kNW][kRowsN] = {};
    void make(const RingPoint (*ring)[kRingPoints]) {
        double a[kRowsN][kNW] = {}, m[kNW][kNW + kRowsN] = {};
        for (int r = 0; r < kRings; ++r)
            for (int c = 0; c < kCols; ++c) {
                float n[2];
                outward(ring[r][c + 1], n);
                for (int u = 0; u < kNW; ++u)
                    for (const auto& b : ring[r][c + 1].by) if (b.share && b.bone == ringBone(kWays[u].bone)) a[r * kCols + c][u] += b.share * 0.01 * n[kWays[u].axis];
            }
        for (int i = 0; i < kNW; ++i) {
            for (int j = 0; j < kNW; ++j) for (int p = 0; p < kRowsN; ++p) m[i][j] += a[p][i] * a[p][j];
            m[i][i] += 0.06;  // none of them far for little
            for (int p = 0; p < kRowsN; ++p) m[i][kNW + p] = a[p][i];
        }
        for (int i = 0; i < kNW; ++i) {  // (symmetric and positive: no pivoting)
            const double d = m[i][i];
            for (int j = 0; j < kNW + kRowsN; ++j) m[i][j] /= d;
            for (int k = 0; k < kNW; ++k)
                if (k != i && m[k][i] != 0) { const double q = m[k][i]; for (int j = 0; j < kNW + kRowsN; ++j) m[k][j] -= q * m[i][j]; }
        }
        for (int i = 0; i < kNW; ++i) for (int p = 0; p < kRowsN; ++p) g[i][p] = float(m[i][kNW + p]);
        ok = true;
    }
    // out: how far each point of the rings has come out (metres); above: the same 5 cm above the first ring. way: how far each of kWays goes.
    void solve(const float out[kRings][kRingPoints], const float above[kRingPoints], float* way) const {
        float want[kRowsN];
        for (int c = 0; c < kCols; ++c) {
            float h[kRings + 2], t[kRings + 2];
            h[0] = above[c + 1], h[kRings + 1] = out[kRings - 1][c + 1];
            for (int r = 0; r < kRings; ++r) h[r + 1] = out[r][c + 1];
            memcpy(t, h, sizeof t);
            for (int i = 0; i < 14; ++i) {
                float q[kRings + 2];
                memcpy(q, t, sizeof q);
                for (int r = 1; r <= kRings; ++r) t[r] = 0.25f * q[r - 1] + 0.5f * q[r] + 0.25f * q[r + 1];
            }
            for (int r = 0; r < kRings; ++r) want[r * kCols + c] = t[r + 1] - h[r + 1];
        }
        for (int u = 0; u < kNW; ++u) {
            float s = 0;
            for (int p = 0; p < kRowsN; ++p) s += g[u][p] * want[p];
            way[u] = std::isfinite(s) ? std::min(0.06f, std::max(-0.06f, s)) : 0.f;
        }
    }
};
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
