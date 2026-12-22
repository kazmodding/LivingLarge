// Heavy Weight: hips, butt and thighs pressed flat on a seat (0.38.0), inside namespace cfit. Only arithmetic, so that it can be tried outside the game.
// Each side is a soft weight on a spring: it spreads as they sit down, goes too far, comes back and settles; bumps press it out again, and a car's
// bends and brakes push it along. The skin and the clothes over it are all stretched by the same field about the middle of the seat, so that nothing
// comes through anything: wider, flatter, and the butt a little further back.
struct Seat {
    float s[2] = {}, v[2] = {};    // left, right: how far it has spread (1: all of it at 100 %)
    float o[2] = {}, ov[2] = {};   // pushed to the right, ahead (metres)
    float was = 0;
    // sit: 0-1, how far they sit; much: how much there is to spread; dV: what the body's speed changed by, to the right, ahead and up (m/s)
    void step(float dt, float sit, float much, const float* dV) {
        if (!(dt > 0)) return;
        const float to = sit * much, soft = std::min(1.f, much);
        if (sit > 0.5f && was <= 0.5f) for (float& q : v) q += 4.5f * much;  // the weight arrives
        was = sit;
        const bool feels = sit > 0.3f && std::isfinite(dV[0] + dV[1] + dV[2]);
        auto lim = [](float x, float m) { return std::min(m, std::max(-m, x)); };
        if (feels) {
            for (float& q : v) q += 2.2f * soft * lim(dV[2], 1.5f);
            for (int a = 0; a < 2; ++a) ov[a] -= 0.16f * soft * lim(dV[a], 1.5f);
        }
        const int n = std::max(1, int(std::ceil(dt * 240.f)));
        const float h = dt / n;
        for (int i = 0; i < n; ++i) {
            for (int k = 0; k < 2; ++k) {
                const float om = 6.2831853f * (2.0f - 0.5f * soft) * (k ? 1.06f : 1.f), z = sit > 0.3f ? 0.16f : 0.35f;
                v[k] += (-om * om * (s[k] - to) - 2.f * z * om * v[k]) * h, s[k] += v[k] * h;
            }
            for (int a = 0; a < 2; ++a) {
                const float om = 6.2831853f * 1.7f;
                ov[a] += (-om * om * o[a] - 2.f * 0.17f * om * ov[a]) * h, o[a] += ov[a] * h;
            }
        }
        for (int k = 0; k < 2; ++k) {
            const float lo = -0.15f * much, hi = 1.6f * std::max(much, 0.05f);
            if (s[k] < lo) s[k] = lo, v[k] = std::max(0.f, v[k]);
            if (s[k] > hi) s[k] = hi, v[k] = std::min(0.f, v[k]);
        }
        for (int a = 0; a < 2; ++a) if (std::fabs(o[a]) > 0.045f) o[a] = lim(o[a], 0.045f), ov[a] = 0;
        if (!std::isfinite(s[0] + s[1] + v[0] + v[1] + o[0] + o[1] + ov[0] + ov[1])) { const Seat fresh; *this = fresh; }
    }
    bool any() const { return std::fabs(s[0]) + std::fabs(s[1]) + 20.f * (std::fabs(o[0]) + std::fabs(o[1])) > 0.004f; }
    // How much larger along right, ahead and up. butt: else a thigh (which doesn't get longer)
    static void grow(float by, bool butt, float* g) { g[0] = 0.28f * by, g[1] = (butt ? 0.16f : 0.f) * by, g[2] = -0.10f * by; }
    // How far a place goes. p: from the middle of the two hip joints, right, ahead, up (metres)
    void move(const float* p, float by, bool butt, float share, float* out) const {
        float g[3];
        grow(by, butt, g);
        auto lim = [](float x, float m) { return std::min(m, std::max(-m, x)); };
        out[0] = (g[0] * lim(p[0], 0.30f) + o[0]) * share, out[1] = (g[1] * lim(p[1], 0.30f) + o[1]) * share, out[2] = g[2] * lim(p[2] + 0.10f, 0.30f) * share;  // (the seat: 10 cm below the joints)
    }
};
