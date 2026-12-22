// Cloth stretch (0.58.0): a top is one piece of cloth. Between the breasts it spans from one to the other instead of lying down in the middle, and
// below them it hangs towards the belly instead of going back in. The last thing done to the clothes in a frame, and only ever outwards, so the skin
// can't come through by it. Only arithmetic here, so that it can be tried outside the game (rotate and Keep are the file's own).
std::atomic<bool> g_spanOn{true};
std::atomic<float> g_spanMid{0.8f}, g_spanLow{0.5f};  // the menu's: across, and below
// (0.64.0) A crop top ends below the breasts, and the game leaves out the skin just under its hem. As the chest grows the top hangs forward off it
// and that missing skin shows in the gap (seen in game, 2026-12-21). On a crop top the lower rows are taken back towards the body instead of out.
std::atomic<float> g_hemIn{0.025f};  // the menu's, metres, at the full stage
std::atomic<float> g_spanDip{0.f}, g_spanGo{0.f}, g_spanHang{0.f};  // for the log: how far the middle lay back, how far it was brought, how far below
constexpr float kSpanMost = 0.07f;
struct SpanBone { int bone = -1, up = -1; Keep t; };
struct Span {
    // layers: the tops' own, what lies on them, the jackets' shell; levels: at the breasts, below them, at the belly (only read); middle, left, right
    SpanBone b[3][3][3];
    float ahead[3] = {}, high[3] = {}, much = 0;  // as the upper level's parent has them; much: fades in over the first stages
    bool ok = false, crop = false;
};
// P: a bone's place, rotation and size in the body's space; d: a bone's own numbers below its parent.
template <class Object, class Local> bool spanPose(Span& s, Object P, Local D, float mid, float low, float* said) {
    const float hem = s.crop ? std::min(kSpanMost, g_hemIn.load(std::memory_order_relaxed)) : 0.f;
    if (!s.ok || s.much <= 0 || (mid <= 0 && low <= 0 && hem <= 0)) return false;
    auto dot3 = [](const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
    auto place = [&](const SpanBone& b, float* o) {
        const float *p = P(b.up), *d = D(b.bone);
        if (!p || !d) return false;
        const float l[3] = {d[4] * p[8], d[5] * p[9], d[6] * p[10]};
        rotate(p, l, o);
        for (int a = 0; a < 3; ++a) o[a] += p[4 + a];
        return std::isfinite(o[0] + o[1] + o[2]);
    };
    float at[3][3][3], go[3][3] = {}, ahead[3], high[3];
    bool has[3][3];
    for (int v = 0; v < 3; ++v) for (int e = 0; e < 3; ++e) has[v][e] = place(s.b[0][v][e], at[v][e]);
    const float* up = P(s.b[0][0][0].up);
    if (!up || !has[0][0] || !has[0][1] || !has[0][2]) return false;
    rotate(up, s.ahead, ahead), rotate(up, s.high, high);
    {   // across: the middle up to the line between the sides
        float w[3], c[3];
        for (int a = 0; a < 3; ++a) w[a] = at[0][2][a] - at[0][1][a], c[a] = at[0][0][a] - at[0][1][a];
        const float l2 = dot3(w, w);
        if (!(l2 > 0.0025f && l2 < 0.25f)) return false;
        const float t = std::min(0.75f, std::max(0.25f, dot3(c, w) / l2)), dip = t * dot3(w, ahead) - dot3(c, ahead);
        go[0][0] = std::min(kSpanMost, std::max(0.f, dip) * mid * s.much);
        if (said) said[0] = dip, said[1] = go[0][0];
    }
    for (int e = 0; e < 3; ++e) {  // below: out to the line from the breast to the belly
        if (s.crop) {  // a crop top: its lower rows back towards the body, so its hem stays on the skin
            go[1][e] = has[1][e] ? -hem * s.much : 0.f, go[2][e] = has[2][e] ? -hem * s.much : 0.f;
            if (said) said[2] = std::max(said[2], -go[1][e]);
            continue;
        }
        if (!has[1][e] || !has[2][e]) continue;
        float w[3], c[3];
        for (int a = 0; a < 3; ++a) at[0][e][a] += ahead[a] * go[0][e], w[a] = at[2][e][a] - at[0][e][a], c[a] = at[1][e][a] - at[0][e][a];
        const float h = dot3(w, high);
        if (!(h < -0.04f)) continue;
        const float t = std::min(1.f, std::max(0.f, dot3(c, high) / h)), back = t * dot3(w, ahead) - dot3(c, ahead);
        go[1][e] = std::min(kSpanMost, std::max(0.f, back) * low * s.much);
        if (said) said[2] = std::max(said[2], go[1][e]);
    }
    bool wrote = false;
    for (int l = 0; l < 3; ++l)  // what lies over the top goes as the top does, so that neither comes through the other
        for (int v = 0; v < 3; ++v)
            for (int e = 0; e < 3; ++e) {
                SpanBone& b = s.b[l][v][e];
                if (std::fabs(go[v][e]) < 1e-5f || b.bone < 0) continue;
                const float* p = P(b.up);
                float* d = D(b.bone);
                if (!p || !d) continue;
                const float back[4] = {-p[0], -p[1], -p[2], p[3]}, m[3] = {ahead[0] * go[v][e], ahead[1] * go[v][e], ahead[2] * go[v][e]};
                float in[3], q[3];
                rotate(back, m, in);
                for (int a = 0; a < 3; ++a) q[a] = d[4 + a] + (std::fabs(p[8 + a]) > 0.05f ? in[a] / p[8 + a] : 0.f);
                const float far2 = (q[0] - d[4]) * (q[0] - d[4]) + (q[1] - d[5]) * (q[1] - d[5]) + (q[2] - d[6]) * (q[2] - d[6]);
                if (!(std::isfinite(far2) && far2 < 0.04f)) continue;
                memcpy(b.t.b, d + 4, 12), b.t.put(d + 4, q), wrote = true;
            }
    return wrote;
}
// First thing in a frame: without it, where the game hasn't posed the bone anew.
template <class Local> void spanBack(Span& s, Local D) {
    for (auto& l : s.b) for (auto& v : l) for (SpanBone& b : v)
        if (float* d = b.t.seen ? D(b.bone) : nullptr; d && !memcmp(d + 4, b.t.l, 12)) memcpy(d + 4, b.t.b, 12);
}

// ---- the whole region (0.58.0): what the mod moves one of a top's bones by, the ones around it follow, the nearer the more; so a jacket's chest goes
// as one instead of a single panel standing off. Only what the mod itself does counts, not the game's own shape.
std::atomic<float> g_joinMuch{0.8f}, g_joinFar{0.30f};  // the menu's: how much, how far around (metres)
std::atomic<float> g_joinGo{0.f};                        // for the log: the furthest a follower went
constexpr int kJoins = 72;
struct JoinBone { int up = -1; SpanBone b[3]; float at[3] = {}, out[3] = {}; };  // the top's own, on it, the shell; at: at rest, in the body's space; out: away from the body, as its parent has it
struct Join {
    int n = 0, mid = -1;  // mid: the bone whose directions count, and those as it has them: aside, back, up
    float axis[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    JoinBone j[kJoins];
};
inline float joinShare(const float* a, const float* b, float far_) {
    const float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2], d = std::sqrt(x * x + y * y + z * z);
    return d >= far_ || far_ <= 0 ? 0.f : 0.5f + 0.5f * std::cos(3.14159265f * d / far_);
}
// was: where each of the top's own bones lay before anything of ours in this frame (their local places).
template <class Object, class Local> bool joinPose(Join& s, const float (*was)[3], const bool* seen, Object P, Local D, float much, float far_, float* most) {
    if (s.n <= 0 || much <= 0) return false;
    float by[kJoins][3], len[kJoins];
    int src[kJoins], ns = 0;
    for (int i = 0; i < s.n; ++i) {
        const float *p = P(s.j[i].up), *d = D(s.j[i].b[0].bone);
        len[i] = 0, by[i][0] = by[i][1] = by[i][2] = 0;
        if (!p || !d || !seen[i]) continue;
        const float l[3] = {(d[4] - was[i][0]) * p[8], (d[5] - was[i][1]) * p[9], (d[6] - was[i][2]) * p[10]};
        rotate(p, l, by[i]);
        len[i] = std::sqrt(by[i][0] * by[i][0] + by[i][1] * by[i][1] + by[i][2] * by[i][2]);
        if (!(len[i] < 0.3f)) { len[i] = 0, by[i][0] = by[i][1] = by[i][2] = 0; continue; }
        if (len[i] > 0.0005f) src[ns++] = i;
    }
    const float* mid = P(s.mid);  // the trunk's own directions, so that it is the same bent over or lying down
    if (!mid || !ns) return false;
    float axis[3][3], along[kJoins][3];
    for (int x = 0; x < 3; ++x) rotate(mid, s.axis[x], axis[x]);
    for (int q = 0; q < ns; ++q) for (int x = 0; x < 3; ++x) along[q][x] = by[src[q]][0] * axis[x][0] + by[src[q]][1] * axis[x][1] + by[src[q]][2] * axis[x][2];
    bool wrote = false;
    for (int i = 0; i < s.n && ns; ++i) {
        const float *p = P(s.j[i].up);
        if (!p || !seen[i]) continue;
        float near_[kJoins];
        for (int q = 0; q < ns; ++q) near_[q] = joinShare(s.j[i].at, s.j[src[q]].at, far_);
        // In each direction of the trunk the strongest push from around counts, what two sides push against one another cancels out, and what the
        // bone already has itself isn't added again. (No averages: many small pushes would water down the large one.)
        float go[3] = {}, out[3];
        for (int x = 0; x < 3; ++x) {
            float plus = 0, less = 0, own = 0;
            for (int q = 0; q < ns; ++q)
                if (const int o = src[q]; o != i) plus = std::max(plus, near_[q] * along[q][x]), less = std::max(less, -near_[q] * along[q][x]);
            for (int a = 0; a < 3; ++a) own += by[i][a] * axis[x][a];
            const float push = plus - less, add = std::max(0.f, std::fabs(push) - std::fabs(own)) * (push < 0 ? -much : much);
            for (int a = 0; a < 3; ++a) go[a] += axis[x][a] * add;
        }
        rotate(p, s.j[i].out, out);
        const float in = go[0] * out[0] + go[1] * out[1] + go[2] * out[2];
        if (in < 0) for (int a = 0; a < 3; ++a) go[a] -= out[a] * in;  // never into the body
        const float l = std::sqrt(go[0] * go[0] + go[1] * go[1] + go[2] * go[2]);
        if (!(l > 1e-5f && l < 0.2f)) continue;
        if (most && l > *most) *most = l;
        const float back[4] = {-p[0], -p[1], -p[2], p[3]};
        float m[3];
        rotate(back, go, m);
        for (int a = 0; a < 3; ++a) m[a] = std::fabs(p[8 + a]) > 0.05f ? m[a] / p[8 + a] : 0.f;
        if (!(std::isfinite(m[0] + m[1] + m[2]) && m[0] * m[0] + m[1] * m[1] + m[2] * m[2] < 0.04f)) continue;
        for (SpanBone& b : s.j[i].b)
            if (float* d = b.bone >= 0 ? D(b.bone) : nullptr) {
                const float q[3] = {d[4] + m[0], d[5] + m[1], d[6] + m[2]};
                if (std::isfinite(q[0] + q[1] + q[2])) memcpy(b.t.b, d + 4, 12), b.t.put(d + 4, q), wrote = true;
            }
    }
    return wrote;
}
template <class Local> void joinBack(Join& s, Local D) {
    for (int i = 0; i < s.n; ++i) for (SpanBone& b : s.j[i].b)
        if (float* d = b.t.seen ? D(b.bone) : nullptr; d && !memcmp(d + 4, b.t.l, 12)) memcpy(d + 4, b.t.b, 12);
}
// ---- a jacket's front edges (0.59.0): a jacket is simulated cloth, and that hangs on the body's own bones alone; none of a top's bones reach it. The
// breasts' bones carry its pockets, but the edges of the opening hang on those between the breasts, which no slider moves. So these get what the middle
// of the tops gets. Their skin goes along, therefore only with a second top below (addFront). Worked out from the jacket's mesh and cloth data.
std::atomic<float> g_frontMuch{1.f};   // the menu's; below 0: the other way
// (0.59.1: seen in game, the cloth goes the other way than these bones: moved ahead, the edges went in. So they go back for the edges to come out.)
constexpr float kFrontOut = 0.18f, kFrontIn = 0.12f;  // the furthest ahead, and back into the chest
std::atomic<int> g_frontTest{-1};      // Tools: the group moved alone, to see what hangs on it
std::atomic<bool> g_frontTestGo{false};
std::atomic<float> g_frontGo{0.f};     // for the log
constexpr int kFronts = 8, kFrontTests = 5;
struct FrontBone { SpanBone b; float side = 0; int group = -1; float ahead[3] = {}; };  // side: -1..1, how much of the right or left breast's share; group: the test's
struct Front {
    int n = 0, from[3] = {-1, -1, -1};  // from: the tops' middle, left and right at the breasts, as they are numbered in Join
    bool covered = false;
    FrontBone f[kFronts];
};
template <class Object, class Local> bool frontPose(Front& s, const Join& j, const float (*was)[3], const bool* seen, Object P, Local D, float much, int test, float* most) {
    if (s.n <= 0 || (test < 0 && (!s.covered || much == 0))) return false;
    float push[3][3] = {};
    for (int e = 0; e < 3 && test < 0; ++e) {
        const int i = s.from[e];
        if (i < 0 || i >= j.n || !seen[i]) return false;
        const float *p = P(j.j[i].up), *d = D(j.j[i].b[0].bone);
        if (!p || !d) return false;
        const float l[3] = {(d[4] - was[i][0]) * p[8], (d[5] - was[i][1]) * p[9], (d[6] - was[i][2]) * p[10]};
        rotate(p, l, push[e]);
    }
    bool wrote = false;
    for (int i = 0; i < s.n; ++i) {
        FrontBone& f = s.f[i];
        const float* p = P(f.b.up);
        float* d = D(f.b.bone);
        if (!p || !d || (test < 0 ? f.group > 1 : f.group != test)) continue;
        float ahead[3], go[3];
        rotate(p, f.ahead, ahead);
        if (test >= 0) for (int a = 0; a < 3; ++a) go[a] = 0.08f * ahead[a];
        else {
            const float w = std::fabs(f.side), *o = push[f.side < 0 ? 2 : 1];
            for (int a = 0; a < 3; ++a) go[a] = (1.f - w) * push[0][a] + w * o[a];
            const float out = go[0] * ahead[0] + go[1] * ahead[1] + go[2] * ahead[2];
            if (!(out > 0.0005f)) continue;  // (only where the tops were pushed out)
            for (float& x : go) x *= -much;
        }
        const float l = std::sqrt(go[0] * go[0] + go[1] * go[1] + go[2] * go[2]);
        if (!(l > 1e-5f && l < 1.f)) continue;
        const float top = test < 0 && much > 0 ? kFrontIn : kFrontOut;
        if (l > top) for (float& x : go) x *= top / l;
        const float back[4] = {-p[0], -p[1], -p[2], p[3]};
        float m[3], q[3];
        rotate(back, go, m);
        for (int a = 0; a < 3; ++a) q[a] = d[4 + a] + (std::fabs(p[8 + a]) > 0.05f ? m[a] / p[8 + a] : 0.f);
        const float far2 = (q[0] - d[4]) * (q[0] - d[4]) + (q[1] - d[5]) * (q[1] - d[5]) + (q[2] - d[6]) * (q[2] - d[6]);
        if (!(std::isfinite(far2) && far2 < 0.09f)) continue;
        if (most) *most = std::max(*most, std::min(l, top));
        memcpy(f.b.t.b, d + 4, 12), f.b.t.put(d + 4, q), wrote = true;
    }
    return wrote;
}
template <class Local> void frontBack(Front& s, Local D) {
    for (int i = 0; i < s.n; ++i)
        if (float* d = s.f[i].b.t.seen ? D(s.f[i].b.bone) : nullptr; d && !memcmp(d + 4, s.f[i].b.t.l, 12)) memcpy(d + 4, s.f[i].b.t.b, 12);
}
