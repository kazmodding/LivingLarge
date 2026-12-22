// Living Large: the wristwatch goes with the arm (0.49.5). A watch has bones of its own, Watch_Root with its case, strap and buckle, and Watch_Root hangs on
// the skeleton's root: the game puts it where the wrist is (Watch_L_Wrist or Watch_R_Wrist) and only then is the body posed here, so an arm moved
// by us left it in the air. Seen in the running game, 2026-12-19. How it lies on the wrist is taken before anything is moved, and given back after.
struct Watch {
    static constexpr float kOn = 0.035f;  // metres: no further from the wrist's bone than this is it worn there
    int side = -1;                        // the wrist it is on
    float r[7] = {0, 0, 0, 1, 0, 0, 0};   // how it lies on that wrist's bone: rotation, place
    float off = 0;                        // for the log: how far it would have been left behind (metres)
    static void rel(const float* a, const float* b, float* o) {  // b as a sees it
        const float inv[4] = {-a[0], -a[1], -a[2], a[3]}, v[3] = {b[4] - a[4], b[5] - a[5], b[6] - a[6]};
        quatMul(inv, b, o), rotate(inv, v, o + 4);
    }
    static void on(const float* a, const float* r, float* o) {
        quatMul(a, r, o), rotate(a, r + 4, o + 4);
        for (int i = 0; i < 3; ++i) o[4 + i] += a[4 + i];
    }
    static float len(const float* v) { return std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }
    // Before: the watch and both wrists as the game has them (object space); moved: an arm is ours at the moment.
    // True: it is worn. (Away from both wrists with no arm of ours: taken off, or the game moves it; left alone)
    bool before(const float* w, const float* const wrist[2], bool moved) {
        if (!unit(w)) return false;
        float best[7], d = kOn;
        int is = -1;
        for (int i = 0; i < 2; ++i) {
            float x[7];
            if (!wrist[i] || !unit(wrist[i])) continue;
            rel(wrist[i], w, x);
            if (len(x + 4) < d) d = len(x + 4), is = i, memcpy(best, x, sizeof x);
        }
        if (is >= 0) side = is, memcpy(r, best, sizeof r);
        else if (!moved) side = -1;
        return side >= 0;
    }
    // After: the wrist and the parent of the watch as they are now; l: the watch's own rotation and place, set anew. True: it had to move.
    bool after(const float* wrist, const float* parent, float* l) {
        if (!unit(wrist) || !unit(parent)) return false;
        float at[7], o[7], had[7];
        on(wrist, r, at), arms::one(at), rel(parent, at, o), arms::one(o), memcpy(had, l, 28);
        const float d[3] = {o[4] - had[4], o[5] - had[5], o[6] - had[6]};
        off = len(d);
        if (!std::isfinite(off) || !unit(o) || (off < 1e-5f && quatFar(o, had) < 1e-6f)) return false;
        memcpy(l, o, 28);
        return true;
    }
};
std::atomic<float> g_watchOff{0.f};  // for the log: the furthest
std::atomic<int> g_watchSide{-1};
