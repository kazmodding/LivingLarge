// Living Large: the weight going from one leg to the other on the spot (0.50.9), inside namespace cfit. From the pose, only arithmetic, so that it can be
// tried outside the game. Until 0.50.8 only feet passing each other counted; shifting about, both feet stay where they are and the hips go over one of them.
struct Shift {
    double t = -10;
    float bal = 0, mean = 0, own = 0, ownTo = 0, spot = 0, sig = 0;  // bal: the hips between the feet, -1 over the left, 1 over the right; own: ours, when tired of standing
    double next = -1;
    int turns = 0;
    // hips, left, right: metres to the body's right. on: on the spot, 0-1. tired: of standing, 0-1. -> -1 all on the left leg, 1 all on the right
    float step(double now, float hips, float left, float right, float on, float tired) {
        const float dt = float(now - t);
        if (dt >= 0 && dt < 0.002f) return sig;  // (the same frame again)
        t = now;
        const float half = std::max(0.09f, 0.5f * std::fabs(right - left)), raw = (hips - 0.5f * (left + right)) / half;
        const float to = std::isfinite(raw) ? std::min(1.2f, std::max(-1.2f, raw)) : 0.f;
        if (!(dt > 0 && dt < 0.3f)) { bal = mean = to, own = ownTo = spot = sig = 0, next = -1; return 0; }
        auto k = [&](float tau) { return 1.f - std::exp(-dt / tau); };
        bal += (to - bal) * k(0.16f), mean += (bal - mean) * k(7.f), spot += (on - spot) * k(0.45f);
        // tired of standing: from one leg to the other by themselves, sooner and further the longer it lasts
        if (on > 0.5f && tired > 0.02f) {
            if (next < 0) next = now + 1.0;
            if (now >= next) {
                const float side = ownTo > 0 || (ownTo == 0 && bal > 0) ? -1.f : 1.f;
                ++turns, ownTo = side * (0.45f + 0.45f * tired), next = now + (8.0 - 4.0 * tired) * (1.0 + 0.25 * std::sin(turns * 2.4));
            }
        } else next = -1, ownTo = 0;
        own += (ownTo - own) * k(0.55f);
        const float a = 1.7f * (bal - 0.6f * mean), all = spot * std::tanh((std::fabs(a) > 0.10f ? a - (a > 0 ? 0.10f : -0.10f) : 0.f) + own);  // (the small sway of breathing is not a shift)
        sig += (all - sig) * k(0.12f);
        if (!std::isfinite(sig + bal + mean + own)) *this = Shift{};
        return sig;
    }
};
std::atomic<float> g_onSpot{0.f}, g_tiredStand{0.f}, g_shiftNow{0.f};
