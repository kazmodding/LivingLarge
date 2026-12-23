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
std::atomic<int> g_scaleOk{0};  // for the script thread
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
bool followCopy(const FolNow& F, uintptr_t map, uintptr_t from, uintptr_t to, uint32_t lim, JobRec* rec) {
    const bool scale = g_sv.map == map && g_sv.ok == 1;
    uint32_t w[3] = {}, no[2] = {};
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
            if (!same3(t, f)) ++no[0];
            else if (!(gx * gx + gy * gy + gz * gz < 1e-4f)) ++no[1];
            else {
                const float v[3] = {f[0] + e.dt[0], f[1] + e.dt[1], f[2] + e.dt[2]};
                memcpy(r.t0, f, 12), memcpy(t, v, 12), memcpy(r.t, v, 12), r.ix[0] = m[0], did |= 1, ++w[0];
            }
        }
        if ((e.ch & 2) && fits(m[1], lim, 4)) {
            float* t = reinterpret_cast<float*>(to + size_t(m[1]) * 4);
            const float* f = reinterpret_cast<const float*>(from + size_t(m[1]) * 4);
            if (!same4(t, f)) ++no[0];
            else if (!unit4(f) || std::fabs(f[0] * e.gq[0] + f[1] * e.gq[1] + f[2] * e.gq[2] + f[3] * e.gq[3]) < 0.99985f) ++no[1];  // (within 2 degrees)
            else {
                float v[4];
                quatMul(f, e.dq, v);
                const float l = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3]);
                if (l > 0.9f && l < 1.1f) {
                    for (float& x : v) x /= l;
                    memcpy(r.q0, f, 16), memcpy(t, v, 16), memcpy(r.q, v, 16), r.ix[1] = m[1], did |= 2, ++w[1];
                }
            }
        }
        if ((e.ch & 4) && scale && fits(m[2], lim, 3)) {
            float* t = reinterpret_cast<float*>(to + size_t(m[2]) * 4);
            const float* f = reinterpret_cast<const float*>(from + size_t(m[2]) * 4);
            if (!same3(t, f)) ++no[0];
            else if (!(std::fabs(f[0] - e.gs[0]) < 1e-3f && std::fabs(f[1] - e.gs[1]) < 1e-3f && std::fabs(f[2] - e.gs[2]) < 1e-3f)) ++no[1];
            else {
                const float v[3] = {std::max(0.05f, f[0] + e.ds[0]), std::max(0.05f, f[1] + e.ds[1]), std::max(0.05f, f[2] + e.ds[2])};
                memcpy(r.s0, f, 12), memcpy(t, v, 12), memcpy(r.s, v, 12), r.ix[2] = m[2], did |= 4, ++w[2];
            }
        }
        r.ch |= did;
        if (rec) rec->fch[e.idx] |= did;
    }
    for (int c = 0; c < 3; ++c) if (w[c]) g_folW[c].fetch_add(w[c], std::memory_order_relaxed);
    if (no[0]) g_folNo[0].fetch_add(no[0], std::memory_order_relaxed);
    if (no[1]) g_folNo[1].fetch_add(no[1], std::memory_order_relaxed);
    if (w[0] || w[1] || w[2]) g_folCopies.fetch_add(1, std::memory_order_relaxed);
    if (rec) for (int c = 0; c < 3; ++c) rec->fw[c] += w[c];
    if (rec) rec->no[0] += no[0], rec->no[1] += no[1];
    return w[0] || w[1] || w[2];
}
// (review) The buffers the follow wrote into lately (its owner's lock held): a copy of one of them gets the game's values back wherever
// it carries exactly ours (the game's stored state going back in as the next frame's start, whatever its address). dirty: it may still
// hold ours; clean once the game copied into it again and we wrote nothing there.
struct Dst { uintptr_t a = 0; bool dirty = false; };
Dst g_dst[16];
int g_dstNext = 0;
std::atomic<int> g_dirtyN{0};
int dstOf(uintptr_t a) {
    for (int i = 0; i < 16; ++i) if (g_dst[i].a && g_dst[i].a == a) return i;
    return -1;
}
void countDirty() {
    int n = 0;
    for (const Dst& d : g_dst) n += d.dirty;
    g_dirtyN.store(n, std::memory_order_relaxed);
}
void noteDst(uintptr_t to, bool wrote, bool plain) {
    int i = dstOf(to);
    if (wrote) {
        if (i < 0) {  // a clean one goes first; else the oldest
            for (int q = 0; q < 16 && i < 0; ++q) if (!g_dst[(g_dstNext + q) % 16].dirty) i = (g_dstNext + q) % 16;
            if (i < 0) i = g_dstNext;
            g_dstNext = (i + 1) % 16;
            g_dst[i].a = to;
        }
        g_dst[i].dirty = true;
    } else if (i >= 0 && plain) g_dst[i].dirty = false;  // (copied over whole by the game, nothing of ours added)
    countDirty();
}
// Wherever a copy carries exactly what we wrote, the game's value back. Needs only what was written (g_fw): any copy, any pose's age.
void followBack(uintptr_t from, uintptr_t to, uint32_t lim, JobRec* rec) {
    uint32_t back = 0;
    for (int i = 0; i < kFollow; ++i) {
        FWrote& r = g_fw[i];
        if (!r.ch || r.bone < 0) continue;
        uint8_t did = 0;
        if ((r.ch & 1) && fits(r.ix[0], lim, 3)) {
            float* t = reinterpret_cast<float*>(to + size_t(r.ix[0]) * 4);
            const float* f = reinterpret_cast<const float*>(from + size_t(r.ix[0]) * 4);
            if (same3(t, f) && same3(f, r.t)) memcpy(t, r.t0, 12), did |= 1;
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
    if (rec) rec->back += back;
}
// The follow off for good (Turn Everything Off, switching off): from the script thread, ours taken out of every buffer that may still
// hold it, so nothing of it is left even once the hooks are gone. Under the owners' lock, after g_folLive went false: no worker can
// write ours afterwards. Only where the buffer's memory is there and holds exactly ours.
int scrubIn() {
    int n = 0;
    for (Dst& d : g_dst) {
        if (!d.dirty || !d.a) continue;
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
    if (fromOurs) followBack(from, to, lim, rec);
    Owner* o = nullptr;
    for (Owner& x : g_own)
        if (x.owner == owner && x.played) o = &x;
    if (!o) {
        if (probing) g_cap.others.fetch_add(1, std::memory_order_relaxed);
        noteDst(to, false, plain);
        return;
    }
    PoseNow p;
    const bool have = rec && readPose(p);
    const bool fromFrame = fromOk && isFrame(from), toFrame = isFrame(to);
    if (rec) {
        rec->to = to, rec->from = from, rec->owner = owner, rec->map = o->last, rec->at = now, rec->lim = lim, rec->plain = plain, rec->shared = o->shared;
        rec->fromFrame = fromFrame, rec->toFrame = toFrame;
    }
    // the follow: ours only into a plain copy of a pose frame (never into a pose frame, never into a copy of our own copy)
    bool wrote = false;
    const FolNow* F = folNewest();
    if (!fromOurs && !toFrame && F && F->skel == o->skel && o->last >= 0x10000 && plain && fromOk && now - F->at >= 0 && now - F->at < 0.1) {
        if (o->shared) {
            if (live && fromFrame) g_folNo[3].fetch_add(1, std::memory_order_relaxed);
            if (rec) ++rec->no[3];
        } else if (fromFrame) {
            vote(o->last, *F, from, lim);
            if (live && F->k > 0) wrote = followCopy(*F, o->last, from, to, lim, rec);
        } else if (live) {
            g_folNo[2].fetch_add(1, std::memory_order_relaxed);
            if (rec) ++rec->no[2];
        }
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
