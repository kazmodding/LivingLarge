// Living Large: the body's surface where hands rest on it (0.43.0), inside namespace cfit, after gesture.inc and hip_rings.inc. Only arithmetic, so that it can be
// tried outside the game. Rings of points round waist, belly, hips and butt, each carried by the skin's own bones with their sizes of now: whatever the body's
// shape, the stomach, a breath or the swing make of them. Hips, butt and the belly up to the navel are measured (hip_rings.inc); the two rings above it are the
// places of a top's bones, their shares carried on from the ring below.
namespace arms {
constexpr int kTouchRows = 8, kTouchCols = 18, kTouchBones = 48, kTouchTurn = 64;
struct TouchBy { const char* bone; uint8_t share; };
struct TouchAt { int16_t at[3]; TouchBy by[5]; };  // millimetres at rest: left, back, up
// (left half, front to back; the first and the last are the middle)
const TouchAt kWaist[2][5] = {
    {{{0, -104, 115}, {{"bm_stomach", 70}, {"bm_stomachupper", 30}}}, {{80, -84, 108}, {{"bm_stomach", 45}, {"bm_stomachupper", 20}, {"bm_l_spine1", 35}}}, {{119, -5, 115}, {{"bm_l_spine1", 80}, {"bm_l_spine0", 20}}},
     {{85, 46, 120}, {{"bm_l_spine1", 35}, {"bm_rearspine1", 35}, {"bm_rearspine2", 30}}}, {{0, 56, 120}, {{"bm_rearspine1", 50}, {"bm_rearspine2", 50}}}},
    {{{0, -111, 52}, {{"bm_stomach", 60}, {"bm_stomach_low", 40}}}, {{90, -88, 55}, {{"bm_stomach_l_low", 35}, {"bm_stomach", 35}, {"bm_stomach_low", 10}, {"bm_l_spine1", 10}, {"bm_l_spine0", 10}}},
     {{140, -4, 58}, {{"bm_l_spine0", 55}, {"bm_l_spine1", 30}, {"bm_stomach_l_low", 15}}}, {{86, 78, 50}, {{"bm_l_rearspine0", 60}, {"bm_rearspine1", 20}, {"bm_l_spine0", 20}}}, {{0, 84, 45}, {{"bm_rearspine1", 50}, {"bm_rearspine0", 50}}}}};
const TouchAt kFront[3] = {{{0, -113, 18}, {{"bm_stomach_low", 50}, {"bm_stomach", 38}, {"bm_pelvisfront", 12}}}, {{0, -109, -32}, {{"bm_stomach_low", 48}, {"bm_pelvisfront", 44}, {"bm_stomach", 8}}}, {{0, -100, -82}, {{"bm_pelvisfront", 80}, {"bm_stomach_low", 20}}}};
const TouchAt kRear = {{0, 78, 18}, {{"bm_rearspine0", 50}, {"bm_rearspine1", 30}, {"bm_pelvisrear", 20}}};
const char* const kTouchCloth[2][8] = {{"gm_u01_c_spine1_cf", "gm_u01_c_spine1_lf", "gm_u01_c_spine1_l", "gm_u01_c_spine1_lb", "gm_u01_c_spine1_cb", "", "", ""}, {"gm_u01_c_spine0_cf", "gm_u01_c_spine0_lf", "gm_u01_c_spine0_l", "gm_u01_c_spine0_lb", "gm_u01_c_spine0_cb", "", "", ""}};
struct TouchPoint { int8_t n = 0, bone[5] = {}; float share[5] = {}, at[5][3] = {}, rest[3] = {}; };  // (rest: its place at rest)
struct TouchNear { int8_t n = 0, row[4] = {}, col[4] = {}; float share[4] = {}; };  // the points of the skin a garment's bone lies over (press.inc)
  // at: in each bone's own space at rest
// What belongs to a skeleton: bones in order, parents first. up: the parent's place in this list, or -1: the parent (or the bone itself) as the routine has it.
struct TouchRig { bool ok = false; int nb = 0, bone[kTouchBones] = {}, up[kTouchBones] = {}, over[kTouchBones] = {}; int cols[kTouchRows] = {}; TouchPoint p[kTouchRows][kTouchCols]; };

struct Surface {
    bool ok = false;
    Frame f;
    float O[3] = {}, R[kTouchRows][kTouchTurn] = {}, Z[kTouchRows][kTouchTurn] = {};  // round the spine's line from the pelvis: how far out, how high (top row first)
    static constexpr float kStep = 6.28318531f / kTouchTurn;
    // the rows' points now (the skeleton's space)
    bool make(const Frame& fr, const float* o, const float P[kTouchRows][kTouchCols][3], const int* cols) {
        f = fr, memcpy(O, o, 12), ok = false;
        for (int r = 0; r < kTouchRows; ++r) {
            struct At { float a, d, z; } s[kTouchCols];
            const int n = cols[r];
            if (n < 6) return false;
            for (int i = 0; i < n; ++i) {
                const float v[3] = {P[r][i][0] - O[0], P[r][i][1] - O[1], P[r][i][2] - O[2]}, x = dot(v, f.right), y = dot(v, f.ahead);
                s[i] = {std::atan2(x, y), std::sqrt(x * x + y * y), dot(v, f.up)};
                if (!std::isfinite(s[i].a + s[i].d + s[i].z) || s[i].d < 0.02f || s[i].d > 0.9f) return false;
            }
            std::sort(s, s + n, [](const At& a, const At& b) { return a.a < b.a; });
            auto at = [&](int i) { At a = s[(i + 2 * n) % n]; a.a += i < 0 ? -6.28318531f : i >= n ? 6.28318531f : 0.f; return a; };
            for (int t = 0, i = -1; t < kTouchTurn; ++t) {
                const float a = -3.14159265f + float(t) * kStep;
                while (i + 1 < n && at(i + 1).a <= a) ++i;
                const At p0 = at(i - 1), p1 = at(i), p2 = at(i + 1), p3 = at(i + 2);
                const float w = std::max(1e-3f, p2.a - p1.a), u = std::min(1.f, std::max(0.f, (a - p1.a) / w)), u2 = u * u, u3 = u2 * u;
                auto curve = [&](float q0, float q1, float q2, float q3) {  // smooth through the points, whatever their distance
                    const float m1 = (q2 - q0) / std::max(0.05f, p2.a - p0.a) * w, m2 = (q3 - q1) / std::max(0.05f, p3.a - p1.a) * w;
                    return (2 * u3 - 3 * u2 + 1) * q1 + (u3 - 2 * u2 + u) * m1 + (3 * u2 - 2 * u3) * q2 + (u3 - u2) * m2;
                };
                R[r][t] = curve(p0.d, p1.d, p2.d, p3.d), Z[r][t] = curve(p0.z, p1.z, p2.z, p3.z);
                if (!(R[r][t] > 0.02f && R[r][t] < 1.f)) return false;
            }
        }
        return ok = true;
    }
    // a: round the body, 0 straight ahead, towards the right; h: above the pelvis
    float out(float a, float h) const {
        a = std::remainder(a, 6.28318531f) + 3.14159265f;
        const float t = a / kStep;
        const int i = int(t), i0 = i % kTouchTurn, i1 = (i + 1) % kTouchTurn;
        const float u = t - float(i);
        float r0 = 0, z0 = 0;
        for (int r = 0; r < kTouchRows; ++r) {
            const float r1 = R[r][i0] + (R[r][i1] - R[r][i0]) * u, z1 = Z[r][i0] + (Z[r][i1] - Z[r][i0]) * u;
            if (h >= z1) return r == 0 ? r1 : r1 + (r0 - r1) * std::min(1.f, (h - z1) / std::max(0.004f, z0 - z1));
            r0 = r1, z0 = r == 0 ? z1 : std::min(z0, z1);
        }
        return r0;
    }
    void place(float a, float h, float* o) const { const float d = out(a, h), x = d * std::sin(a), y = d * std::cos(a); for (int i = 0; i < 3; ++i) o[i] = O[i] + f.right[i] * x + f.ahead[i] * y + f.up[i] * h; }
    void where(const float* p, float* a, float* h, float* d) const { const float v[3] = {p[0] - O[0], p[1] - O[1], p[2] - O[2]}, x = dot(v, f.right), y = dot(v, f.ahead); *a = std::atan2(x, y), *h = dot(v, f.up), *d = std::sqrt(x * x + y * y); }
    // which way is out, over a patch this wide each way (metres)
    bool normal(float a, float h, float wide, float* n) const {
        const float da = wide / std::max(0.08f, out(a, h));
        float A[3], B[3], C[3], D[3], u[3], v[3];
        place(a + da, h, A), place(a - da, h, B), place(a, h + wide, C), place(a, h - wide, D);
        for (int i = 0; i < 3; ++i) u[i] = A[i] - B[i], v[i] = C[i] - D[i];
        cross(v, u, n);
        if (!norm(n)) return false;
        const float way = (f.right[0] * n[0] + f.right[1] * n[1] + f.right[2] * n[2]) * std::sin(a) + dot(f.ahead, n) * std::cos(a);
        if (way < 0) for (int i = 0; i < 3; ++i) n[i] = -n[i];
        return true;
    }
};
// The fingers' way turned about the line out of the body.
inline void swivel(Aim& m, float by) {
    float y[3];
    cross(m.out, m.fingers, y);
    const float c = std::cos(by), s = std::sin(by);
    for (int i = 0; i < 3; ++i) m.fingers[i] = m.fingers[i] * c + y[i] * s;
    norm(m.fingers);
}
// Where each gesture wants the hand round a belly of any size (0.44.0): on its side, where an arm gets to with a straight wrist, not round at the front.
// REST rubs there: forward and down, back and up, in a slow oval. t: since this arm set off.
void onBody(What w, const Surface& s, const Frame& f, int side, float t, Aim& m) {
    const float g = side > 0 ? -1.f : 1.f;
    auto put = [&](float* o, float r, float ah, float up) { for (int i = 0; i < 3; ++i) o[i] = f.right[i] * r * g + f.ahead[i] * ah + f.up[i] * up; norm(o); };
    const float by = std::min(1.f, std::max(0.f, (t - 1.1f) / 1.6f)), in = by * by * (3.f - 2.f * by), turn = 1.35f * (t - 1.1f);
    float a, h;
    if (w == REST) a = 1.08f - in * 0.33f * std::sin(turn), h = 0.035f + in * (0.020f * std::cos(turn) - 0.030f * std::sin(turn)), put(m.fingers, -0.45f, 0.70f, -0.55f), put(m.pole, 0.70f, -0.70f, 0.10f);
    else if (w == PAT) a = 0.98f, h = 0.035f, put(m.fingers, -0.50f, 0.70f, -0.50f), put(m.pole, 0.70f, -0.70f, 0.10f);
    else if (w == UNDER) a = 1.02f, h = -0.055f + 0.012f * (0.5f - 0.5f * std::cos(0.9f * t)), put(m.fingers, -0.45f, 0.75f, -0.48f), put(m.pole, 0.75f, -0.65f, 0.f);
    else if (w == TUG) { float a0, d0; s.where(m.at, &a0, &h, &d0); a = 1.05f, put(m.fingers, -0.20f, 0.45f, -0.87f), put(m.pole, 0.70f, -0.70f, 0.f); }
    else return;
    s.place(a * g, h, m.at);
    float n[3];
    if (s.normal(a * g, h, 0.042f, n)) memcpy(m.out, n, 12);
}
struct Fit { float off = 0, bend[3] = {}; bool bends = false; };
// between skin and palm: what is worn. (0.73.79) By what she has on (g_handCloth, set as she is bound: living_large.cpp addFront): bare
// 4 mm, a top 9 mm, a jacket, hoodie or coat over it 20 mm. It was 8 mm for all, and a hand went into a hoodie (the user, Hands Follow
// the Body: "follow the character's mesh more precisely to avoid clipping").
inline std::atomic<float> g_handCloth{0.008f};
// An aim laid on the surface: from where it is meant to be the nearest place round the body; the palm flat on the skin there, over its whole size; the fingers as
// the skin goes on before them. shift: so much further round to the hand's own side (radians).
bool lay(const Surface& s, Aim& m, int side, float shift, Fit* fit) {
    float a, h, d, n[3], x[3], y[3], C[3];
    s.where(m.at, &a, &h, &d);
    a += side > 0 ? -shift : shift;
    if (!s.normal(a, h, 0.042f, n)) return false;
    s.place(a, h, C);
    // the way the fingers point turns with the palm
    float q[4], t[3];
    turnTo(m.out, n, 1.f, 1.4f, q), rotate(q, m.fingers, t);
    const float al = dot(t, n);
    for (int i = 0; i < 3; ++i) x[i] = t[i] - n[i] * al;
    if (!norm(x)) return false;
    cross(n, x, y);
    auto high = [&](float u, float v) {  // how far the skin stands out over the palm's plane there
        float p[3], ga, gh, gd, g[3], e[3];
        for (int i = 0; i < 3; ++i) p[i] = C[i] + x[i] * u + y[i] * v;
        s.where(p, &ga, &gh, &gd), s.place(ga, gh, g);
        for (int i = 0; i < 3; ++i) e[i] = g[i] - C[i];
        return dot(e, n);
    };
    float most = 0;
    // (0.73.79) 14 points over the palm, its heel too (-0.072): with 8 the heel and the edges went into a round belly between them
    static const float kPalm[14][2] = {{-0.072f, 0}, {-0.062f, 0.026f}, {-0.062f, -0.026f}, {-0.055f, 0}, {-0.045f, 0.032f}, {-0.045f, -0.032f}, {-0.020f, 0.042f}, {-0.020f, -0.042f},
                                       {0, 0.040f}, {0, -0.040f}, {0.030f, 0.036f}, {0.030f, -0.036f}, {0.042f, 0}, {0.015f, 0}};
    for (const auto& p : kPalm) most = std::max(most, high(p[0], p[1]));
    fit->off = std::min(0.05f, most) + g_handCloth.load(std::memory_order_relaxed);
    float g0 = 9, g1 = 9, g2 = 9;  // (the least of three fingers: none goes in)
    for (float v : {-0.028f, 0.f, 0.028f}) {
        const float k0 = high(0.040f, v), k1 = high(0.078f, v), k2 = high(0.104f, v), k3 = high(0.122f, v);
        g0 = std::min(g0, std::atan2(k0 - k1, 0.038f)), g1 = std::min(g1, std::atan2(k1 - k2, 0.026f)), g2 = std::min(g2, std::atan2(k2 - k3, 0.018f));
    }
    fit->bend[0] = std::min(50.f, std::max(-6.f, g0 * 57.29578f)), fit->bend[1] = std::min(75.f, std::max(fit->bend[0] - 3.f, g1 * 57.29578f)), fit->bend[2] = std::min(90.f, std::max(fit->bend[1], g2 * 57.29578f)), fit->bends = true;
    memcpy(m.at, C, 12), memcpy(m.out, n, 12), memcpy(m.fingers, x, 12);
    m.off += fit->off;
    return std::isfinite(C[0] + C[1] + C[2] + m.off + fit->bend[0] + fit->bend[1] + fit->bend[2]);
}
// How a hand lies on its forearm (its rotation there): bent towards the palm, towards the thumb, and turned about the forearm (radians).
void wristOf(const float* q, int side, float* palm, float* thumb, float* roll) {
    const float r = rollOf(q), un[4] = {-std::sin(0.5f * r), 0.f, 0.f, std::cos(0.5f * r)}, ex[3] = {1, 0, 0};
    float x[3], l[3];
    rotate(q, ex, x), rotate(un, x, l);
    *palm = std::atan2(l[2] * (side > 0 ? 1.f : -1.f), l[0]), *thumb = std::atan2(l[1], l[0]), *roll = r;
}
}  // namespace arms
