// Living Large: soft parts that press on each other (0.45.0), inside namespace cfit, after touch.inc. Only arithmetic, so that it can be tried outside the game.
// The belly of somebody sitting rests on the thighs: lifted, flattened from below, pushed ahead and to the sides. And flesh gives way under a hand that lies on it,
// swells around it, is dragged along a little by a rub and springs back. Both are one smooth field: skin and clothes ask it for their own place, so they go together.
// Places and ways are the body's: to the right, ahead and up from the pelvis (metres).
struct Press {
    struct Dent { float at[3] = {}, out[3] = {0, 1, 0}, drag[3] = {}, to = 0, d = 0, v = 0, rise = 0, type = 0; bool held = false; } hand[8];  // (type: Belly Type, 0.73.0)  // both hands; both arms against the sides (0.46.0); two people brushed past (0.47.0)
    float lap[2] = {}, lapV[2] = {}, lapTo[2] = {};  // left, right: how far the belly is lifted
    float armAt[2][2][3] = {}, armOut[2] = {}, armWay[2][3] = {}; bool armOk[2] = {};  // shoulder and elbow; the upper arm's soft part pushed off the body
    float chest[2][3] = {};                                // each breast: how far it is moved, right, ahead, up
    float thick[2] = {0.1f, 0.1f}, legs = 0, legsWas = 0; bool legsOk = false;  // the thighs: how thick, how far they press each other out, what is usual
    float wall[3] = {}, wallReach = 0.25f;                 // how far something ahead presses the belly in, at three heights
    // Flat things that press (0.47.0): n: the way to them from the body, reach: how far the body goes that way, w: how much of that they take
    struct Flat { float n[3] = {0, -1, 0}, reach = 0.15f, w = 0; } flat[4];  // what is behind (a seat's back, a wall), to the left, to the right, the ground under somebody lying
    float front[3] = {0.2f, 0.2f, 0.2f};                   // how far out the belly is at kWallUp, where something ahead presses
    float settle = 0, down[3] = {0, 0, -1};                // lying: how far the flesh settles, and the way down
    float fold = 0;                                        // the crease over the belly when they bend or sit
    float usual[2] = {-1, -1};                             // how deep each breast always seems to lie in the belly (it is only guessed: what is always so isn't a touch)
    float elbow[2] = {};                                   // how much further out an arm goes that would be too deep in the side (degrees)
    float wheel[3] = {}; bool wheelOk = false;             // the steering wheel's lower edge
    float squash = 0, squashV = 0;                         // a landing: the flesh goes on down and out, and comes back (0.51.0)
    float desk[2][3] = {}, flat2[2] = {}, deskLean = 0;     // each breast off a counter or a wall (the skeleton's space), how flat it is pressed, and how far the torso stays back for it (0.52.0)
    float hang[2] = {};                                    // the soft part of each upper arm, down from an arm that is raised (0.51.0)
    float limb[2][3][3] = {}, limbMore[2][3][3] = {}, limbBy = 1.f; bool limbOk[2] = {};  // (limbBy, 0.73.78: how much of our arm pose was allowed when limbMore was taken)  // each arm's shoulder, elbow and wrist as the game has them, and how far a gesture of ours took them last frame (0.55.0)
    float onArm[2][3] = {}, onArmW[2][3] = {}, armFlat[2] = {};             // each breast off the arms: right, ahead, up; the same in the skeleton's space; how flat it is pressed
    float spill[3] = {}, spillV[3] = {}, bust[2][3] = {}, bustV[2][3] = {}, layFlat = 0, feet = 0;  // (0.60.0) where the weight falls to when the body isn't upright: the belly, each breast (right, ahead, up); layFlat: breasts lying flat
    double at = -10;
    // (0.73.0) Belly Type, t from -1 (soft and hanging) to 1 (firm and round): a factor that is 1 at 0 and goes in a straight line to firm at 1, to soft at -1
    static float byType(float t, float firm, float soft) { return !(t == t) ? 1.f : t >= 0 ? 1.f + (firm - 1.f) * std::min(1.f, t) : 1.f + (soft - 1.f) * std::min(1.f, -t); }
    void land(float hard) { squashV += 6.2831853f * 2.1f * 1.55f * hard; }  // hard: about how far down it gets (metres)
    // S, E: shoulder and elbow, z up. Only what lies across hangs: nothing with the arm down
    static float hangs(const float* S, const float* E, float much) {
        const float d[3] = {E[0] - S[0], E[1] - S[1], E[2] - S[2]}, l = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        if (!(l > 0.05f && l < 0.6f)) return 0;
        const float z = d[2] / l;
        return 0.018f * much * std::sqrt(std::max(0.f, 1.f - z * z)) * ease(z, -0.88f, -0.45f);
    }
    void onSquash(const float* p, float* o) const {
        const float w = squash * ease(p[2], -0.16f, 0.02f), far2 = ease(std::sqrt(p[0] * p[0] + p[1] * p[1]), 0.05f, 0.15f);
        o[0] = 0.35f * w * std::min(1.f, std::max(-1.f, p[0] / 0.13f)), o[1] = 0.30f * w * std::min(1.f, std::max(-1.f, p[1] / 0.13f)), o[2] = -0.90f * w * far2;
    }
    static float ease(float x, float lo, float hi) { x = std::min(1.f, std::max(0.f, (x - lo) / (hi - lo))); return x * x * (3.f - 2.f * x); }
    bool any() const { return std::fabs(hand[0].d) + std::fabs(hand[1].d) + std::fabs(hand[2].d) + std::fabs(hand[3].d) + std::fabs(hand[4].d) + std::fabs(hand[5].d) + std::fabs(hand[6].d) + std::fabs(hand[7].d) + flat[0].w + flat[1].w + flat[2].w + flat[3].w + settle + fold + wall[0] + wall[1] + wall[2] + std::fabs(lap[0]) + std::fabs(lap[1]) + std::fabs(squash) + std::fabs(spill[0]) + std::fabs(spill[1]) + std::fabs(spill[2]) > 0.0002f; }
    // Gravity (0.60.0). U: the world's way up, as the body sees it. The shape is made for somebody upright, so what counts is by how much "down" has turned.
    // Slow and soft, so that it swings over as they roll, and lies there after. part: how far along the stages, much: the slider's
    // onFeet (0.61.0): walking and running only the springs move the flesh, however far the torso leans into it (40 degrees in a sprint): from there to 65 it begins
    void fall(const float* U, float much, float part, float dt, bool onFeet = false, float type = 0) {  // (type: Belly Type, the belly's spill only)
        feet += ((onFeet ? 1.f : 0.f) - feet) * (1.f - std::exp(-dt / 0.20f)), feet = std::isfinite(feet) ? feet : 0.f;
        const float turned = ease(1.f - U[2], 0.05f + 0.19f * feet, 0.30f + 0.28f * feet) * much * part;  // (a usual lean isn't falling yet)
        const float d[3] = {-U[0], -U[1], 1.f - U[2]}, onBack = std::max(0.f, U[1]);
        auto spring = [&](float* x, float* v, const float* to, float hz, float zeta, float most) {
            const float om = 6.2831853f * hz;
            const int steps = std::max(1, int(std::ceil(dt * 120.f)));
            const float h = std::min(dt, 0.1f) / float(steps);
            for (int n = 0; n < steps && h > 0; ++n)
                for (int a = 0; a < 3; ++a) v[a] += (om * om * (to[a] - x[a]) - 2.f * zeta * om * v[a]) * h, x[a] += v[a] * h;
            const float l = std::sqrt(x[0] * x[0] + x[1] * x[1] + x[2] * x[2]);
            if (!std::isfinite(l + v[0] + v[1] + v[2])) { for (int a = 0; a < 3; ++a) x[a] = v[a] = 0; return; }
            if (l > most) for (int a = 0; a < 3; ++a) x[a] *= most / l, v[a] *= 0.8f;
            if (l < 0.0001f && turned <= 0) for (int a = 0; a < 3; ++a) x[a] = v[a] = 0;
        };
        // (0.73.63) Bent over, the belly hangs: towards the ground, not only straight ahead of the body (the user: "pulls straight forward from
        // the body, with no vertical or horizontal movement"). Its way along the body (d[2]) was up towards the chest (what bending took off
        // the standing sag); now it is the ground's: down towards the legs as much as the body is bent, so it droops ahead and down. Less
        // damped, so it swings on after the body has stopped, and it may go 15 cm (was 12).
        const float bent = std::min(1.f, std::max(0.f, d[1])), down2 = -std::max(0.f, U[2]) * bent;
        const float far_ = byType(type, 0.60f, 1.25f), to[3] = {0.075f * far_ * turned * d[0], (d[1] < 0 ? 0.050f : 0.080f) * far_ * turned * d[1], far_ * turned * (d[1] > 0 ? 0.060f * down2 : 0.030f * d[2])};
        spring(spill, spillV, to, 1.4f * byType(type, 1.27f, 0.80f), 0.20f, 0.15f);
        for (int i = 0; i < 2; ++i) {  // on the back each breast goes to its own side; on the side both go the same way
            const float side = i ? 1.f : -1.f, b[3] = {(0.042f * d[0] + 0.036f * side * onBack) * turned, (d[1] < 0 ? 0.026f : 0.040f) * turned * d[1], 0.024f * turned * d[2]};
            spring(bust[i], bustV[i], b, i ? 1.9f : 1.8f, 0.28f, 0.075f);
        }
        layFlat += (std::min(1.f, 0.9f * onBack * turned) - layFlat) * (1.f - std::exp(-dt / 0.25f));
        if (!std::isfinite(layFlat) || layFlat < 0.001f) layFlat = 0;
    }
    // the belly's: all of it at the front, fading towards the back, the ribs and the legs. Falling in, it can't go further than there is room, and goes to the sides
    void onSpill(const float* p, float* o) const {
        o[0] = o[1] = o[2] = 0;
        if (std::fabs(spill[0]) + std::fabs(spill[1]) + std::fabs(spill[2]) < 0.0002f) return;
        // (0.73.63) It hangs from under the ribs: the lower front moves the most, the top of the belly a little (was all of it alike)
        const float hang = (0.55f + 0.45f * (1.f - ease(p[2], -0.04f, 0.16f))) * (0.65f + 0.35f * ease(p[1], 0.04f, 0.22f));
        const float w = hang * ease(p[1], -0.06f, 0.09f) * ease(p[2], -0.22f, -0.04f) * (1.f - ease(p[2], 0.16f, 0.32f)), in = std::max(0.f, -spill[1]);
        o[0] = w * (spill[0] + 0.55f * in * std::min(1.f, std::max(-1.f, p[0] / 0.13f)));
        o[1] = w * (spill[1] > 0 ? spill[1] : spill[1] * ease(p[1], 0.04f, 0.26f));
        o[2] = w * spill[2];
    }
    // where a hand lies now, which way is out there, how deep it presses, how much it holds up
    void touch(int i, const float* p, const float* out, float deep, float rise, float dt, float type = 0) {
        Dent& h = hand[i];
        if (!h.held || h.d < 0.0005f) memcpy(h.at, p, 12), memcpy(h.out, out, 12), memset(h.drag, 0, 12);
        else if (dt > 0) {
            const float g = 1.f - std::exp(-dt / 0.05f), k = 1.f - std::exp(-dt / 0.12f);
            for (int a = 0; a < 3; ++a) {
                // (0.73.63) More momentum: the flesh is dragged further along with a moving hand (3.5 cm, 0.30 before) and lags after it
                const float go = (p[a] - h.at[a]) * g, far_ = i < 2 ? 0.050f : 0.016f, want = std::min(far_, std::max(-far_, (i < 2 ? 0.45f : 0.10f) * go / dt));
                h.at[a] += go, h.out[a] += (out[a] - h.out[a]) * g, h.drag[a] += (want - h.drag[a]) * k;
            }
        }
        h.held = true, h.to = deep, h.rise = rise, h.type = std::isfinite(type) ? std::max(-1.f, std::min(1.f, type)) : 0.f;
    }
    void leave(int i) { hand[i].held = false, hand[i].to = 0; }
    void step(float dt) {
        if (!(dt > 0)) return;
        const int n = std::max(1, int(std::ceil(dt * 240.f)));
        const float s = dt / n, oh = 6.2831853f * 2.6f, ol = 6.2831853f * 1.9f;
        for (int i = 0; i < n; ++i) for (int k = 0; k < 8; ++k) {  // (0.73.74: 6, 7 the forearms)
            Dent& h = hand[k];
            // (0.73.63) a hand's dent: less damped (0.50 before), so it rebounds and jiggles when the hand lets go or pats
            const float o = k < 2 && h.type != 0 ? oh * byType(h.type, 1.30f, 0.77f) : oh, z = k < 2 ? 0.34f * byType(h.type, 1.40f, 0.70f) : 0.60f;  // (0.73.0: Belly Type)
            h.v += (-o * o * (h.d - h.to) - 2.f * z * o * h.v) * s, h.d += h.v * s;
            if (k < 2) lapV[k] += (-ol * ol * (lap[k] - lapTo[k]) - 2.f * 0.38f * ol * lapV[k]) * s, lap[k] += lapV[k] * s;
        }
        {
            const float os = 6.2831853f * 2.1f;
            for (int i = 0; i < n; ++i) squashV += (-os * os * squash - 2.f * 0.24f * os * squashV) * s, squash += squashV * s;
            if (squash > 0.080f) squash = 0.080f, squashV = std::min(0.f, squashV);
            if (squash < -0.040f) squash = -0.040f, squashV = std::max(0.f, squashV);
            if (std::fabs(squash) < 0.0002f && std::fabs(squashV) < 0.002f) squash = squashV = 0;
            if (!std::isfinite(squash + squashV)) squash = squashV = 0;
        }
        for (int k = 6; k < 8; ++k) if (!std::isfinite(hand[k].d + hand[k].v + hand[k].at[0] + hand[k].drag[0])) hand[k] = Dent{};
        for (int k = 2; k < 8; ++k) if (!hand[k].held) for (float& q : hand[k].drag) q *= std::exp(-dt / 0.12f);
        for (int k = 0; k < 2; ++k) {
            if (lap[k] < -0.012f) lap[k] = -0.012f, lapV[k] = std::max(0.f, lapV[k]);
            if (lap[k] > 0.12f) lap[k] = 0.12f, lapV[k] = std::min(0.f, lapV[k]);
            if (!hand[k].held) for (float& q : hand[k].drag) q *= std::exp(-dt / 0.12f);
        }
        if (!std::isfinite(lap[0] + lap[1] + lapV[0] + lapV[1] + hand[0].d + hand[1].d + hand[0].v + hand[1].v + hand[0].at[0] + hand[1].at[0] + hand[0].drag[0] + hand[1].drag[0] + hand[2].d + hand[3].d + hand[2].v + hand[3].v + hand[2].at[0] + hand[3].at[0] + hand[2].drag[0] + hand[3].drag[0] + wall[0] + wall[1] + wall[2] + wallReach + legs + legsWas + armOut[0] + armOut[1] + hand[4].d + hand[5].d + hand[4].v + hand[5].v + hand[4].at[0] + hand[5].at[0] + flat[0].w + flat[1].w + flat[2].w + flat[3].w + flat[0].n[1] + flat[3].n[1] + settle + fold + usual[0] + usual[1] + elbow[0] + elbow[1] + front[0] + front[1] + front[2])) { const double was = at; *this = Press{}; at = was; }
    }
    // How the belly gives way to the thighs at this place
    void onLap(const float* p, float* o) const {
        const float right = ease(p[0], -0.10f, 0.10f), lift = lap[0] * (1.f - right) + lap[1] * right;
        const float low = 1.f - 0.88f * ease(p[2], -0.04f, 0.19f), front = ease(p[1], 0.f, 0.09f), mid = std::exp(-std::pow((p[2] - 0.03f) / 0.09f, 2.f));
        // (0.73.63) It rests on the thighs and drapes over them, instead of being pushed ahead (the user: Belly on the Lap pulled it straight
        // forward): far less ahead (0.35 before), wider to the sides, and what lies beyond the thighs' front hangs down over them
        const float over = ease(p[1], 0.10f, 0.24f) * (1.f - ease(p[2], 0.02f, 0.14f));
        o[0] = 0.34f * lift * low * front * std::min(1.f, std::max(-1.f, p[0] / 0.14f)), o[1] = 0.10f * lift * front * mid, o[2] = lift * low * front * (1.f - 0.55f * over) - 0.35f * lift * over;
    }
    void underHands(const float* p, float* o) const {
        o[0] = o[1] = o[2] = 0;
        for (int i = 0; i < 8; ++i) {
            const Dent& h = hand[i];
            // (0.73.63) The body has a skin bone every 8-12 cm on the belly, so a 6 cm palm moved one bone, and all the skin on it with it: the
            // whole belly wobbled away. As wide as the bones lie, the ones under the hand go in and the ring round it comes up (it was a few
            // per cent of a hand there): the nearest the bones can come to the skin closing round the hand
            const float wide = i < 2 ? 0.080f : 0.095f, ring = i < 2 ? 0.135f : 0.14f, swell = i < 2 ? 0.75f * byType(h.type, 0.60f, 1.30f) : 0.40f;  // (0.73.0: Belly Type)  // (a palm: narrow and deep, the fat comes up round it; 0.47.0)
            if (std::fabs(h.d) < 0.0001f) continue;
            const float v[3] = {p[0] - h.at[0], p[1] - h.at[1], p[2] - h.at[2]}, in = v[0] * h.out[0] + v[1] * h.out[1] + v[2] * h.out[2];
            const float t2 = std::max(0.f, v[0] * v[0] + v[1] * v[1] + v[2] * v[2] - in * in), near2 = ease(in, -0.20f, -0.06f);
            const float g = std::exp(-t2 / (2.f * wide * wide)), u = t2 / (2.f * ring * ring), rim = swell * u * std::exp(1.f - u) * (1.f - g);
            for (int a = 0; a < 3; ++a) o[a] += near2 * (h.out[a] * h.d * (rim - g) + h.drag[a] * g * std::min(1.f, std::max(0.f, h.d / 0.010f)));
            o[2] += near2 * h.rise * g * h.d;
        }
    }
    // ---- 0.46.0 ----
    // How far out the body is at this height; above the belly it narrows to the ribs (the rows end a hand above the navel)
    static float body(const arms::Surface& s, float a, float h) {
        const float d = s.out(a, h), t = ease(h, 0.115f, 0.24f), ribs = 0.115f + 0.035f * std::fabs(std::sin(a));
        return d * (1.f - t) + std::min(d, ribs) * t;
    }
    // (0.73.74) One part of an arm (A to B) against the body all round, front included: where and how deep it is in, the way out. The user:
    // "If the character aims, their arm sometimes clip into the geometry... the arm would squish into the geometry instead". The arm stays
    // where the game has it (aiming is the game's); the body under it gives way. r0, r1: how thick it is at each end. False: it doesn't touch
    static bool segment(const arms::Surface& s, const float A[3], const float B[3], float r0, float r1, float t0, float* at, float* out, float* deep) {
        float all = 0, most = 0, w[3] = {};
        for (int a = 0; a < 3; ++a) at[a] = 0;
        for (int i = 0; i < 5; ++i) {
            const float t = t0 + (1.f - t0) * float(i) / 4.f, r = r0 + (r1 - r0) * t;
            float q[3];
            for (int a = 0; a < 3; ++a) q[a] = A[a] + (B[a] - A[a]) * t;
            if (q[2] > 0.30f || q[2] < -0.20f) continue;
            const float an = std::atan2(q[0], q[1]), d = std::sqrt(q[0] * q[0] + q[1] * q[1]), b = body(s, an, q[2]);
            const float in = std::min(0.16f, std::max(0.f, b + r - d)) * ease(q[2], -0.20f, -0.10f) * (1.f - ease(q[2], 0.20f, 0.30f));
            if (in <= 0) continue;
            most = std::max(most, in), all += in * in;
            at[0] += in * in * b * std::sin(an), at[1] += in * in * b * std::cos(an), at[2] += in * in * q[2];
            w[0] += in * in * std::sin(an), w[1] += in * in * std::cos(an);
        }
        if (!(all > 0)) return false;
        for (int a = 0; a < 3; ++a) at[a] /= all;
        const float l = std::sqrt(w[0] * w[0] + w[1] * w[1]);
        if (!(l > 1e-6f)) return false;
        out[0] = w[0] / l, out[1] = w[1] / l, out[2] = 0, *deep = most;
        return true;
    }
    // An arm along the body: its points pressed into the side. Finds where and how deep; pen: how deep the upper arm alone. False: it doesn't touch
    static bool arm(const arms::Surface& s, const float S[3], const float E[3], const float W[3], float fat, float* at, float* out, float* deep, float* upper) {
        float all = 0, most = 0;
        *upper = 0;
        for (int a = 0; a < 3; ++a) at[a] = 0;
        for (int i = 0; i < 7; ++i) {
            const bool up = i < 3;
            const float t = up ? 0.45f + 0.25f * float(i) : 0.08f + 0.22f * float(i - 3), r = up ? 0.044f + 0.016f * fat : 0.042f - 0.014f * t;
            float q[3];
            for (int a = 0; a < 3; ++a) q[a] = up ? S[a] + (E[a] - S[a]) * t : E[a] + (W[a] - E[a]) * t;
            if (q[2] > 0.30f || q[2] < -0.20f) continue;
            const float a = std::atan2(q[0], q[1]), d = std::sqrt(q[0] * q[0] + q[1] * q[1]), b = body(s, a, q[2]);
            const float in = std::min(0.08f, std::max(0.f, b + r - d)) * ease(q[2], -0.20f, -0.10f) * (1.f - ease(q[2], 0.20f, 0.30f));
            if (in <= 0) continue;
            if (up) *upper = std::max(*upper, in);
            most = std::max(most, in), all += in * in;
            at[0] += in * in * b * std::sin(a), at[1] += in * in * b * std::cos(a), at[2] += in * in * q[2];
        }
        if (!(all > 0)) return false;
        for (int a = 0; a < 3; ++a) at[a] /= all;
        const float l = std::sqrt(at[0] * at[0] + at[1] * at[1]);
        if (!(l > 0.03f)) return false;
        out[0] = at[0] / l, out[1] = at[1] / l, out[2] = 0, *deep = most;
        return true;
    }
    // A counter, a table or a wall as an edge (0.52.0): solid from `at` on along the level way n, up to `top`. How deep a ball (c, r) is in it, and the way out: up over
    // the top, back off the face, or off the edge. The way turns evenly from one to the other round a point inside, so that nothing jumps as the ball goes over the edge
    static float offEdge(const float* n, float at, float top, const float* c, float r, float* out) {
        const float s = c[0] * n[0] + c[1] * n[1] - at, z = c[2] - top, k = 0.7f * r;  // (beyond the edge, above the top)
        auto clear = [](float x, float y) { return x <= 0 && y >= 0 ? std::sqrt(x * x + y * y) : x > 0 && y >= 0 ? y : x <= 0 ? -x : -std::min(x, -y); };
        out[0] = out[1] = out[2] = 0;
        if (clear(s, z) >= r) return 0;
        float back = std::max(0.f, k - s) + std::max(0.f, -z - k), up = std::max(0.f, z + k) + std::max(0.f, s - k);
        const float l = std::sqrt(up * up + back * back);
        if (l > 1e-4f) up /= l, back /= l;
        else up = 1.f, back = 0;
        float deep = 0;
        for (int i = 0; i < 24 && deep < 0.5f; ++i) {
            const float left = r - clear(s - back * deep, z + up * deep);
            if (left < 0.0003f) break;
            deep += left;
        }
        out[0] = -n[0] * back, out[1] = -n[1] * back, out[2] = up;
        return deep;
    }
    // A breast as a ball (c, r) above the belly: how far it has to rise to lie on it
    static float onBelly(const arms::Surface& s, const float* c, float r) {
        float most = 0;
        for (int i = 0; i < 4; ++i) {
            const float f = 0.45f * float(i), q[3] = {c[0], c[1] + r * std::sin(f), c[2] - r * std::cos(f)}, a = std::atan2(q[0], q[1]), d = std::sqrt(q[0] * q[0] + q[1] * q[1]);
            float was = body(s, a, q[2]) - d;
            if (was <= 0) continue;
            float lift = 0.18f;
            for (int j = 1; j <= 18; ++j) {
                const float now = body(s, a, q[2] + 0.01f * float(j)) - d;
                if (now <= 0) { lift = 0.01f * (float(j) - 1.f + was / std::max(1e-4f, was - now)); break; }
                was = now;
            }
            most = std::max(most, lift);
        }
        return most;
    }
    // How far a breast is lifted, of how deep it seems to lie in the belly. Standing that is nearly the same all the time, and the body is made for it: learnt, and only
    // what comes on top counts (0.47.0; before, the guess itself lifted them by 7 cm). calm: standing upright
    float lifted(int i, float deep, bool calm, float dt) {
        if (!std::isfinite(deep)) return 0;
        if (usual[i] < 0) usual[i] = deep;
        else if (calm) usual[i] += (deep - usual[i]) * (1.f - std::exp(-dt / 1.5f));
        return 0.040f * std::tanh((std::min(0.006f, 0.12f * usual[i]) + 0.60f * std::max(0.f, deep - usual[i])) / 0.040f);  // (0.51.0: it eases into its most; until then it stopped dead at 35 mm)
    }
    // A breast as a ball (c, r) off a whole arm (0.55.0): upper arm, forearm and hand one after the other, each from where the last has left it. own: the arm of its own side, whose
    // upper part always lies near. push: added to; returns how deep it was in all. An arm right through the middle says nothing about the way out: there it fades
    static float offLimb(const float J[3][3], const float* c, float r, float fat, bool own, float* push) {
        float H[3], l = 0, all = 0;
        for (int a = 0; a < 3; ++a) H[a] = J[2][a] - J[1][a], l += H[a] * H[a];
        l = std::sqrt(l);
        if (!(l > 0.10f && l < 0.45f)) return 0;
        for (int a = 0; a < 3; ++a) H[a] = J[2][a] + H[a] * 0.09f / l;
        const float* E[4] = {J[0], J[1], J[2], H};
        const float thick0[3] = {0.044f + 0.012f * fat, 0.038f + 0.006f * fat, 0.030f}, thick1[3] = {0.040f + 0.008f * fat, 0.028f + 0.002f * fat, 0.026f}, gain[3] = {own ? 0.60f : 0.85f, 0.90f, 0.90f};
        for (int i = 0; i < 3; ++i) {
            float u[3], q[3], l2 = 0, t = 0, d = 0, way[3];
            for (int a = 0; a < 3; ++a) q[a] = c[a] + push[a], u[a] = E[i + 1][a] - E[i][a], l2 += u[a] * u[a], t += (q[a] - E[i][a]) * u[a];
            t = std::min(1.f, std::max(i == 0 ? 0.25f : 0.f, t / std::max(1e-4f, l2)));
            for (int a = 0; a < 3; ++a) way[a] = q[a] - E[i][a] - u[a] * t, d += way[a] * way[a];
            d = std::sqrt(d);
            const float R = r + thick0[i] + (thick1[i] - thick0[i]) * t, in = std::max(0.f, R - d) * ease(d, 0.f, 0.45f * R);
            if (!(in > 0 && d > 1e-4f)) continue;
            all += in;
            for (int a = 0; a < 3; ++a) push[a] += gain[i] * in * way[a] / d;
        }
        return all;
    }
    // Off both arms, eased. c: right, ahead, up from the pelvis; much: the slider
    // (0.73.78) rad: the breast's own size along right, ahead and up (an ellipsoid from Breast Upper, Front and Bottom; nullptr: the ball r).
    // The arms are taken into the space where it is the ball r, pushed off there, and the push brought back. more: how much of last frame's
    // gesture (limbMore) is still so this frame: the gun up, or her sitting, takes ours off the arm at once, and the chest knew it a frame late.
    void arms2(int i, const float* c, float r, float fat, float much, float dt, const float* rad = nullptr, float more = 1.f) {
        float to[3] = {}, deep = 0, sc[3] = {1.f, 1.f, 1.f};
        if (rad) for (int a = 0; a < 3; ++a) sc[a] = std::isfinite(rad[a]) ? std::min(1.6f, std::max(0.5f, r / std::max(0.02f, rad[a]))) : 1.f;
        if (!std::isfinite(more)) more = 1.f;
        more = std::min(1.f, std::max(0.f, more));
        if (much > 0 && std::isfinite(c[0] + c[1] + c[2])) for (int k = 0; k < 2; ++k) if (limbOk[k]) {
            float J[3][3];
            const float cs[3] = {c[0] * sc[0], c[1] * sc[1], c[2] * sc[2]};
            for (int j = 0; j < 3; ++j) for (int a = 0; a < 3; ++a) J[j][a] = (limb[k][j][a] + more * limbMore[k][j][a]) * sc[a];
            // (0.73.63) 1 cm further out than the breast itself, so a fast arm meets it a frame earlier
            deep = std::max(deep, offLimb(J, cs, r + 0.010f, fat, k == i, to));
        }
        for (int a = 0; a < 3; ++a) to[a] /= sc[a];
        const float lean2 = std::min(1.f, much), l = std::sqrt(to[0] * to[0] + to[1] * to[1] + to[2] * to[2]);
        if (l > 1e-5f) { const float s = 0.080f * std::tanh(l * much / 0.080f) / l; for (float& q : to) q *= s; }  // (0.73.63: up to 8 cm, was 6.5)
        if (to[1] < 0) to[1] = -0.045f * std::tanh(-to[1] / 0.045f);  // (the ribs are behind it: there it is pressed flat instead; 0.73.74: 4.5 cm back, was 2.8, so a forearm across the chest flattens it rather than passing through)
        // (0.73.63) It kept up with an arm at 0.8 m/s only, eased over 60 ms (the user: "the physics can't keep up with the animation and the
        // arm clips through"): the game's arms move at 2-4 m/s. Now 4 m/s out of the way, eased over 25 ms; coming back stays slow and soft.
        const float flatTo = ease(deep, 0.015f, 0.075f) * lean2;
        for (int a = 0; a < 3; ++a) {
            const bool away = std::fabs(to[a]) > std::fabs(onArm[i][a]);
            const float gg = 1.f - std::exp(-dt / (away ? 0.025f : 0.06f)), most = (away ? 4.0f : 0.8f) * dt;
            onArm[i][a] += std::min(most, std::max(-most, (to[a] - onArm[i][a]) * gg));
            if (!std::isfinite(onArm[i][a])) onArm[i][a] = 0;
        }
        armFlat[i] += (flatTo - armFlat[i]) * (1.f - std::exp(-dt / 0.035f));
        if (!std::isfinite(armFlat[i]) || armFlat[i] < 0.001f) armFlat[i] = 0;
    }
    // The thighs: apart: how far their middles are from each other now. Passing each other they press each other out; what is always so shows only a little
    void thighs(float apart, float much, float dt) {
        const float in = std::min(0.12f, std::max(-0.05f, thick[0] + thick[1] - apart));
        if (!legsOk) legsWas = in, legsOk = true;
        if (!(dt > 0)) return;
        legsWas += (in - legsWas) * (1.f - std::exp(-dt / 1.5f));
        const float to = in <= 0 ? 0.f : std::min(0.022f, std::min(0.006f, 0.10f * in) + 0.45f * std::max(0.f, in - legsWas)) * much;
        legs += (to - legs) * (1.f - std::exp(-dt / 0.05f));
    }
    // Something straight ahead: gap: how far it is, at the three heights (kWallUp)
    static constexpr float kWallUp[3] = {-0.05f, 0.05f, 0.15f};
    // (0.73.63) Pressed much more (the user: it was "too forgiving"): it starts 6 cm before the belly gets there (was 3 cm: the game keeps
    // the body off walls, so the belly seldom reached), gives way 1.8 times what is in the way (was 1.35), and as far as 17 cm (was 13 cm)
    void ahead(const arms::Surface& s, const float* gap, float much, float dt, float gain = 1.8f, float margin = 0.060f, float most = 0.17f) {
        const float g = 1.f - std::exp(-dt / 0.14f);
        wallReach += (std::max(0.12f, s.out(0.f, 0.02f)) - wallReach) * g;
        // The game keeps the body itself off walls, so that only a belly further out than the rest gets there: clothes count, and what touches gives way well (0.47.0)
        for (int i = 0; i < 3; ++i) {
            const float reach = body(s, 0.f, kWallUp[i]);
            front[i] += (reach - front[i]) * g, wall[i] += (std::min(most, gain * std::max(0.f, reach + margin - gap[i]) * much) - wall[i]) * g;
        }
    }
    void noWall(float dt) { for (float& q : wall) q = q < 0.0002f ? 0.f : q * std::exp(-dt / 0.14f); }
    static float over(float x) { x /= 0.018f; return 0.018f * (x > 12.f ? x : x < -12.f ? 0.f : std::log1p(std::exp(x))); }  // what of x is above 0, with a soft edge
    void onWall(const float* p, float* o) const {
        const float t = std::min(2.f, std::max(0.f, (p[2] - kWallUp[0]) / 0.10f));
        auto mix = [&](const float* q) { return t < 1.f ? q[0] + (q[1] - q[0]) * t : q[1] + (q[2] - q[1]) * (t - 1.f); };
        const float w = mix(wall), reach = mix(front);
        o[0] = o[1] = o[2] = 0;
        if (w < 0.0002f) return;
        const float low = ease(p[2], -0.20f, -0.06f), in = (over(p[1] - reach + w) - over(p[1] - reach)) * low, g = w * low * ease(p[1], -0.02f, 0.6f * reach);  // flat where it touches; what is pressed away goes to the sides, up and down
        o[0] = 0.85f * g * std::min(1.f, std::max(-1.f, p[0] / 0.12f)), o[1] = -in, o[2] = 0.45f * g * std::min(1.f, std::max(-1.f, (p[2] - 0.03f) / 0.07f));  // (0.73.63: wider, 0.70 and 0.35)
    }
    // reach, gap: how far the body goes that way, how far the thing is; most: the furthest it presses in
    void lean(int i, const float* n, float reach, float gap, float much, float most, float dt) {
        Flat& f = flat[i];
        const float g = 1.f - std::exp(-dt / 0.10f);
        if (f.w < 0.0005f) memcpy(f.n, n, 12), f.reach = reach;
        else for (int a = 0; a < 3; ++a) f.n[a] += (n[a] - f.n[a]) * g;
        f.reach += (reach - f.reach) * g, f.w += (std::min(most, std::max(0.f, reach - gap) * much) - f.w) * g;
        if (f.w < 0.0002f) f.w = 0;
    }
    void onFlats(const float* p, float* o) const {
        o[0] = o[1] = o[2] = 0;
        for (const Flat& f : flat) {
            if (f.w < 0.0002f) continue;
            const float s = p[0] * f.n[0] + p[1] * f.n[1] + p[2] * f.n[2], in = over(s - f.reach + f.w) - over(s - f.reach), g = 0.45f * f.w * ease(s, 0.f, 0.7f * f.reach);
            for (int a = 0; a < 3; ++a) {
                const float side = p[a] - s * f.n[a];
                o[a] += -f.n[a] * in + g * std::min(1.f, std::max(-1.f, side / 0.14f));
            }
        }
        if (settle > 0.0002f) {  // lying: wider, flatter, and lower
            const float s = p[0] * down[0] + p[1] * down[1] + p[2] * down[2];
            for (int a = 0; a < 2; ++a) o[a] += settle * std::min(1.f, std::max(-1.f, (p[a] - s * down[a]) / 0.15f));
            const float sink = 0.9f * settle * ease(-s, -0.02f, 0.16f);  // what lies on top comes down
            for (int a = 0; a < 3; ++a) o[a] += down[a] * sink;
        }
    }
    // The crease: in at the height of the bend, a roll above it and one below
    void onFold(const float* p, float* o) const {
        o[0] = o[1] = o[2] = 0;
        if (fold < 0.0002f) return;
        auto hill = [&](float at, float wide) { const float x = (p[2] - at) / wide; return std::exp(-0.5f * x * x); };
        // (0.73.68) The user: "I couldn't see any difference." The crease was 2.6 cm wide (one sigma) and the rolls 3.5-4.5 cm, but the
        // belly's skin bones are 8-12 cm apart: no bone sat in the crease, and the rolls' pull and the crease's push cancelled on the bones
        // between. Now each is about as wide as the bones are apart, so the bones on the crease go in and those above and below come out.
        const float f = fold * ease(p[1], 0.f, 0.09f), up = hill(0.175f, 0.055f), low = hill(-0.005f, 0.06f);
        o[1] = f * (0.65f * up + 0.70f * low - hill(0.085f, 0.05f)), o[2] = f * (0.35f * low - 0.40f * up);
    }
    // Where something round (r) can stand on the belly (0.48.0; any belly that shows, 0.49.2). U: the world's way up as the body sees it, H: level ahead; in: how far something ahead (the
    // wheel) has pressed it in. out: how far ahead of the pelvis and how high, level; slope: how much the belly falls off to the front there (steep: a hand has to hold it). False: no belly to speak of
    static bool shelf(const arms::Surface& s, const float* U, const float* H, float r, float in, float* y, float* z, float* slope) {
        constexpr int N = 16;
        float Y[N], Z[N], front = -1, least = 9.f;
        int tip = 0;
        for (int i = 0; i < N; ++i) {
            const float h = -0.04f + 0.02f * float(i), b = body(s, 0.f, h);
            Y[i] = b * H[1] + h * H[2], Z[i] = b * U[1] + h * U[2];
            if (i < N - 2 && Y[i] > front) front = Y[i], tip = i;
            if (i >= tip) least = std::min(least, Y[i]);
        }
        for (int i = tip; i < N; ++i) least = std::min(least, Y[i]);
        if (!(front - least > 0.016f)) return false;
        auto top = [&](float at, float* o) {
            for (int i = tip; i + 1 < N; ++i) if ((Y[i] - at) * (Y[i + 1] - at) <= 0) { const float d = Y[i + 1] - Y[i]; *o = Z[i] + (Z[i + 1] - Z[i]) * (std::fabs(d) > 1e-5f ? (at - Y[i]) / d : 0.f); return true; }
            return false;
        };
        float best = 1e9f;
        for (int i = 0; i < 12; ++i) {
            const float at = front - in - r - 0.004f - 0.010f * float(i);
            float a, b, c;
            if (!top(at, &b)) continue;
            const bool A = top(at + r, &a), B = top(at - r, &c);  // (a small belly is shorter than the thing: one edge of it is enough)
            if (!A && !B) continue;
            if (!A) a = b - (c - b);
            if (!B) c = b + (b - a);
            const float fall = std::min(1.40f, std::atan2(c - a, 2.f * r)), cost = std::max(0.f, fall - 0.45f) + 0.04f * float(i) + (A && B ? 0.f : 0.10f);
            if (cost < best) best = cost, *y = at, *z = b + (0.25f + 0.20f * ease(fall, 0.7f, 1.2f)) * std::min(0.08f, std::max(0.f, c - b)), *slope = std::max(0.f, fall);
        }
        if (best > 1e8f) {  // hardly a belly: against it, held
            const float at = front - in + 0.35f * r;
            float b;
            *y = at, *z = top(front - 0.012f, &b) ? b : Z[tip], *slope = 1.40f;
        }
        return true;
    }
    // How far the belly has to be lifted to lie on the thighs. H, K: hip and knee of each side (left, right); r: how thick the thighs are; p: points of the belly
    static void need(const float H[2][3], const float K[2][3], const float* r, const float (*p)[3], int n, float* left, float* right) {
        float most[2] = {};
        for (int s = 0; s < 2; ++s) {
            float u[3] = {K[s][0] - H[s][0], K[s][1] - H[s][1], K[s][2] - H[s][2]};
            const float l = std::sqrt(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]);
            if (!(l > 0.2f && l < 0.8f)) continue;
            for (float& q : u) q /= l;
            float up[3] = {-u[2] * u[0], -u[2] * u[1], 1.f - u[2] * u[2]};
            const float ul = std::sqrt(up[0] * up[0] + up[1] * up[1] + up[2] * up[2]);
            if (ul < 0.45f) continue;  // (the thighs hang down: nothing to rest on)
            for (float& q : up) q /= ul;
            const float ahead = ease(ul, 0.45f, 0.75f);
            for (int i = 0; i < n; ++i) {
                const float v[3] = {p[i][0] - H[s][0], p[i][1] - H[s][1], p[i][2] - H[s][2]}, t = v[0] * u[0] + v[1] * u[1] + v[2] * u[2], y = v[0] * up[0] + v[1] * up[1] + v[2] * up[2];
                const float x2 = std::max(0.f, v[0] * v[0] + v[1] * v[1] + v[2] * v[2] - t * t - y * y), thick = r[s] * (1.f - 0.2f * std::min(1.f, std::max(0.f, t / l)));
                if (x2 >= thick * thick) continue;
                const float in = std::min(0.16f, std::max(0.f, std::sqrt(thick * thick - x2) - y - 0.012f)) * ease(t, 0.03f, 0.11f) * ease(y, -0.16f, -0.06f) * ahead;
                const int side = p[i][0] < -0.02f ? 0 : p[i][0] > 0.02f ? 1 : 2;
                if (side != 1) most[0] = std::max(most[0], in);
                if (side != 0) most[1] = std::max(most[1], in);
            }
        }
        *left = most[0], *right = most[1];
    }
};
