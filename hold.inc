// Living Large: where a thing attached to the body really is (0.49.1), plain sums only, inside namespace fx. The game attaches to a point of its own with axes of its own, which are told
// nowhere; so the thing is first put at four places out of sight, and from where it turns up there the point and the axes are known. Places are in the body's space: right, ahead, up.
struct Hold {
    enum { PROBE, OK, FAIL } st = PROBE;
    int i = 0, wait = 0, age = 0, bad = 0;
    float m[4][3] = {}, R[3][3] = {}, t[3] = {}, fix[3] = {}, err = 0, told[4][3] = {};
    static void base(int n, float* o) { o[0] = n == 1 ? 0.25f : 0.f, o[1] = n == 2 ? 0.25f : 0.f, o[2] = -1.6f + (n == 3 ? 0.25f : 0.f); }
    // One update of the four tries. seen: where it is now. out: where to attach it. True: attach it there
    bool probe(const float* seen, float* out) {
        if (st != PROBE) return false;
        if (wait == 0) { base(i, out), wait = 1; return true; }
        if (++wait < 6) return false;
        memcpy(m[i], seen, 12), wait = 0;
        if (++i < 4) return probe(seen, out);
        st = FAIL;
        for (int c = 0; c < 3; ++c) {
            float l = 0;
            for (int a = 0; a < 3; ++a) R[a][c] = (m[c + 1][a] - m[0][a]) / 0.25f, l += R[a][c] * R[a][c];
            l = std::sqrt(l);
            if (!(l > 0.88f && l < 1.12f)) return false;
            for (int a = 0; a < 3; ++a) R[a][c] /= l;
        }
        for (int c = 0; c < 3; ++c) { float d = 0; for (int a = 0; a < 3; ++a) d += R[a][c] * R[a][(c + 1) % 3]; if (!(std::fabs(d) < 0.12f)) return false; }
        float b[3];
        base(0, b);
        for (int a = 0; a < 3; ++a) t[a] = m[0][a] - R[a][0] * b[0] - R[a][1] * b[1] - R[a][2] * b[2];
        st = OK;
        return false;
    }
    void offset(const float* p, float* o) const {  // what to attach it with, so that it is at p
        float d[3];
        for (int a = 0; a < 3; ++a) d[a] = p[a] + fix[a] - t[a];
        for (int c = 0; c < 3; ++c) o[c] = R[0][c] * d[0] + R[1][c] * d[1] + R[2][c] * d[2];
    }
    void turn(float a, float* o) const {  // the same for its leaning back by a (about the body's right): the game's order of turns, z x y
        const float cs = std::cos(a), sn = std::sin(a), D[3][3] = {{1, 0, 0}, {0, cs, -sn}, {0, sn, cs}};
        float M[3][3];
        for (int r = 0; r < 3; ++r) for (int c = 0; c < 3; ++c) M[r][c] = R[0][r] * D[0][c] + R[1][r] * D[1][c] + R[2][r] * D[2][c];
        o[0] = std::asin(std::min(1.f, std::max(-1.f, M[2][1]))), o[1] = std::atan2(-M[2][0], M[2][2]), o[2] = std::atan2(-M[0][1], M[1][1]);
    }
    // After each update with it at p (still: the body isn't carried along by anything): what is left goes away slowly. False: it isn't where it should be, for too long
    bool check(const float* p, const float* seen, bool still) {
        for (int n = 3; n > 0; --n) memcpy(told[n], told[n - 1], 12);
        memcpy(told[0], p, 12);
        if (!still) { age = 0; return true; }
        if (++age < 6) return true;
        float d[3], l = 0;
        for (int a = 0; a < 3; ++a) d[a] = told[2][a] - seen[a], l += d[a] * d[a];
        err = std::sqrt(l);
        if (!std::isfinite(err)) return false;
        bad = err > 0.05f ? bad + 1 : 0;
        if (err < 0.35f) for (int a = 0; a < 3; ++a) fix[a] = std::min(0.35f, std::max(-0.35f, fix[a] + 0.08f * d[a]));
        return bad < 150;
    }
};
