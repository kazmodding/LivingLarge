// Living Large (0.73.12, 0.73.13): Probe Cloth Copies and Cloth Follows Body in the copy and pose jobs (cloth.inc has the rest of the
// workers' side). The copy job has just copied a frame (to from from). The follow, for a plain copy of the played body's pose frame
// (its owner not shared with anybody), gives each bone the pose changed the same change in the copy: the place and the size added, the
// turn after the game's, all times the slider. Only where the copy holds exactly what it was copied from, and that is the game's own
// value for that bone (within 1 cm; a turn within 2 degrees and of length 1; a size within 0.001). A copy back into a pose frame (the
// game's stored state, the next frame's start) gets the game's values back wherever it still carries ours, so the animation never
// starts from our shape. Nothing stays: the game copies every frame again from its animation, as it does for putArms.
namespace cloth {
// What the follow wrote last, by bone of its list: ours and what was there (for putting it back)
struct FWrote { int bone = -1; uint8_t ch = 0; uint16_t ix[3] = {}; float t[3] = {}, t0[3] = {}, q[4] = {}, q0[4] = {}, s[3] = {}, s0[3] = {}; };
FWrote g_fw[kFollow];
// (0.73.13) Is the map's third number the size's? Not known: the game's size of each bone is looked for there (in copies of a pose
// frame, before anything is written), and only once nearly all agree, some of them with a size other than 1, is a size written.
struct ScaleVote { uintptr_t map = 0; int agree = 0, differ = 0, notOne = 0, none = 0; int8_t ok = 0; };  // ok: 1 yes, -1 no, 0 not known yet
ScaleVote g_sv;
std::atomic<int> g_scaleOk{0};  // for the script thread (0.73.14: only said; sizes are now told bone by bone)
std::atomic<uint64_t> g_sizeW[2], g_sizeNo[2], g_sizeOne[2];  // (0.73.14) the butt's two skin bones: sizes written; refused (not the game's size there); can't tell (the game's size is 1, as much else is)
std::atomic<int> g_svAgree{0}, g_svDiffer{0}, g_svNotOne{0}, g_svNone{0};
const uint16_t* mapOf(uintptr_t map, int bone) { return reinterpret_cast<const uint16_t*>(map + size_t(bone) * 12); }
bool fits(uint16_t ix, uint32_t lim, uint32_t floats) { return !(ix & 0x8003) && size_t(ix) * 4 + floats * 4 <= lim; }
void vote(uintptr_t map, const FolNow& F, uintptr_t from, uint32_t lim) {
    ScaleVote& v = g_sv;
    if (v.map != map) v = ScaleVote{}, v.map = map;
    if (v.ok) return;
    for (int i = 0; i < F.n; ++i) {
        const Fol& e = F.f[i];
        const uint16_t ix = mapOf(map, e.bone)[2];
        if (!fits(ix, lim, 3)) { ++v.none; continue; }
        const float* f = reinterpret_cast<const float*>(from + size_t(ix) * 4);
        bool same = true, one = true;
        for (int a = 0; a < 3; ++a) same = same && std::fabs(f[a] - e.gs[a]) < 1e-3f, one = one && std::fabs(e.gs[a] - 1.f) < 0.01f;
        if (same) ++v.agree, v.notOne += !one;
        else ++v.differ;
    }
    const int all = v.agree + v.differ;
    if (all >= 400) v.ok = v.agree * 100 >= all * 97 && v.notOne >= 3 ? 1 : -1;
    else if (v.none >= 2000 && all < 20) v.ok = -1;
    g_scaleOk.store(v.ok, std::memory_order_relaxed);
    g_svAgree.store(v.agree, std::memory_order_relaxed), g_svDiffer.store(v.differ, std::memory_order_relaxed), g_svNotOne.store(v.notOne, std::memory_order_relaxed), g_svNone.store(v.none, std::memory_order_relaxed);
}
// The follow into one copy of a pose frame (the owners' lock held). rec: the probe's record of this copy, or null.
// (0.73.17) Places refused, by reason (cloth_follow.txt): 0 not as copied, 1 not a number, 2 a copy of ours already, 3 the copy's layout not confirmed
// (the whole copy), 4 farther from the game's place than the push plus 3 cm; loose: written though more than 1 cm from the pose's game place (0.73.16 refused those).
std::atomic<uint64_t> g_ref[5], g_loose{0};
// (0.73.22) The jumps of 0.73.21: while she ran (5.8 m/s, 18 frames a second) whole copies of older pose frames failed the layout check (their bones'
// turns more than 5 degrees or places more than 3 cm off the newest pose's: 860, then 2508, then 336 places in three 5 s reports) and went without
// the push, 7 to 10 cm, for that frame: buffers switched pushed/not up to 13 times. The layout is the map's (the slots it names), the same for every
// copy made with that map and that length. So a group whose layout was confirmed by a copy with this very map, length and owner within the last
// kLayoutKeepFrames of her pose frames counts as confirmed. Each place is still checked by itself (as copied, a number, not a copy of ours, within
// the push and 3 cm of the game's place). kLayoutKeep false: as 0.73.21.
constexpr bool kLayoutKeep = true;
constexpr uint32_t kLayoutKeepFrames = 30;
std::atomic<uint64_t> g_layKept{0};  // places written by a layout kept that way (cloth_follow.txt)
bool followCopy(const FolNow& F, uintptr_t map, uintptr_t from, uintptr_t to, uint32_t lim, bool fromFrame, JobRec* rec) {  // (fromFrame, 0.73.22 review: a copy of a pose frame)
    uint32_t w[3] = {}, no[2] = {};
    g_dwNow.n = 0, g_dwNow.over = false;  // (0.73.20) what this copy gets, place by place (noteDst keeps it with the buffer)
    // (0.73.17) The wrong-slot protection is per copy now: the 1 cm check per bone refused a whole copy now and then while she moved (an older pose
    // frame, or a pose a little old), and that unpushed frame was the snap. A bone is evidence of the layout only when its turn slot (m[1]) is copied
    // as it was and holds a unit turn within about 5 degrees of the game's: that tells a real bone from padding, zeros or another bone's offset. The copy
    // is laid out as expected when at least 5 bones are evidence and at least 3/4 of them have the place within 3 cm of the pose's (review).
    int cand[2] = {}, near3[2] = {};  // (0.73.18 review) per group, butt and belly: a hem off the pose must not refuse the butt's copy
    int turnN[2] = {}, unitN[2] = {};  // (0.73.22 review) turn slots as copied, and of them those holding a unit turn (any angle): padding is refused
    int shC = 0, shN = 0;  // (0.73.28) Belly Shape in Cloth's evidence, apart
    for (int i = 0; i < F.n; ++i) {
        const Fol& e = F.f[i];
        if (e.idx < 0 || e.idx >= kFollow || !(e.ch & 1) || e.grp == 2) continue;  // (0.73.24: Lower Sternum's bones are no evidence; they take the belly's answer)
        const bool sh = e.grp == 3;  // (0.73.28) Belly Shape in Cloth's: counted apart (shC, shN), used only when the others have no answer
        const uint16_t ix = mapOf(map, e.bone)[0];
        if (!fits(ix, lim, 3)) continue;
        const float* t = reinterpret_cast<const float*>(to + size_t(ix) * 4);
        const float* f = reinterpret_cast<const float*>(from + size_t(ix) * 4);
        if (!same3(t, f) || !std::isfinite(f[0] + f[1] + f[2])) continue;
        const uint16_t iq = mapOf(map, e.bone)[1];
        if (!fits(iq, lim, 4)) continue;
        const float* tq = reinterpret_cast<const float*>(to + size_t(iq) * 4);
        const float* fq = reinterpret_cast<const float*>(from + size_t(iq) * 4);
        if (!same4(tq, fq)) continue;
        const int g = e.grp == 1 ? 1 : 0;
        if (!sh) ++turnN[g];
        if (!unit4(fq)) continue;
        if (!sh) ++unitN[g];
        if (std::fabs(fq[0] * e.gq[0] + fq[1] * e.gq[1] + fq[2] * e.gq[2] + fq[3] * e.gq[3]) < 0.999f) continue;
        const float gx = f[0] - e.gt[0], gy = f[1] - e.gt[1], gz = f[2] - e.gt[2];
        if (sh) ++shC, shN += gx * gx + gy * gy + gz * gz < 9e-4f;
        else ++cand[g], near3[g] += gx * gx + gy * gy + gz * gz < 9e-4f;
    }
    bool lay[2];
    for (int g = 0; g < 2; ++g) lay[g] = cand[g] >= 5 && near3[g] * 4 >= cand[g] * 3;
    if (cand[0] < 5) lay[0] = lay[1];  // (a group without 5 bones of its own takes the other's answer; neither: refused)
    else if (cand[1] < 5) lay[1] = lay[0];
    bool kept[2] = {};
    const uintptr_t own = g_folOwner.load(std::memory_order_relaxed);
    for (int g = 0; g < 2; ++g) {  // (0.73.22) confirmed: remembered; not: the same map, length and owner confirmed lately counts
        LayKeep& L = g_lay[g];
        if (lay[g]) L.map = map, L.owner = own, L.lim = lim, L.tick = g_frameTick, L.on = true;
        else if (kLayoutKeep && fromFrame && turnN[g] >= 5 && unitN[g] * 4 >= turnN[g] * 3 && L.on && L.map == map && L.owner == own && L.lim == lim && g_frameTick - L.tick <= kLayoutKeepFrames)
            lay[g] = kept[g] = true;  // (0.73.22 review: only a copy of a pose frame, and 3/4 of its turn slots unit turns; the map is the owner's latest)
    }
    // (0.73.28) Belly Shape in Cloth's bones: the belly's answer (the butt's when the belly has too few) whenever the others have one, or one was kept;
    // when neither has 5 bones of evidence (both their sliders at 0), its own, by the same rule. Turns as well as places.
    const bool layS = cand[0] >= 5 || cand[1] >= 5 || kept[0] || kept[1] ? lay[1] : shC >= 5 && shN * 4 >= shC * 3;
    auto layOf = [&](int grp) { return grp == 3 ? layS : lay[grp == 0 ? 0 : 1]; };
    uint32_t ref[5] = {}, loose = 0, byKept = 0;
    for (int i = 0; i < F.n; ++i) {
        const Fol& e = F.f[i];
        if (e.idx < 0 || e.idx >= kFollow) continue;
        const uint16_t* m = mapOf(map, e.bone);
        FWrote& r = g_fw[e.idx];
        if (r.bone != e.bone) r = FWrote{}, r.bone = e.bone;
        uint8_t did = 0;
        if ((e.ch & 1) && fits(m[0], lim, 3)) {
            float* t = reinterpret_cast<float*>(to + size_t(m[0]) * 4);
            const float* f = reinterpret_cast<const float*>(from + size_t(m[0]) * 4);
            const float gx = f[0] - e.gt[0], gy = f[1] - e.gt[1], gz = f[2] - e.gt[2];
            const float wx = f[0] - r.t[0], wy = f[1] - r.t[1], wz = f[2] - r.t[2];
            const bool carries = (r.ch & 1) && !same3(r.t, r.t0) && wx * wx + wy * wy + wz * wz < 1e-8f;  // (review: the source already holds our last value: a copy of ours)
            const float g2 = gx * gx + gy * gy + gz * gz;
            const float lim1 = std::sqrt(e.dt[0] * e.dt[0] + e.dt[1] * e.dt[1] + e.dt[2] * e.dt[2]) + 0.03f;  // (review: the push plus 3 cm, not 15 cm)
            if (!same3(t, f)) ++no[0], ++ref[0];
            else if (!std::isfinite(f[0] + f[1] + f[2])) ++no[1], ++ref[1];
            else if (carries) ++no[1], ++ref[2];
            else if (!layOf(e.grp)) ++no[1], ++ref[3];  // (0.73.24: grp 2, Lower Sternum, the belly's; 0.73.28: grp 3, layS)
            else if (!(g2 < lim1 * lim1)) ++no[1], ++ref[4];
            else {
                const float v[3] = {f[0] + e.dt[0], f[1] + e.dt[1], f[2] + e.dt[2]};
                memcpy(r.t0, f, 12), memcpy(t, v, 12), memcpy(r.t, v, 12), r.ix[0] = m[0], did |= 1, ++w[0];
                loose += !(g2 < 1e-4f);
                byKept += kept[e.grp == 0 ? 0 : 1];
                if (g_dwNow.n < kDstW) {
                    DstW& x = g_dwNow.w[g_dwNow.n++];
                    x.idx = uint16_t(e.idx), x.ix = m[0], x.q = false, memcpy(x.t, v, 12), memcpy(x.t0, f, 12);
                } else g_dwNow.over = true;
            }
        }
        if ((e.ch & 2) && fits(m[1], lim, 4)) {
            float* t = reinterpret_cast<float*>(to + size_t(m[1]) * 4);
            const float* f = reinterpret_cast<const float*>(from + size_t(m[1]) * 4);
            if (!same4(t, f)) ++no[0];
            else if (!unit4(f) || std::fabs(f[0] * e.gq[0] + f[1] * e.gq[1] + f[2] * e.gq[2] + f[3] * e.gq[3]) < 0.99985f) ++no[1];  // (within 2 degrees)
            else if (!kFollowWholeBody && !layOf(e.grp)) ++no[1];  // (0.73.28) a turn only where the layout is confirmed, as a place
            else {
                float v[4];
                quatMul(f, e.dq, v);
                const float l = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3]);
                if (l > 0.9f && l < 1.1f) {
                    for (float& x : v) x /= l;
                    memcpy(r.q0, f, 16), memcpy(t, v, 16), memcpy(r.q, v, 16), r.ix[1] = m[1], did |= 2, ++w[1];
                    if (g_dwNow.n < kDstW) {  // (0.73.28) the turn written into this very buffer, as the places
                        DstW& x = g_dwNow.w[g_dwNow.n++];
                        x.idx = uint16_t(e.idx), x.ix = m[1], x.q = true, memcpy(x.t, v, 16), memcpy(x.t0, f, 16);
                    } else g_dwNow.over = true;
                }
            }
        }
        if ((e.ch & 4) && fits(m[2], lim, 3)) {  // (0.73.14) bone by bone: only where that slot holds this bone's own size, one that isn't 1 (a 1 there could be anything's)
            float* t = reinterpret_cast<float*>(to + size_t(m[2]) * 4);
            const float* f = reinterpret_cast<const float*>(from + size_t(m[2]) * 4);
            const int sz = e.sz >= 1 && e.sz <= 2 ? e.sz - 1 : -1;
            const bool one = std::fabs(e.gs[0] - 1.f) < 0.01f && std::fabs(e.gs[1] - 1.f) < 0.01f && std::fabs(e.gs[2] - 1.f) < 0.01f;
            if (!same3(t, f)) ++no[0];
            else if (!(std::fabs(f[0] - e.gs[0]) < 1e-3f && std::fabs(f[1] - e.gs[1]) < 1e-3f && std::fabs(f[2] - e.gs[2]) < 1e-3f)) { ++no[1]; if (sz >= 0) g_sizeNo[sz].fetch_add(1, std::memory_order_relaxed); }
            else if (one) { if (sz >= 0) g_sizeOne[sz].fetch_add(1, std::memory_order_relaxed); }
            else {
                const float v[3] = {std::max(0.05f, f[0] + e.ds[0]), std::max(0.05f, f[1] + e.ds[1]), std::max(0.05f, f[2] + e.ds[2])};
                memcpy(r.s0, f, 12), memcpy(t, v, 12), memcpy(r.s, v, 12), r.ix[2] = m[2], did |= 4, ++w[2];
                if (sz >= 0) g_sizeW[sz].fetch_add(1, std::memory_order_relaxed);
            }
        }
        r.ch |= did;
        if (rec) rec->fch[e.idx] |= did;
    }
    for (int c = 0; c < 3; ++c) if (w[c]) g_folW[c].fetch_add(w[c], std::memory_order_relaxed);
    for (int c = 0; c < 5; ++c) if (ref[c]) g_ref[c].fetch_add(ref[c], std::memory_order_relaxed);
    if (loose) g_loose.fetch_add(loose, std::memory_order_relaxed);
    if (byKept) g_layKept.fetch_add(byKept, std::memory_order_relaxed);
    if (no[0]) g_folNo[0].fetch_add(no[0], std::memory_order_relaxed);
    if (no[1]) g_folNo[1].fetch_add(no[1], std::memory_order_relaxed);
    if (w[0] || w[1] || w[2]) g_folCopies.fetch_add(1, std::memory_order_relaxed);
    if (rec) for (int c = 0; c < 3; ++c) rec->fw[c] += w[c];
    if (rec) rec->no[0] += no[0], rec->no[1] += no[1];
    return w[0] || w[1] || w[2];
}
// Wherever a copy carries exactly what we wrote, the game's value back. Needs only what was written (g_fw): any copy, any pose's age.
// (0.73.16) And where the place it carries is nearer ours than the game's (the buffer was worked on after we wrote it), our push taken out of it.
// What the seeding copies found there, for cloth_follow.txt: exactly ours, ours worked on, not a number (the game keeps none there), the game's or other.
// (0.73.20, the 0.73.19 review) Places by what was written into that very buffer (g_dw): the push written there, not the latest one; only where
// that isn't known (more places than it keeps), by the latest as before. Turns and sizes by the latest (the follow writes none now).
std::atomic<uint64_t> g_seedExact{0}, g_seedNear{0}, g_seedNaN{0}, g_seedOther{0};
void followBack(uintptr_t from, uintptr_t to, uint32_t lim, bool fromDirty, JobRec* rec) {
    uint32_t back = 0, ex = 0, nr = 0, nn = 0, ot = 0;
    const int di = dstOf(from);
    const bool byBuf = di >= 0 && !g_dw[di].over;
    if (byBuf) {
        const DstRec& R = g_dw[di];
        for (int q = 0; q < R.n && q < kDstW; ++q) {
            const DstW& x = R.w[q];
            if (!fits(x.ix, lim, x.q ? 4 : 3)) continue;
            float* t = reinterpret_cast<float*>(to + size_t(x.ix) * 4);
            const float* f = reinterpret_cast<const float*>(from + size_t(x.ix) * 4);
            bool did = false;
            if (x.q) {  // (0.73.28) a turn written into this buffer: the game's back where the copy carries exactly it
                if (same4(t, f) && same4(f, x.t)) memcpy(t, x.t0, 16), did = true, ++ex;
                else ++ot;
            } else if (!same3(t, f)) ++ot;
            else if (same3(f, x.t)) memcpy(t, x.t0, 12), did = true, ++ex;
            else if (!std::isfinite(f[0] + f[1] + f[2])) ++nn;
            else {
                const float o[3] = {f[0] - x.t[0], f[1] - x.t[1], f[2] - x.t[2]}, g[3] = {f[0] - x.t0[0], f[1] - x.t0[1], f[2] - x.t0[2]};
                const float dOurs = o[0] * o[0] + o[1] * o[1] + o[2] * o[2], dGame = g[0] * g[0] + g[1] * g[1] + g[2] * g[2];
                const float p[3] = {x.t[0] - x.t0[0], x.t[1] - x.t0[1], x.t[2] - x.t0[2]}, push2 = p[0] * p[0] + p[1] * p[1] + p[2] * p[2];
                if (fromDirty && dOurs < dGame && dOurs < std::min(4e-4f, 0.0625f * push2)) {  // (as below, with the push written there)
                    const float v[3] = {f[0] - p[0], f[1] - p[1], f[2] - p[2]};
                    memcpy(t, v, 12), did = true, ++nr;
                } else ++ot;
            }
            if (did) ++back;
            if (did && rec && x.idx < kFollow) rec->fch[x.idx] |= 8;
        }
    }
    for (int i = 0; i < kFollow; ++i) {
        FWrote& r = g_fw[i];
        if (!r.ch || r.bone < 0) continue;
        uint8_t did = 0;
        if (byBuf && (r.ch & 1) && fits(r.ix[0], lim, 3)) {  // (0.73.20) known by the buffer: here only exactly the latest, should it have come in another way
            float* t = reinterpret_cast<float*>(to + size_t(r.ix[0]) * 4);
            const float* f = reinterpret_cast<const float*>(from + size_t(r.ix[0]) * 4);
            if (same3(t, f) && same3(f, r.t) && !same3(r.t, r.t0)) memcpy(t, r.t0, 12), did |= 1, ++ex;
        } else if ((r.ch & 1) && fits(r.ix[0], lim, 3)) {
            float* t = reinterpret_cast<float*>(to + size_t(r.ix[0]) * 4);
            const float* f = reinterpret_cast<const float*>(from + size_t(r.ix[0]) * 4);
            if (!same3(t, f)) ++ot;
            else if (same3(f, r.t)) memcpy(t, r.t0, 12), did |= 1, ++ex;
            else if (!std::isfinite(f[0] + f[1] + f[2])) ++nn;
            else {
                const float o[3] = {f[0] - r.t[0], f[1] - r.t[1], f[2] - r.t[2]}, g[3] = {f[0] - r.t0[0], f[1] - r.t0[1], f[2] - r.t0[2]};
                const float dOurs = o[0] * o[0] + o[1] * o[1] + o[2] * o[2], dGame = g[0] * g[0] + g[1] * g[1] + g[2] * g[2];
                const float p[3] = {r.t[0] - r.t0[0], r.t[1] - r.t0[1], r.t[2] - r.t0[2]}, push2 = p[0] * p[0] + p[1] * p[1] + p[2] * p[2];
                if (fromDirty && dOurs < dGame && dOurs < std::min(4e-4f, 0.0625f * push2)) {  // (review: within a quarter of the push, at most 2 cm, and only from a buffer that may still hold ours)
                    const float v[3] = {f[0] - (r.t[0] - r.t0[0]), f[1] - (r.t[1] - r.t0[1]), f[2] - (r.t[2] - r.t0[2])};
                    memcpy(t, v, 12), did |= 1, ++nr;
                } else ++ot;
            }
        }
        if ((r.ch & 2) && fits(r.ix[1], lim, 4)) {
            float* t = reinterpret_cast<float*>(to + size_t(r.ix[1]) * 4);
            const float* f = reinterpret_cast<const float*>(from + size_t(r.ix[1]) * 4);
            if (same4(t, f) && same4(f, r.q)) memcpy(t, r.q0, 16), did |= 2;
        }
        if ((r.ch & 4) && fits(r.ix[2], lim, 3)) {
            float* t = reinterpret_cast<float*>(to + size_t(r.ix[2]) * 4);
            const float* f = reinterpret_cast<const float*>(from + size_t(r.ix[2]) * 4);
            if (same3(t, f) && same3(f, r.s)) memcpy(t, r.s0, 12), did |= 4;
        }
        if (did) back += __popcnt(did);
        if (did && rec) rec->fch[i] |= 8;
    }
    if (back) g_folBack.fetch_add(back, std::memory_order_relaxed);
    if (ex) g_seedExact.fetch_add(ex, std::memory_order_relaxed);
    if (nr) g_seedNear.fetch_add(nr, std::memory_order_relaxed);
    if (nn) g_seedNaN.fetch_add(nn, std::memory_order_relaxed);
    if (ot) g_seedOther.fetch_add(ot, std::memory_order_relaxed);
    if (rec) rec->back += back;
}
// The follow off for good (Turn Everything Off, switching off): from the script thread, ours taken out of every buffer that may still
// hold it, so nothing of it is left even once the hooks are gone. Under the owners' lock, after g_folLive went false: no worker can
// write ours afterwards. Only where the buffer's memory is there and holds exactly ours.
int scrubIn() {
    int n = 0;
    for (int di = 0; di < 16; ++di) {
        Dst& d = g_dst[di];
        if (!d.dirty || !d.a) continue;
        for (int q = 0; q < g_dw[di].n && q < kDstW; ++q) {  // (0.73.20) what was written into this very buffer
            const DstW& x = g_dw[di].w[q];
            if (x.ix & 0x8003) continue;
            const uintptr_t a = d.a + size_t(x.ix) * 4;
            const size_t len = x.q ? 16 : 12;  // (0.73.28) a turn or a place
            if (readable(a, len) && memcmp(reinterpret_cast<const void*>(a), x.t, len) == 0) memcpy(reinterpret_cast<void*>(a), x.t0, len), ++n;
        }
        g_dw[di].n = 0, g_dw[di].over = false;
        for (const FWrote& r : g_fw) {
            if (!r.ch || r.bone < 0) continue;
            const int len[3] = {12, 16, 12};
            const float* ours[3] = {r.t, r.q, r.s};
            const float* game[3] = {r.t0, r.q0, r.s0};
            for (int c = 0; c < 3; ++c) {
                if (!((r.ch >> c) & 1) || (r.ix[c] & 0x8003)) continue;
                const uintptr_t a = d.a + size_t(r.ix[c]) * 4;
                if (!readable(a, size_t(len[c]))) continue;
                if (memcmp(reinterpret_cast<const void*>(a), ours[c], size_t(len[c])) == 0) memcpy(reinterpret_cast<void*>(a), game[c], size_t(len[c])), ++n;
            }
        }
        d.dirty = false;
    }
    countDirty();
    return n;
}
int scrubGuarded() {
    __try {
        return scrubIn();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}
int scrub() {
    OwnLock lk;
    return scrubGuarded();
}
// (0.73.15) The stutter counter: for each buffer her plain copies go into, what it is and, frame after frame, whether it got the push.
// kind: 1 a copy of a pose frame, 2 a copy of one of ours (the stored state going back in), 3 into a pose frame, 4 anything else.
// why it didn't (of kind 1): 0 the follow not writing (off, easing to 0), 1 the pose too old or another skeleton, 2 a shared owner, 3 every bone refused.
struct Role { uintptr_t a = 0, src = 0; uint32_t used = 0, n = 0, pushed = 0, not_[4] = {}, toggles = 0, seeds = 0, k[6] = {}; uint8_t kind = 0, last = 0; };  // (0.73.16: k: copies by kind; src: the last source of a kind-5 copy)
Role g_roles[16];
uint32_t g_roleTick = 0;
Role* roleOf(uintptr_t a) {
    ++g_roleTick;
    int old = 0;
    for (int i = 0; i < 16; ++i) {
        if (g_roles[i].a == a) { g_roles[i].used = g_roleTick; return &g_roles[i]; }
        if (g_roles[i].used < g_roles[old].used) old = i;
    }
    g_roles[old] = Role{}, g_roles[old].a = a, g_roles[old].used = g_roleTick;
    return &g_roles[old];
}
void roleNote(uintptr_t to, uint8_t kind, int pushed, int why) {  // pushed: 1 yes, 0 no, -1 not a copy that is pushed
    Role* r = roleOf(to);
    r->kind = kind, ++r->n, ++r->k[kind < 6 ? kind : 0];
    if (pushed < 0) return;
    if (pushed) ++r->pushed;
    else ++r->not_[why >= 0 && why < 4 ? why : 0];
    const uint8_t now = pushed ? 1 : 2;
    if (r->last && r->last != now) ++r->toggles;
    r->last = now;
}
JobRec g_rec;  // the probe's record of the copy being looked at (the owners' lock held)
void copy(uintptr_t job, uintptr_t owner, uintptr_t to) {
    const bool probing = g_probing.load(std::memory_order_relaxed) && g_cap.state.load(std::memory_order_acquire) == 1;
    if (!probing && !following() && !draining()) return;
    if (owner != g_folOwner.load(std::memory_order_relaxed)) {  // somebody else's copies (the lock isn't taken for them)
        if (probing) g_cap.others.fetch_add(1, std::memory_order_relaxed);
        return;
    }
    const uintptr_t from = *reinterpret_cast<const uintptr_t*>(job + 0x30);
    const uint32_t lim = *reinterpret_cast<const uint32_t*>(job + 0x50);
    const bool plain = *reinterpret_cast<const uint8_t*>(job + 0x40) != 0, fromOk = from >= 0x10000 && !(from & 3);
    const double now = realNow();
    OwnLock lk;
    const bool live = g_folLive.load(std::memory_order_relaxed);  // (read under the lock: once off() has scrubbed, nothing of ours is written again)
    JobRec* rec = nullptr;
    if (probing) rec = &g_rec, *rec = JobRec{};
    // a copy of a buffer we wrote into: ours comes out, whatever the copy (the game's stored state going back in as the next frame's start)
    const bool fromOurs = fromOk && dstOf(from) >= 0;
    if (fromOurs) {
        followBack(from, to, lim, g_dst[dstOf(from)].dirty, rec);
        ++roleOf(from)->seeds;
    }
    Owner* o = nullptr;
    for (Owner& x : g_own)
        if (x.owner == owner && x.fol) o = &x;  // (0.73.46: the follow's body, the played one or the wardrobe's double)
    if (!o) {
        if (probing) g_cap.others.fetch_add(1, std::memory_order_relaxed);
        noteDst(to, false, plain);
        return;
    }
    PoseNow p;
    const bool have = rec && readPose(p);
    const bool fromFrame = fromOk && isFrame(from), toFrame = isFrame(to);
    // (0.73.16) a copy into a buffer we push (one the cloth reads), from somewhere that is neither a pose frame nor ours: in 0.73.15 it went
    // without the push (the stutter's frames). Now it gets it too, under the same guards (where it holds the game's value for each bone).
    const bool intoOurs = !fromFrame && dstRecent(dstOf(to));  // (review: only one of ours lately)
    const bool onGrid = onFrameGrid(to);  // (review: never into what may be a pose frame not known yet)
    if (rec) {
        rec->to = to, rec->from = from, rec->owner = owner, rec->map = o->last, rec->at = now, rec->lim = lim, rec->plain = plain, rec->shared = o->shared;
        rec->fromFrame = fromFrame, rec->toFrame = toFrame;
    }
    // the follow: ours only into a plain copy of a pose frame (never into a pose frame, never into a copy of our own copy)
    bool wrote = false;
    int why = 0;
    const FolNow* F = folNewest();
    // (0.73.15: a pose up to half a second old still counts, so a late pose doesn't leave one frame's copies without the push)
    const bool posed = F && F->skel == o->skel && o->last >= 0x10000 && now - F->at >= -0.05 && now - F->at < 0.5;
    if (!posed) why = 1;
    if (!fromOurs && !toFrame && !onGrid && posed && plain && fromOk) {
        if (o->shared) {
            why = 2;
            if (live && fromFrame) g_folNo[3].fetch_add(1, std::memory_order_relaxed);
            if (rec) ++rec->no[3];
        } else if (fromFrame || intoOurs) {
            if (fromFrame) vote(o->last, *F, from, lim);
            if (live && F->k > 0) wrote = followCopy(*F, o->last, from, to, lim, fromFrame, rec), why = wrote ? 0 : 3;
            else why = 0;
        } else if (live) {
            g_folNo[2].fetch_add(1, std::memory_order_relaxed);
            if (rec) ++rec->no[2];
        }
    }
    if (plain) {
        const uint8_t kind = fromOurs ? 2 : toFrame ? 3 : fromFrame ? 1 : intoOurs ? 5 : 4;
        roleNote(to, kind, (kind == 1 || kind == 5) ? (wrote ? 1 : 0) : -1, why);
        if (kind == 5) roleOf(to)->src = from;
    }
    noteDst(to, wrote, plain);
    if (!rec) return;
    // the probe: each listed bone's value in from and (now) in to
    const bool ours = have && p.skel == o->skel && o->last >= 0x10000;
    rec->posed = ours;
    rec->n = ours ? p.n : 0;
    for (int i = 0; i < rec->n; ++i) {
        const int bone = p.bone[i];
        rec->bone[i] = bone;
        if (bone < 0) continue;
        const uint16_t ix = mapOf(o->last, bone)[0];
        rec->tix[i] = ix;
        if ((ix & 0x8003) || size_t(ix) * 4 + 12 > lim) continue;
        memcpy(rec->t[i], reinterpret_cast<const float*>(to + size_t(ix) * 4), 12);
        if (fromOk) memcpy(rec->f[i], reinterpret_cast<const float*>(from + size_t(ix) * 4), 12);
        rec->ok |= 1ull << i;
        if (p.fol[i] >= 0 && p.fol[i] < kFollow && (rec->fch[p.fol[i]] & 1)) rec->wrote |= 1ull << i;
    }
    g_cap.jobs.fetch_add(1, std::memory_order_relaxed);
    if (g_cap.lock.test_and_set(std::memory_order_acquire)) return;
    if (g_cap.state.load(std::memory_order_relaxed) == 1 && g_cap.nj < kJobs) g_cap.j[g_cap.nj++] = *rec;
    g_cap.lock.clear(std::memory_order_release);
}
// A pose job of the played skeleton, after it ran: the frame it posed from (the animation's values) and the skeleton after us.
void poseJob(uintptr_t job) {
    if (!g_probing.load(std::memory_order_relaxed) || g_cap.state.load(std::memory_order_acquire) != 1) return;
    Set* S = g_live.load(std::memory_order_acquire);
    const uintptr_t frame = *reinterpret_cast<const uintptr_t*>(job + 0x28), skel = *reinterpret_cast<const uintptr_t*>(job + 0x30),
                    map = *reinterpret_cast<const uintptr_t*>(job + 0x38), owner = *reinterpret_cast<const uintptr_t*>(job + 0x40);
    const SkelSet* k = nullptr;
    for (int i = 0; S && i < S->ns && !k; ++i)
        if (S->s[i].skel == skel && S->s[i].played) k = &S->s[i];
    if (!k || frame < 0x10000 || map < 0x10000 || (frame & 3)) return;
    g_cap.poses.fetch_add(1, std::memory_order_relaxed);
    PoseRec r;
    r.frame = frame, r.skel = skel, r.map = map, r.owner = owner, r.at = realNow();
    const uintptr_t buf = *reinterpret_cast<const uintptr_t*>(skel);
    const int n = *reinterpret_cast<const int32_t*>(skel + 0x1D8);
    const uint32_t count = *reinterpret_cast<const uint32_t*>(skel + 0x1D4);
    const bool skelOk = buf >= 0x10000 && n > 0 && n <= 2048 && count == k->count;
    const int16_t* at = skelOk ? reinterpret_cast<const int16_t*>(buf + size_t(2 * n + 1) * 48) : nullptr;
    r.n = std::min(k->cloth.n, kClothBones);
    for (int i = 0; i < r.n; ++i) {
        const int bone = k->cloth.bone[i];
        r.bone[i] = bone;
        if (bone < 0 || bone >= int(k->count)) continue;
        const uint16_t* m = reinterpret_cast<const uint16_t*>(map + size_t(bone) * 12);
        r.tix[i] = m[0], r.rix[i] = m[1];
        if (!(m[0] & 0x8003)) memcpy(r.f[i], reinterpret_cast<const void*>(frame + size_t(m[0]) * 4), 12), r.inF |= 1ull << i;
        if (const int slot = at ? slotIn(at, n, count, bone) : -1; slot >= 0) memcpy(r.s[i], reinterpret_cast<const float*>(buf + size_t(slot) * 48) + 4, 12), r.inS |= 1ull << i;
    }
    if (g_cap.lock.test_and_set(std::memory_order_acquire)) return;
    if (g_cap.state.load(std::memory_order_relaxed) == 1 && g_cap.np < kPoses) g_cap.p[g_cap.np++] = r;
    g_cap.lock.clear(std::memory_order_release);
}
// A fault in ours: the probe and the follow off for the session; a lock held at the fault is given back (as copyFaulted does).
void faulted() {
    g_fault.store(true), g_folLive.store(false);
    g_ownLock.clear(std::memory_order_release);
    g_cap.lock.clear(std::memory_order_release);
}
void copyGuarded(uintptr_t job, uintptr_t owner, uintptr_t to) {
    __try {
        copy(job, owner, to);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        faulted();
    }
}
void poseJobGuarded(uintptr_t job) {
    __try {
        poseJob(job);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        faulted();
    }
}
}  // namespace cloth
