// Heavy Weight: what is worn on an arm goes with it (0.49.4). Watches, bracelets and rings are worked out from copies of the frame, as hair is, and
// those are made before the body is posed: an arm laid on the belly was only in the skeleton, and what is worn on it stayed where the
// game has the arm. As with the lean (LeanShare): the first to come, copy or pose, settles how a frame's arm stands, the other takes the same.
struct ArmShare {
    static constexpr int kB = 25, kF = 24;  // ten bones of the arm (Arm::b), fifteen of the fingers; frames remembered
    std::atomic_flag lock = ATOMIC_FLAG_INIT;  // around this memory only
    struct Got { float fore[4] = {}, hand[4] = {}, o[kB][4] = {}, g[kB][4] = {}; uint32_t mask = 0; double at = -1; bool posed = false, byCopy = false; } got[kF];
    int next = 0, bone[kB] = {};
    float aim[kB][4] = {}, raw[kB][4] = {}, w = 0;  // where the last pose wanted each bone, what the game had there, how far the hand is on its way
    uint32_t mask = 0;
    double last = -10, gap = 0.016;
    static bool same(const float* a, const float* b) { return memcmp(a, b, 16) == 0; }
    static void marks(float* q) { uint32_t b[3]; memcpy(b, q, 12); for (int a = 0; a < 3; ++a) b[a] = (b[a] & ~0xFFu) | kMark[a]; memcpy(q, b, 12); }
    Got* find(const float* fore, const float* hand, double now) {
        Got* best = nullptr;
        for (Got& x : got) if (x.at >= 0 && same(x.fore, fore) && same(x.hand, hand) && (!best || x.at > best->at)) best = &x;
        if (!best || now - best->at > 0.25 || (best->posed && now - best->at > std::min(0.04, std::max(0.006, gap * 0.5)))) return nullptr;  // (the same numbers in a later frame: an arm held still)
        return best;
    }
    Got* add(const float* fore, const float* hand, double now) {
        Got& x = got[next];
        next = (next + 1) % kF, x = Got{};
        memcpy(x.fore, fore, 16), memcpy(x.hand, hand, 16), x.at = now;
        return &x;
    }
    // A pose begins: what a copy of this frame was given already, if one came first.
    bool begins(const float* fore, const float* hand, float o[kB][4], uint32_t& has, double now) {
        LeanShare::Hold h(lock);
        const double gone = now - last;
        if (gone > 0.004) { if (gone < 0.2) gap += (gone - gap) * 0.1; last = now; }
        Got* x = find(fore, hand, now);
        if (!x || !x->byCopy) return false;
        memcpy(o, x->o, sizeof x->o), has = x->mask;
        if (!x->posed) x->posed = true, x->at = now;
        return true;
    }
    // A pose is done: shown, as it was wanted, as the game had it; which bones (0: the arm is the game's again).
    void ends(const int* b, const float shown[kB][4], const float want[kB][4], const float game[kB][4], uint32_t m, float way, double now) {
        LeanShare::Hold h(lock);
        memcpy(bone, b, sizeof bone), memcpy(aim, want, sizeof aim), memcpy(raw, game, sizeof raw), mask = m, w = way;
        if (!m || find(game[2], game[3], now)) return;
        Got* x = add(game[2], game[3], now);
        memcpy(x->o, shown, sizeof x->o), memcpy(x->g, game, sizeof x->g), x->mask = m, x->posed = true;
    }
    // A copy: q as the bones are in it, has: which are. 0 as it is, 1 o is ours, 2 ours already, 3 o is the game's.
    int copied(bool toWork, bool fromWork, const float q[kB][4], uint32_t has, float o[kB][4], uint32_t& m, double now) {
        LeanShare::Hold h(lock);
        if (now - last > 0.3 || (has & 12u) != 12u) return 0;
        for (Got& x : got)
            if (x.at >= 0 && (x.mask & 4u) && same(x.o[2], q[2]) && !same(x.o[2], x.g[2])) {
                if (!toWork) return 2;
                memcpy(o, x.g, sizeof x.g), m = x.mask;
                return 3;
            }
        if (toWork || !fromWork || !mask) return 0;
        const float by = std::fabs(q[2][0] * raw[2][0] + q[2][1] * raw[2][1] + q[2][2] * raw[2][2] + q[2][3] * raw[2][3]);
        if (!(by > 0.9f && by < 1.1f)) return 0;
        Got* x = find(q[2], q[3], now);
        if (!x) {
            x = add(q[2], q[3], now), x->byCopy = true;
            for (int j = 0; j < kB; ++j) {
                if (!(mask & has & (1u << j)) || !unit(q[j]) || !unit(aim[j]) || !unit(raw[j])) continue;
                // on its way the arm goes on from the game's, there it is where it was: the pose shows the same, a frame later than it would
                const float inv[4] = {-raw[j][0], -raw[j][1], -raw[j][2], raw[j][3]};
                float d[4], r[4];
                LeanShare::mul(aim[j], inv, d), LeanShare::mul(d, q[j], r), arms::one(r);
                arms::blend(r, aim[j], w, r);
                if (j == 1 && marked(aim[1])) marks(r);  // (or Arms Out turns it again in the next copy)
                memcpy(x->o[j], r, 16), memcpy(x->g[j], q[j], 16), x->mask |= 1u << j;
            }
        }
        memcpy(o, x->o, sizeof x->o), m = x->mask & has;
        return m ? 1 : 0;
    }
    void idle() { LeanShare::Hold h(lock); mask = 0; }  // nothing of ours is shown
    void anew() {
        LeanShare::Hold h(lock);
        for (Got& x : got) x = Got{};
        mask = 0, next = 0, last = -10, gap = 0.016, w = 0;
    }
};
std::atomic<int> g_armIn[4] = {};  // for the log: put into a copy, there already, taken out; poses with their copies' arm
