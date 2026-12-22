// Living Large: arms of the mod's own (0.38.0), inside namespace cfit. Only arithmetic: where a hand goes and how the arm gets there. The space is the
// skeleton's: x to the body's right, y ahead, z up, metres. An arm's bones run along their x; the elbow bends towards their y; the palm looks along z
// on the left and against it on the right (from the bones' places at rest: the thumb, the elbow's crease).
namespace arms {
enum What { NONE, REST, PAT, TUG, STRETCH, HOLD, THIGH, UNDER, GRAB, WHATS };  // GRAB: what stands on the belly (shelf.inc, 0.48.0)
struct Frame { float up[3] = {0, 0, 1}, ahead[3] = {0, 1, 0}, right[3] = {1, 0, 0}; };
inline void cross(const float* a, const float* b, float* o) { const float r[3] = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; memcpy(o, r, 12); }
inline float dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline bool norm(float* a) { const float l = std::sqrt(dot(a, a)); if (!(l > 1e-5f)) return false; for (int i = 0; i < 3; ++i) a[i] /= l; return true; }
// The rotation whose x, y and z axes these are.
inline void fromAxes(const float* x, const float* y, const float* z, float* q) {
    const float m00 = x[0], m10 = x[1], m20 = x[2], m01 = y[0], m11 = y[1], m21 = y[2], m02 = z[0], m12 = z[1], m22 = z[2], tr = m00 + m11 + m22;
    if (tr > 0) { const float s = std::sqrt(tr + 1.f) * 2.f; q[3] = 0.25f * s, q[0] = (m21 - m12) / s, q[1] = (m02 - m20) / s, q[2] = (m10 - m01) / s; }
    else if (m00 > m11 && m00 > m22) { const float s = std::sqrt(1.f + m00 - m11 - m22) * 2.f; q[3] = (m21 - m12) / s, q[0] = 0.25f * s, q[1] = (m01 + m10) / s, q[2] = (m02 + m20) / s; }
    else if (m11 > m22) { const float s = std::sqrt(1.f + m11 - m00 - m22) * 2.f; q[3] = (m02 - m20) / s, q[0] = (m01 + m10) / s, q[1] = 0.25f * s, q[2] = (m12 + m21) / s; }
    else { const float s = std::sqrt(1.f + m22 - m00 - m11) * 2.f; q[3] = (m10 - m01) / s, q[0] = (m02 + m20) / s, q[1] = (m12 + m21) / s, q[2] = 0.25f * s; }
}
inline void qmul(const float* a, const float* b, float* o) {  // a after b
    const float r[4] = {a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0],
                        a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3], a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2]};
    memcpy(o, r, 16);
}
inline void blend(const float* a, const float* b, float t, float* o) {
    const float s = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3] < 0 ? -1.f : 1.f;
    float l = 0, r[4];
    for (int i = 0; i < 4; ++i) r[i] = a[i] + (b[i] * s - a[i]) * t, l += r[i] * r[i];
    l = std::sqrt(l);
    for (int i = 0; i < 4; ++i) o[i] = l > 1e-4f ? r[i] / l : a[i];
}
// Its length back to 1: what a still body hands back is worked on again every frame, and the last digits add up.
inline void one(float* q) { const float l = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]); if (l > 0.5f && l < 2.f) for (int i = 0; i < 4; ++i) q[i] /= l; }
// How far a rotation turns about its own x, radians.
inline float rollOf(const float* q) { const float a = 2.f * std::atan2(q[0], q[3]); return std::remainder(a, 6.28318531f); }

// Where one hand is to be: the place its palm touches, the way out of the body there, and the way its fingers point.
struct Aim { float at[3] = {}, out[3] = {}, fingers[3] = {}, pole[3] = {}; float off = 0.03f; };
// side: 1 left, -1 right. spots: the belly's front middle and its side (the side this hand is on), the hip's front, the small of the back on this side.
Aim aimOf(What w, int side, float t, const Frame& f, const float* mid, const float* flank, const float* hip, const float* back, float room) {
    Aim a;
    const float s = side > 0 ? -1.f : 1.f;  // to this side, along right
    auto put = [&](float* o, float r, float ah, float up) { for (int i = 0; i < 3; ++i) o[i] = f.right[i] * r * s + f.ahead[i] * ah + f.up[i] * up; };
    if (w == REST || w == PAT) {
        for (int i = 0; i < 3; ++i) a.at[i] = mid[i] * 0.45f + flank[i] * 0.55f;
        // (the belly is round: between the middle and the side it stands further out than the straight line)
        float chord[3] = {flank[0] - mid[0], flank[1] - mid[1], flank[2] - mid[2]};
        put(a.out, 0.45f, 0.88f, 0.12f), norm(a.out);
        const float bulge = 0.12f * std::sqrt(dot(chord, chord));
        for (int i = 0; i < 3; ++i) a.at[i] += a.out[i] * bulge;
        put(a.fingers, -0.90f, 0.10f, -0.28f), put(a.pole, 0.65f, -0.45f, -0.60f);
        a.off = 0.030f + room;
        if (w == PAT) a.off += 0.075f * std::fabs(std::sin(3.14159265f * t / 0.42f)) * (t < 1.68f ? 1.f : 0.f);
        else {  // a slow sweep over it, up to the front and down the side, the palm turning with the roundness (0.42.0, from footage)
            const float by = std::min(1.f, std::max(0.f, (t - 1.1f) / 1.6f)), turn = by * by * (3.f - 2.f * by) * (0.07f + 0.27f * std::sin(1.25f * (t - 1.1f))), R = 0.19f;
            const float sn = std::sin(turn), cs = std::cos(turn), side1 = 0.020f * by * std::cos(1.25f * (t - 1.1f));
            for (int i = 0; i < 3; ++i) a.at[i] += R * (f.up[i] * sn + a.out[i] * (cs - 1.f)) + f.right[i] * s * side1, a.out[i] = a.out[i] * cs + f.up[i] * sn;
            a.off += 0.014f * (1.f - std::min(1.f, std::max(0.f, (t - 0.7f) / 0.6f)));  // laid down softly
        }
    } else if (w == UNDER) {  // the belly held from below (0.42.0, from footage): the palm up and in, the fingers across and down; it is lifted a little now and then
        const float lift = 0.5f - 0.5f * std::cos(0.9f * t);
        for (int i = 0; i < 3; ++i) a.at[i] = mid[i] * 0.30f + hip[i] * 0.70f + f.up[i] * (0.012f * lift + 0.005f);
        put(a.out, 0.35f, 0.82f, -0.45f), put(a.fingers, -0.62f, 0.15f, -0.72f), put(a.pole, 0.85f, -0.50f, 0.f);
        a.off = 0.026f + room;
    } else if (w == TUG) {
        memcpy(a.at, hip, 12);
        const float pull = 0.5f - 0.5f * std::cos(6.28318531f * std::min(2.f, t / 0.9f));
        for (int i = 0; i < 3; ++i) a.at[i] += f.up[i] * (0.045f - 0.075f * pull);
        put(a.out, 0.50f, 0.85f, 0.f), put(a.fingers, -0.25f, 0.15f, -0.95f), put(a.pole, 0.75f, -0.65f, 0.f);
        a.off = 0.022f + room;
    } else if (w == THIGH) {  // (hip: the front of the thigh) pushing off it, up the stairs
        memcpy(a.at, hip, 12);
        put(a.out, 0.20f, 0.90f, 0.25f), put(a.fingers, -0.20f, 0.35f, -0.90f), put(a.pole, 0.55f, -0.80f, 0.f);
        a.off = 0.03f + 0.5f * room;
    } else {  // STRETCH, HOLD, as people do it (0.41.0, from footage): the hand lands low on the hip, slides up to the waist, the elbow straight back,
              // and rubs a little there. t: since this arm set off
        float to[3] = {flank[0] - back[0], flank[1] - back[1], flank[2] - back[2]};
        const float l = std::sqrt(dot(to, to)), u = std::min(1.f, std::max(0.f, (t - 0.75f) / 0.9f)), up = u * u * (3.f - 2.f * u);
        put(a.out, 0.82f, -0.45f, 0.f), norm(a.out);
        const float high = -0.135f + 0.085f * up + 0.010f * up * std::sin(2.6f * t);
        for (int i = 0; i < 3; ++i) a.at[i] = back[i] + 0.42f * to[i] + a.out[i] * 0.17f * l + f.up[i] * high;
        put(a.fingers, -0.04f, -0.08f, -0.99f), put(a.pole, 0.80f, -0.60f, 0.f);  // (0.50.2: the elbow more to the side than back)
        a.off = 0.028f + 0.5f * room;
    }
    norm(a.out), norm(a.fingers), norm(a.pole);
    return a;
}
// The fingers (0.42.0): how far each joint of a hand is bent from the palm's plane, degrees, adding up towards the tip; the spread, to the thumb's side. On the
// belly they lie round it, on cloth they pinch, on the way there they hang loose.
struct Fingers { float bend[3] = {22, 48, 66}, spread = 1, thumb = 8; };
Fingers fingersOf(What w) {
    switch (w) {
    case REST: return {{6, 15, 23}, 5, 2};
    case UNDER: return {{10, 22, 32}, 4, 4};
    case PAT: return {{3, 9, 14}, 4, 0};
    case GRAB: return {{34, 72, 96}, 3, 30};
    case TUG: return {{50, 112, 140}, 0, 26};
    case THIGH: return {{14, 34, 48}, 5, 4};
    case STRETCH: case HOLD: return {{12, 30, 43}, 5, 0};
    default: return {};
    }
}
// A walking arm of somebody wide (0.42.0): the elbow a little bent, the wrist lifted, the back of the hand to the front. by: 0-1; side: 1 left, -1 right. fore,
// hand: their rotations in their parents, changed; the elbow bends towards y. How much the hand turned comes back, for the rolls of the wrist.
inline float carry(float* fore, float* hand, float by, int side) {
    const float e = 0.5f * 0.16f * by, l = 0.5f * 0.17f * by * float(side), r = 0.5f * 0.35f * by * float(side);
    const float bend[4] = {0, 0, std::sin(e), std::cos(e)}, lift[4] = {0, std::sin(l), 0, std::cos(l)}, roll[4] = {std::sin(r), 0, 0, std::cos(r)};
    float t[4];
    qmul(fore, bend, t), memcpy(fore, t, 16), one(fore);
    qmul(roll, hand, t), qmul(t, lift, hand), one(hand);
    return 2.f * r;
}
// The rotation that turns a onto b (both of length 1), by share of the way and no more than most radians.
inline void turnTo(const float* a, const float* b, float share, float most, float* q) {
    float ax[3];
    cross(a, b, ax);
    const float an = std::atan2(std::sqrt(dot(ax, ax)), dot(a, b)), h = 0.5f * std::min(most, an * share);
    if (!norm(ax) || !(h > 0)) { q[0] = q[1] = q[2] = 0, q[3] = 1; return; }
    for (int i = 0; i < 3; ++i) q[i] = ax[i] * std::sin(h);
    q[3] = std::cos(h);
}
// The hand itself: where its wrist is and how it is turned, the palm against the body.
bool handOf(const Aim& m, int side, float* wrist, float* q) {
    float zh[3], xh[3], yh[3];
    for (int i = 0; i < 3; ++i) zh[i] = side > 0 ? -m.out[i] : m.out[i];
    memcpy(xh, m.fingers, 12);
    const float d = dot(xh, zh);
    for (int i = 0; i < 3; ++i) xh[i] -= zh[i] * d;
    if (!norm(xh)) return false;
    cross(zh, xh, yh);
    for (int i = 0; i < 3; ++i) wrist[i] = m.at[i] + m.out[i] * m.off - xh[i] * 0.075f;  // (the palm's middle lies that far from the wrist)
    fromAxes(xh, yh, zh, q);
    return true;
}
// Upper arm and forearm (the skeleton's space), so that the wrist gets there; the elbow towards the pole. The elbow is a hinge: both share its axis.
bool elbow(const float* shoulder, const float* wrist, const float* pole, float a, float b, float q[2][4], float* along = nullptr) {
    if (!(a > 0.05f && a < 0.6f && b > 0.05f && b < 0.6f)) return false;
    float dir[3];
    for (int i = 0; i < 3; ++i) dir[i] = wrist[i] - shoulder[i];
    float l = std::sqrt(dot(dir, dir));
    if (!(l > 0.08f) || !norm(dir)) return false;
    {   // an arm is never quite straight: softly held from 94 % of its length on
        const float full = a + b, soft = 0.94f * full, rest = 0.05f * full;
        if (l > soft) l = soft + rest * (1.f - std::exp(-(l - soft) / rest));
        l = std::max(l, std::fabs(a - b) + 0.02f);
    }
    const float c = std::min(1.f, std::max(-1.f, (a * a + l * l - b * b) / (2.f * a * l))), sn = std::sqrt(1.f - c * c);
    float p[3], x1[3], x2[3], z[3], y1[3], y2[3];
    const float up = dot(pole, dir);
    for (int i = 0; i < 3; ++i) p[i] = pole[i] - dir[i] * up;
    if (!norm(p)) return false;
    for (int i = 0; i < 3; ++i) x1[i] = dir[i] * c + p[i] * sn, x2[i] = dir[i] * l - x1[i] * a;
    if (!norm(x1) || !norm(x2)) return false;
    cross(x1, x2, z);
    if (!norm(z)) return false;
    cross(z, x1, y1), cross(z, x2, y2);
    fromAxes(x1, y1, z, q[0]), fromAxes(x2, y2, z, q[1]);
    if (along) memcpy(along, x1, 12);
    for (int i = 0; i < 2; ++i) for (int k = 0; k < 4; ++k) if (!std::isfinite(q[i][k])) return false;
    return true;
}
// A hand's rotation on its forearm held to what a wrist can do: bent no further than bend, the forearm turned no further than turn (radians).
void wristHold(float* q, float bend, float turn) {
    const float roll = rollOf(q), h = 0.5f * roll, un[4] = {-std::sin(h), 0.f, 0.f, std::cos(h)};
    float s[4];
    qmul(q, un, s);  // the bend alone, then the roll
    if (s[3] < 0) for (float& x : s) x = -x;
    const float an = 2.f * std::atan2(std::sqrt(s[0] * s[0] + s[1] * s[1] + s[2] * s[2]), s[3]);
    if (an > bend && an > 1e-4f) {
        const float k = std::sin(0.5f * bend) / std::sin(0.5f * an);
        for (int i = 0; i < 3; ++i) s[i] *= k;
        s[3] = std::cos(0.5f * bend);
    }
    const float r = 0.5f * std::min(turn, std::max(-turn, roll)), ro[4] = {std::sin(r), 0.f, 0.f, std::cos(r)};
    qmul(s, ro, q);
}
}  // namespace arms
