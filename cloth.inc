// Living Large (0.73.12, 0.73.13): Tools > Probe Cloth Copies and Clothes > Cloth Follows Body, the pose threads' side, inside namespace cfit.
// The game works its simulated cloth (and the hair) out from copies of the animation frame, not from the skeleton we change
// (the lower sleeves only followed the arms once putArms wrote into those copies; 0.73.12's Cloth Copy Test moved the robe's lower
// back once the butt's bones were written there too). Cloth Follows Body writes every change the mod made to the played body's
// shape bones (BM_*, MH_*, the worn garments' GM_*: place, turn and size) into those copies; the probe looks at what is where.
// Here, in the game's workers: arithmetic and copies into fixed buffers only, no natives, no allocation, no logging, no waiting.
namespace cloth {
constexpr int kJobs = 32, kPoses = 8;
std::atomic<bool> g_probing{false};   // the probe is on (the script thread starts and ends it)
std::atomic<bool> g_fault{false};     // a read of ours went wrong in a worker: the probe and the follow off for the session
// (0.73.13) Cloth Follows Body
std::atomic<float> g_folPct{1.f};     // the menu's (1: 100 %; 0: off); its saved value comes through the row's callback
std::atomic<float> g_folK{0.f};       // how much of it now, eased by the script thread (never a jump)
std::atomic<float> g_bellyPct{1.f}, g_bellyK{0.f};  // (0.73.18) Cloth Follows Belly's slider and how much of it now (eased the same way)
// (0.73.28) Belly Shape in Cloth: the slider (1: 100 %; 0: off, nothing of it listed or written) and how much of it now (eased the same way);
// g_shapeListed: its bones are in the follow's list (the script thread's; a change binds again). Those bones (kShapeShp) get 0.73.13's whole
// change, the place and the turn, as the mod has them in the skeleton, times the slider; no sizes. kShapeTurnMost: a turn at most 30 degrees.
std::atomic<float> g_shapePct{1.f}, g_shapeK{0.f};
std::atomic<bool> g_shapeListed{false};
constexpr int kShapeShp = -400;
constexpr float kShapeTurnMost = 0.5236f;
// (0.73.45) Top Shape in Cloth: the same whole change (place and turn, as the skeleton has it, times the slider; no sizes) for the worn tops', jackets' and
// dresses' own bones above the waist: the chest, the upper back, the shoulders, the neck, the armpits, the arms (kTopShp). A slider (Room in Clothes,
// Chest Reach) or the clothes following her shape moves such a bone in the skeleton: the solid part on it moves, and the simulated cloth hung on the same
// bone stayed where the game's copies have it, a sharp step between the two. Never the waist (Spine0-2: the belly's), the hips, the butt or the legs.
// Its own slider; its bones are evidence of the layout as Belly Shape in Cloth's are (grp 3). Listed before Lower Sternum's: while it is on, those bones take
// the whole change (their Lower Sternum room is in it).
std::atomic<float> g_topPct{1.f}, g_topK{0.f};
std::atomic<bool> g_topListed{false};
constexpr int kTopShp = -500;
// (0.73.46) The body the follow works on. In the wardrobe the game shows a double of her (the preview), not the played body: every slider of the follow
// went to 0 there (quiet), and the double's cloth never had the mod's changes at all, so Room in Clothes moved the solid parts and left the cloth (the user:
// the sliders "had no effect" in the wardrobe). g_folWant: the script thread's choice (0: the played body; else the double's ped, a double and no scene);
// g_folPed: the one the follow lists are made for now. A change eases every slider out on the old body first, then binds again for the new one.
std::atomic<uintptr_t> g_folWant{0}, g_folPed{0};
// (0.73.22) Cloth Room From Belly and Cloth Room From Butt: a constant room out along the skin's way out, on top of the follow's push (metres; 0: off),
// the menu's and how much of it now (eased by the script thread, kRoomRate). Only while that follow's slider is above 0, and times its k up to 1.
std::atomic<float> g_roomBelly{0.005f}, g_roomBellyK{0.f}, g_roomButt{0.005f}, g_roomButtK{0.f};
std::atomic<bool> g_follow{false};    // its bones are listed and the pose says what it changed (the script thread's)
std::atomic<bool> g_folLive{false};   // and the copies may be written now
std::atomic<bool> g_draining{false};  // off, but what it wrote may still be in the game's buffers: copies of those get the game's values back
std::atomic<uint64_t> g_folW[3], g_folCopies{0}, g_folBack{0}, g_folNo[4];  // values written (place, turn, size), copies written into, values put back; refused: (0) not as copied, (1) not the game's value there, (2) not a pose frame's copy, (3) shared owner
bool following() { return g_follow.load(std::memory_order_relaxed); }
bool draining() { return g_draining.load(std::memory_order_relaxed); }
bool wanted() { return (g_probing.load(std::memory_order_relaxed) || following() || draining()) && !g_fault.load(std::memory_order_relaxed); }

// What the pose of the played body had for each bone of the probe's list: the game's own place and ours after everything (local, metres).
// One writer (the pose of the played skeleton), any readers (copy jobs): two buffers and a count; a reader checks the count
// didn't move while it read.
struct PoseNow { uintptr_t skel = 0; double at = 0; int n = 0; int bone[kClothBones] = {}; int16_t fol[kClothBones] = {}; float game[kClothBones][3] = {}, after[kClothBones][3] = {}; };
PoseNow g_pose[2];
std::atomic<uint32_t> g_poseSeq{0};
bool readPose(PoseNow& out) {
    for (int tries = 0; tries < 2; ++tries) {
        const uint32_t s = g_poseSeq.load(std::memory_order_acquire);
        if (!s) return false;
        memcpy(&out, &g_pose[s & 1], sizeof out);
        std::atomic_thread_fence(std::memory_order_acquire);
        if (g_poseSeq.load(std::memory_order_relaxed) == s) return true;
    }
    return false;
}
// The game's own place of each bone: what the skeleton had before we moved anything, unless that is still exactly what we left
// there last time (the game didn't pose it again), when the one before stands. Pose threads only, the played body only.
struct Keep1 { int bone = -1; float b[3] = {}, l[3] = {}; bool seen = false; };
Keep1 g_keep[kClothBones];
int slotIn(const int16_t* at, int n, uint32_t count, int bone) { return bone >= 0 && bone < int(count) && at[bone] >= 0 && at[bone] < n ? int(at[bone]) : -1; }
void poseIn(const ClothBones& c, uintptr_t buf, int n, const int16_t* at, uint32_t count) {
    for (int i = 0; i < c.n && i < kClothBones; ++i) {
        Keep1& q = g_keep[i];
        if (q.bone != c.bone[i]) q = Keep1{}, q.bone = c.bone[i];
        const int slot = slotIn(at, n, count, c.bone[i]);
        if (slot < 0) { q.seen = false; continue; }
        const float* d = reinterpret_cast<const float*>(buf + size_t(slot) * 48) + 4;
        if (!(q.seen && d[0] == q.l[0] && d[1] == q.l[1] && d[2] == q.l[2])) memcpy(q.b, d, 12);
    }
}
void poseOut(const ClothBones& c, uintptr_t skel, uintptr_t buf, int n, const int16_t* at, uint32_t count) {
    const uint32_t s = g_poseSeq.load(std::memory_order_relaxed);
    PoseNow& p = g_pose[(s + 1) & 1];
    p.skel = skel, p.at = realNow(), p.n = std::min(c.n, kClothBones);
    for (int i = 0; i < p.n; ++i) {
        Keep1& q = g_keep[i];
        const int slot = q.bone == c.bone[i] ? slotIn(at, n, count, c.bone[i]) : -1;
        p.bone[i] = slot >= 0 ? c.bone[i] : -1, p.fol[i] = c.fol[i];
        if (slot < 0) { q.seen = false; continue; }
        const float* d = reinterpret_cast<const float*>(buf + size_t(slot) * 48) + 4;
        memcpy(p.after[i], d, 12), memcpy(p.game[i], q.b, 12);
        memcpy(q.l, d, 12), q.seen = true;
    }
    g_poseSeq.store(s + 1, std::memory_order_release);
}
void poseInGuarded(const ClothBones& c, uintptr_t buf, int n, const int16_t* at, uint32_t count) {
    __try {
        poseIn(c, buf, n, at, count);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fault.store(true);
    }
}
void poseOutGuarded(const ClothBones& c, uintptr_t skel, uintptr_t buf, int n, const int16_t* at, uint32_t count) {
    __try {
        poseOut(c, skel, buf, n, at, count);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fault.store(true);
    }
}

// ---- (0.73.13) Cloth Follows Body: what the pose changed ----
// A slot of the skeleton: rotation 0-3, place 4-6, size 8-10. Per bone of the list: the game's own slot (kept the same way as Keep1,
// one channel at a time) and ours after everything.
struct FKeep { int bone = -1; bool seen = false; float b[12] = {}, l[12] = {}, push = 0;  // (push, 0.73.14: a Butt Follow bone's push straight back in the copies, eased)
    float live[3] = {}, margin = 0, sx[3] = {}, sv[3] = {}; bool sOn = false; int hold = 0; float rm[3] = {}; };  /* (rm, 0.73.24: a Lower Sternum bone's room in the copies, eased) */  // (hold, 0.73.22: poses since the belly's swing there was last known)  // (0.73.19) a belly bone: the belly's live swing at it (local, barely evened out), the margin while it moves fast, the optional spring
// (0.73.19) Cloth Follows Belly follows the belly as it moves: its push is the skin's rest shape under it (evened out over 0.3 s, as before)
// plus the belly's live swing there, now (the springs of the belly physics: forward, back, up, down), evened out over kLiveTau only, and
// a margin out of kLiveMargin at most while the swing is fast (kLiveFast metres a second or faster: all of it), let go over kMarginGo.
// kBellySpring (off): the push goes through a light spring of its own (kSpringHz, kSpringZeta), so the hem lags and sways; the game's cloth
// already sways by itself once its anchors move, and a lag lets the belly through as it swings out, so it is not needed.
// (0.73.20) The live part is the belly's front where the garment covers it, not the garment bone's own swing in the skeleton (those bones lie at the
// belly's sides and got a fifth of its swing: the hem lagged and the belly came through it on every step). kLiveTau 0: not evened out at all (the
// belly's springs are smooth already; 12 ms left a quarter of each frame's swing behind). kLiveMargin 2 cm (was 1): a copy may be made from a pose
// a frame old, and the front moves up to about 1 m/s. kBellyMost: a belly bone's whole push (rest shape up to 15 cm, its swing and the margin) at most 20 cm.
constexpr float kLiveTau = 0.f, kLiveMargin = 0.02f, kLiveFast = 0.3f, kMarginGo = 0.25f, kFolMost = 0.15f, kBellyMost = 0.20f;
// (0.73.22, the 0.73.20 review) With kLiveTau 0 a pose without the belly's swing (its parent's slot missing, the belly block skipped, a swing not
// finite) dropped the live part to 0 for that frame and back the next, and the margin jumped with it. Now the last live part is held for up to
// kLiveHold poses, then let go with a time constant of kLiveGo (gone in about 0.1 s). And the live part moves at most kLiveStep a pose, or
// kLiveSpeed metres a second at a low frame rate (the belly's front moves up to about 1 m/s): no one-frame spike. The margin comes in at most
// kMarginStep a pose or kMarginRise metres a second (was: all at once). kRoomMost: Cloth Room From Belly / Butt at most 5 cm; kRoomRate: eased.
constexpr int kLiveHold = 5;
constexpr float kLiveGo = 0.035f, kLiveStep = 0.03f, kLiveSpeed = 1.5f, kMarginStep = 0.005f, kMarginRise = 0.15f, kRoomMost = 0.05f, kRoomRate = 0.04f;
constexpr bool kBellySpring = false;
// (0.73.24) Room in Clothes' Lower Sternum in the copies: a follow bone with shp at kSternShp - i or below is x[i], a lower-sternum garment bone
// (GM_*_C_Spine3_CF, LF, RF) with that row not 0. It gets that room alone (no rest-shape push, no swing, no breath, no margin), eased by kRoomRate,
// times Cloth Follows Belly's k up to 1, at most kSternMost; its own group (grp 2) in the copies, kept out of the layout's evidence (cloth_copies.inc).
constexpr int kSternShp = -1000;
constexpr float kSternMost = 0.10f;
constexpr float kSpringHz = 3.f, kSpringZeta = 0.45f;
// For cloth_follow.txt, per belly bone (the pose thread writes, the script thread reads and starts the most again every 5 s): metres
std::atomic<float> g_bfBase[kBellyF], g_bfLive[kBellyF], g_bfLiveMost[kBellyF], g_bfMarginMost[kBellyF];
std::atomic<float> g_bfFront[kBellyF], g_bfFrontMost[kBellyF], g_bfScale[kBellyF], g_bfMix[kBellyF], g_bfShare[kBellyF];  // (0.73.20) the belly front's swing there (the skeleton's space), the parent's size, the springs' mix, the near skin's share
std::atomic<int> g_bfFrom[kBellyF];
std::atomic<uint32_t> g_bfHeld[kBellyF], g_bfClamped[kBellyF];  // (0.73.22) poses the live part was held (the swing not known there), and poses its step was cut
void keepMost(std::atomic<float>& a, float v) { if (v > a.load(std::memory_order_relaxed)) a.store(v, std::memory_order_relaxed); }
FKeep g_fkeep[kFollow];
uintptr_t g_fkeepSkel = 0;
// One bone the mod changed: the game's own values (the copies hold those where nobody wrote yet) and the change, already times
// the slider: added to the place and the size, the turn after the game's (local). ch: 1 place, 2 turn, 4 size.
struct Fol { int16_t bone = -1, idx = -1; uint8_t ch = 0; int8_t sz = 0, grp = 0;  /* grp (0.73.18 review): 0 the butt, 1 the belly: each its own layout check; (0.73.24) 2 Lower Sternum: no evidence of its own, the belly's answer */ float skin = 0, base = 0, live = 0, room = 0;  /* (0.73.19) a belly bone's: its push out of the rest shape (and margin), and the live swing in it, metres; (0.73.22) the room in it */ float gt[3] = {}, gq[4] = {}, gs[3] = {}, dt[3] = {}, dq[4] = {}, ds[3] = {}; };
struct FolNow { uintptr_t skel = 0; double at = 0; float k = 0; int n = 0, listed = 0; Fol f[kFollow]; };
// Four buffers: a reader uses the newest in place; the pose writes the next one, so a reader is only ever overtaken if the pose
// runs three more times while one copy is made (it runs once a frame).
FolNow g_fol[4];
std::atomic<uint32_t> g_folSeq{0};
const FolNow* folNewest() {
    const uint32_t s = g_folSeq.load(std::memory_order_acquire);
    return s ? &g_fol[s & 3] : nullptr;
}
bool same3(const float* a, const float* b) { return a[0] == b[0] && a[1] == b[1] && a[2] == b[2]; }
bool same4(const float* a, const float* b) { return a[0] == b[0] && a[1] == b[1] && a[2] == b[2] && a[3] == b[3]; }
void followIn(const FollowBones& c, uintptr_t skel, uintptr_t buf, int n, const int16_t* at, uint32_t count) {
    if (g_fkeepSkel != skel) {
        for (FKeep& q : g_fkeep) q = FKeep{};
        g_fkeepSkel = skel;
    }
    for (int i = 0; i < c.n && i < kFollow; ++i) {
        FKeep& q = g_fkeep[i];
        if (q.bone != c.bone[i]) q = FKeep{}, q.bone = c.bone[i];
        const int slot = slotIn(at, n, count, c.bone[i]);
        if (slot < 0) { q.seen = false; continue; }
        const float* d = reinterpret_cast<const float*>(buf + size_t(slot) * 48);
        if (!q.seen) { memcpy(q.b, d, 48); continue; }
        if (!same4(d, q.l)) memcpy(q.b, d, 16);
        if (!same3(d + 4, q.l + 4)) memcpy(q.b + 4, d + 4, 12);
        if (!same3(d + 8, q.l + 8)) memcpy(q.b + 8, d + 8, 12);
    }
}
bool unit4(const float* q) {
    const float n = q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3];
    return n > 0.998f && n < 1.002f;  // (not a number: false)
}
// q to the power k (k from 0 to 2): the same axis, k times the angle
void quatPow(const float* q, float k, float* o) {
    float w = q[3], x = q[0], y = q[1], z = q[2];
    if (w < 0) w = -w, x = -x, y = -y, z = -z;
    const float s = std::sqrt(x * x + y * y + z * z);
    if (!(s > 1e-7f)) { o[0] = o[1] = o[2] = 0, o[3] = 1; return; }
    const float half = std::atan2(s, w) * k, sn = std::sin(half) / s;
    o[0] = x * sn, o[1] = y * sn, o[2] = z * sn, o[3] = std::cos(half);
}
void followOut(const FollowBones& c, const Shp* x, int nx, const BellyF* bf, int nbf, const Swing* sw, uintptr_t skel, uintptr_t buf, int n, const int16_t* at, uint32_t count) {
    const uint32_t s = g_folSeq.load(std::memory_order_relaxed);
    FolNow& p = g_fol[(s + 1) & 3];
    const float kButt = std::max(0.f, std::min(2.f, g_folK.load(std::memory_order_relaxed))), kBelly = std::max(0.f, std::min(2.f, g_bellyK.load(std::memory_order_relaxed)));
    const float rSh = g_shapeK.load(std::memory_order_relaxed), kShape = std::isfinite(rSh) ? std::max(0.f, std::min(2.f, rSh)) : 0.f;  // (0.73.28) Belly Shape in Cloth, eased
    const float rTp = g_topK.load(std::memory_order_relaxed), kTop = std::isfinite(rTp) ? std::max(0.f, std::min(2.f, rTp)) : 0.f;  // (0.73.45) Top Shape in Cloth, eased
    const bool seen = sw && sw->skinSeen;
    p.skel = skel, p.at = realNow(), p.k = std::max(std::max(std::max(kButt, kBelly), kShape), kTop), p.n = 0, p.listed = c.n;
    static double lastAt = -1;  // (0.73.15) the push changes slowly: a low-pass of 0.3 s, by the time since the last pose
    const double since = lastAt < 0 ? 0.0 : std::min(0.1, std::max(0.0, p.at - lastAt));
    lastAt = p.at;
    const float alpha = float(1.0 - std::exp(-since / 0.3));
    const float aLive = kLiveTau > 0 ? float(1.0 - std::exp(-since / double(kLiveTau))) : 1.f, aGo = float(1.0 - std::exp(-since / double(kMarginGo)));  // (0.73.19)
    const float stepMost = std::max(kLiveStep, kLiveSpeed * float(since)), marginUp = std::max(kMarginStep, kMarginRise * float(since)), letGo = float(std::exp(-since / double(kLiveGo)));  // (0.73.22)
    const float rB = g_roomBellyK.load(std::memory_order_relaxed), rT = g_roomButtK.load(std::memory_order_relaxed);  // (0.73.22) the room, eased; with the follow's k up to 1
    const float roomBelly = std::isfinite(rB) ? std::max(0.f, std::min(kRoomMost, rB)) * std::min(1.f, kBelly) : 0.f, roomButt = std::isfinite(rT) ? std::max(0.f, std::min(kRoomMost, rT)) * std::min(1.f, kButt) : 0.f;
    for (int i = 0; i < c.n && i < kFollow; ++i) {
        FKeep& q = g_fkeep[i];
        const int slot = q.bone == c.bone[i] && g_fkeepSkel == skel ? slotIn(at, n, count, c.bone[i]) : -1;
        if (slot < 0) { q.seen = false; continue; }
        const float* d = reinterpret_cast<const float*>(buf + size_t(slot) * 48);
        memcpy(q.l, d, 48), q.seen = true;
        const bool top = !kFollowWholeBody && c.shp[i] == kTopShp;  // (0.73.45) Top Shape in Cloth's: the same as Belly Shape in Cloth's, under its own slider
        const bool shape = !kFollowWholeBody && (c.shp[i] == kShapeShp || top);  // (0.73.28) Belly Shape in Cloth's: the whole change, place and turn
        const bool stern = !kFollowWholeBody && c.shp[i] <= kSternShp;  // (0.73.24) Room in Clothes' Lower Sternum: under Cloth Follows Belly's slider too
        const bool belly = !kFollowWholeBody && c.shp[i] <= -2 && !stern && !shape;  // (0.73.18) a garment's bone in front of the belly: Cloth Follows Belly's slider
        const float k = top ? kTop : shape ? kShape : belly || stern ? kBelly : kButt;
        if (k <= 0) { q.push = 0, q.margin = 0, q.sOn = false, q.hold = 0; for (int a = 0; a < 3; ++a) q.live[a] = 0, q.rm[a] = 0; continue; }
        Fol& f = p.f[p.n];
        f.ch = 0, f.sz = c.size[i], f.skin = 0, f.grp = belly ? 1 : stern ? 2 : shape ? 3 : 0;  // (0.73.28: grp 3, Belly Shape in Cloth's: the others' answer, its own only when they have none)
        if (stern) {  // (0.73.24) its own room alone, in the parent's own units (x[].rsK, the pose's), eased by kRoomRate
            const int xi = kSternShp - c.shp[i];
            if (xi < 0 || xi >= nx || x[xi].rsUp < 0) continue;
            const Shp& e = x[xi];
            const float kL = std::min(1.f, k);
            float aim[3];
            for (int a = 0; a < 3; ++a) aim[a] = e.Rs[a] * e.rsK[a] * kL;
            float al = std::sqrt(aim[0] * aim[0] + aim[1] * aim[1] + aim[2] * aim[2]);
            if (!std::isfinite(al)) { for (int a = 0; a < 3; ++a) q.rm[a] = 0; continue; }
            if (al > kSternMost) { for (float& v : aim) v *= kSternMost / al; }
            const float dx = aim[0] - q.rm[0], dy = aim[1] - q.rm[1], dz = aim[2] - q.rm[2], dl = std::sqrt(dx * dx + dy * dy + dz * dz), most = kRoomRate * float(since);
            const float go = dl > most && dl > 0 ? most / dl : 1.f;
            q.rm[0] += dx * go, q.rm[1] += dy * go, q.rm[2] += dz * go;
            const float len = std::sqrt(q.rm[0] * q.rm[0] + q.rm[1] * q.rm[1] + q.rm[2] * q.rm[2]);
            if (!std::isfinite(len)) { for (int a = 0; a < 3; ++a) q.rm[a] = 0; continue; }
            if (!(len > 5e-4f)) continue;
            for (int a = 0; a < 3; ++a) f.dt[a] = q.rm[a];
            f.ch = 1, f.room = len;
            f.bone = int16_t(c.bone[i]), f.idx = int16_t(i);
            memcpy(f.gt, q.b + 4, 12), memcpy(f.gq, q.b, 16), memcpy(f.gs, q.b + 8, 12);
            ++p.n;
            continue;
        }
        if (belly) {  // (0.73.18) out along the skin's way out, as far as the belly's skin under it came out, times the slider (as the butt's)
            const int j = -2 - c.shp[i];
            if (j >= nbf || !seen) continue;
            const BellyF& e = bf[j];
            float skin = 0;
            for (int g = 0; g < e.nf && g < 4; ++g) skin += e.fw[g] * sw->skinOut[e.fr[g]][e.fc[g]];
            skin = std::isfinite(skin) ? std::max(0.f, skin) : 0.f;
            const float want = std::min(kFolMost, skin * k);
            q.push += (want - q.push) * alpha;
            // (0.73.19) and the belly's live swing at it, now: the slider brings it in up to 100 % (it is the skin's own movement: not more at 200 %)
            const float kL = std::min(1.f, k);
            float was[3], tot[3];
            // (0.73.22) the swing not known in this pose: the last one held for kLiveHold poses, then let go over about 0.1 s (was: 0 at once, and back)
            float aim[3];
            bool held = false, cut = false;
            if (e.liveOn) { q.hold = 0; for (int a = 0; a < 3; ++a) aim[a] = e.live[a] * kL; }
            else if (q.hold < kLiveHold) { ++q.hold, held = true; for (int a = 0; a < 3; ++a) aim[a] = q.live[a]; }
            else { held = true; for (int a = 0; a < 3; ++a) aim[a] = q.live[a] * letGo; }
            for (int a = 0; a < 3; ++a) was[a] = q.live[a], q.live[a] += (aim[a] - q.live[a]) * aLive;
            float mv = std::sqrt((q.live[0] - was[0]) * (q.live[0] - was[0]) + (q.live[1] - was[1]) * (q.live[1] - was[1]) + (q.live[2] - was[2]) * (q.live[2] - was[2]));
            if (std::isfinite(mv) && mv > stepMost) {  // (0.73.22) at most kLiveStep a pose (kLiveSpeed m/s): no one-frame spike
                for (int a = 0; a < 3; ++a) q.live[a] = was[a] + (q.live[a] - was[a]) * (stepMost / mv);
                mv = stepMost, cut = true;
            }
            const float speed = since > 1e-4 ? mv / float(since) : 0.f, mt = kLiveMargin * kL * std::min(1.f, speed / kLiveFast);
            q.margin = std::isfinite(mt) && mt > q.margin ? std::min(mt, q.margin + marginUp) : q.margin + ((std::isfinite(mt) ? mt : 0.f) - q.margin) * aGo;  // (0.73.22: in by marginUp a pose at most; let go slowly)
            for (int a = 0; a < 3; ++a) tot[a] = e.nOut[a] * (q.push + q.margin + roomBelly) + q.live[a];  // (0.73.22) and Cloth Room From Belly, out along the skin's way out
            if (j < kBellyF) {
                if (held) g_bfHeld[j].fetch_add(1, std::memory_order_relaxed);
                if (cut) g_bfClamped[j].fetch_add(1, std::memory_order_relaxed);
            }
            if constexpr (kBellySpring) {  // (off) the hem lags and sways on a spring of its own
                if (!q.sOn) for (int a = 0; a < 3; ++a) q.sx[a] = tot[a], q.sv[a] = 0;
                q.sOn = true;
                const float om = 6.2831853f * kSpringHz, ks = om * om, cs = 2.f * kSpringZeta * om;
                const int steps = std::max(1, std::min(32, int(std::ceil(since * 240.0))));
                const float h = float(since) / float(steps);
                for (int t = 0; t < steps && h > 0; ++t)
                    for (int a = 0; a < 3; ++a) q.sv[a] += (ks * (tot[a] - q.sx[a]) - cs * q.sv[a]) * h, q.sx[a] += q.sv[a] * h;
                for (int a = 0; a < 3; ++a) tot[a] = q.sx[a];
            }
            float len = std::sqrt(tot[0] * tot[0] + tot[1] * tot[1] + tot[2] * tot[2]);
            if (!std::isfinite(len)) {  // (something went wrong: the live part and the spring start again, this bone not written now)
                q.margin = 0, q.sOn = false, q.hold = 0;
                for (int a = 0; a < 3; ++a) q.live[a] = 0;
                continue;
            }
            if (len > kBellyMost) { for (float& v : tot) v *= kBellyMost / len; len = kBellyMost; }  // (everything together at most 20 cm, 0.73.20: the rest shape alone may be 15; the per-slot limit is the push and 3 cm)
            if (j < kBellyF) {
                const float lv = std::sqrt(q.live[0] * q.live[0] + q.live[1] * q.live[1] + q.live[2] * q.live[2]);
                g_bfBase[j].store(q.push + q.margin, std::memory_order_relaxed), g_bfLive[j].store(lv, std::memory_order_relaxed), g_bfFrom[j].store(e.from, std::memory_order_relaxed);
                keepMost(g_bfLiveMost[j], lv), keepMost(g_bfMarginMost[j], q.margin);
                g_bfFront[j].store(e.liveOn ? e.front : 0.f, std::memory_order_relaxed), g_bfScale[j].store(e.scale, std::memory_order_relaxed);  // (0.73.20)
                g_bfMix[j].store(e.mix, std::memory_order_relaxed), g_bfShare[j].store(e.share, std::memory_order_relaxed);
                if (e.liveOn) keepMost(g_bfFrontMost[j], e.front);
            }
            if (!(q.push > 5e-4f) && !(len > 5e-4f)) continue;
            for (int a = 0; a < 3; ++a) f.dt[a] = tot[a];
            f.ch = 1, f.skin = skin, f.base = q.push + q.margin, f.room = roomBelly, f.live = std::sqrt(q.live[0] * q.live[0] + q.live[1] * q.live[1] + q.live[2] * q.live[2]);
            f.bone = int16_t(c.bone[i]), f.idx = int16_t(i);
            memcpy(f.gt, q.b + 4, 12), memcpy(f.gq, q.b, 16), memcpy(f.gs, q.b + 8, 12);
            ++p.n;
            continue;
        }
        if (!kFollowWholeBody && c.shp[i] >= 0) {  // (0.73.14) a garment's bone behind the butt: straight back, as far as the skin under it came out, times the slider
            if (c.shp[i] >= nx) continue;
            const Shp& e = x[c.shp[i]];
            const float want = std::isfinite(e.skin) ? std::min(0.15f, std::max(0.f, e.skin * k)) : 0.f;
            q.push += (want - q.push) * alpha;  // (0.73.15: low-pass 0.3 s; was 0.1 a frame, whatever the frame's length)
            const float out = std::min(kFolMost, q.push + roomButt);  // (0.73.22) and Cloth Room From Butt; the whole still at most 15 cm
            if (!(out > 5e-4f)) continue;
            for (int a = 0; a < 3; ++a) f.dt[a] = e.nOut[a] * out;
            f.ch = 1, f.skin = e.skin, f.room = std::max(0.f, out - q.push);
            f.bone = int16_t(c.bone[i]), f.idx = int16_t(i);
            memcpy(f.gt, q.b + 4, 12), memcpy(f.gq, q.b, 16), memcpy(f.gs, q.b + 8, 12);
            ++p.n;
            continue;
        }
        if (!kFollowWholeBody && !kFollowSkin && !shape) continue;  // (0.73.15: the butt's own skin bones are not written; 0.73.28: Belly Shape in Cloth's are)
        float dt[3], ds[3];
        for (int a = 0; a < 3; ++a) dt[a] = d[4 + a] - q.b[4 + a], ds[a] = d[8 + a] - q.b[8 + a];
        const float lt = std::fabs(dt[0]) + std::fabs(dt[1]) + std::fabs(dt[2]), ls = std::fabs(ds[0]) + std::fabs(ds[1]) + std::fabs(ds[2]);
        if (std::isfinite(lt) && lt > 5e-5f && lt < 1.f) {  // (more than 0.05 mm, less than a metre)
            f.ch |= 1;
            const float len = std::sqrt(dt[0] * dt[0] + dt[1] * dt[1] + dt[2] * dt[2]) * k, cap = len > 0.15f ? 0.15f / len : 1.f;  // (0.73.14: at most 15 cm)
            for (int a = 0; a < 3; ++a) f.dt[a] = dt[a] * k * cap;
        }
        if (std::isfinite(ls) && ls > 1e-4f && ls < 6.f && (kFollowWholeBody || (kFollowSizes && c.size[i] > 0))) {  // (0.73.14: the butt's two skin bones alone; 0.73.15: not at all, kFollowSizes)
            f.ch |= 4;
            for (int a = 0; a < 3; ++a) f.ds[a] = std::max(-1.f, std::min(1.f, ds[a] * k));  // (review: at most one size more or less)
        } else if (shape) for (int a = 0; a < 3; ++a) f.ds[a] = std::isfinite(ls) && ls < 6.f ? ds[a] : 0.f;  // (0.73.28) for the report alone: the mod's size change there (not written)
        if ((kFollowWholeBody || shape) && unit4(q.b) && unit4(d) && quatFar(q.b, d) > 1e-7f) {  // (0.73.14: no turns unless the whole body; 0.73.28: and Belly Shape in Cloth's)
            const float inv[4] = {-q.b[0], -q.b[1], -q.b[2], q.b[3]};
            float r[4];
            quatMul(inv, d, r);  // the game's, then this: ours (a turn in the bone's own frame)
            if (unit4(r)) {
                float kt = k;
                if (shape) {  // (0.73.28) at most kShapeTurnMost
                    const float ang = 2.f * std::acos(std::min(1.f, std::fabs(r[3])));
                    if (std::isfinite(ang) && ang * kt > kShapeTurnMost) kt = ang > 1e-6f ? kShapeTurnMost / ang : 0.f;
                }
                if (kt > 0) quatPow(r, kt, f.dq), f.ch |= 2;
            }
        }
        if (!f.ch) continue;
        f.bone = int16_t(c.bone[i]), f.idx = int16_t(i);
        memcpy(f.gt, q.b + 4, 12), memcpy(f.gq, q.b, 16), memcpy(f.gs, q.b + 8, 12);
        ++p.n;
    }
    g_folSeq.store(s + 1, std::memory_order_release);
}
void followInGuarded(const FollowBones& c, uintptr_t skel, uintptr_t buf, int n, const int16_t* at, uint32_t count) {
    __try {
        followIn(c, skel, buf, n, at, count);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fault.store(true), g_folLive.store(false);
    }
}
void followOutGuarded(const FollowBones& c, const Shp* x, int nx, const BellyF* bf, int nbf, const Swing* sw, uintptr_t skel, uintptr_t buf, int n, const int16_t* at, uint32_t count) {
    __try {
        followOut(c, x, nx, bf, nbf, sw, skel, buf, n, at, count);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fault.store(true), g_folLive.store(false);
    }
}
// The frames the played body was posed from, as its pose jobs say (the owners' lock held): only a copy of one of these is written
// into; a copy into one of these (the game's stored state going back in as the next frame's start) gets the game's values back.
// (0.73.15) 32 of them, the oldest seen replaced (a frame seen again is new again: 0.73.13's 8, first in first out, missed some of the 11 the game
// goes round), and the newest pose job's frame kept apart: a copy of it is a copy of a pose frame even before the ring has it.
uintptr_t g_frames[32] = {};
uint32_t g_frameSeen[32] = {}, g_frameTick = 0;
std::atomic<uintptr_t> g_lastFrame{0};
std::atomic<uintptr_t> g_folOwner{0};  // the played body's owner, to pass over everybody else's copies without the lock
// (0.73.22) the layout last confirmed per group, butt and belly (cloth_copies.inc's kLayoutKeep; the owners' lock held). Cleared when the owner
// changes, when the follow switches on and in off(): g_frameTick stands still while nothing is wanted, so an old one must not count as fresh.
struct LayKeep { uintptr_t map = 0, owner = 0; uint32_t lim = 0, tick = 0; bool on = false; };
LayKeep g_lay[2];
void layForget() { g_lay[0] = LayKeep{}, g_lay[1] = LayKeep{}; }
// (review) The buffers the follow wrote into lately (its owner's lock held): a copy of one of them gets the game's values back wherever
// it carries exactly ours (the game's stored state going back in as the next frame's start, whatever its address). dirty: it may still
// hold ours; clean once the game copied into it again and we wrote nothing there.
struct Dst { uintptr_t a = 0; bool dirty = false; uint32_t tick = 0; };  // (tick, review: g_frameTick when we last wrote it)
Dst g_dst[16];
// (0.73.20, the 0.73.19 review) What the follow wrote into each of those buffers, place by place: the push written there. The push now changes by up
// to 2 cm a frame, so a buffer written a few frames ago holds an older push than the latest (g_fw): putting back takes out the one written there.
// over: more places than kDstW were written into it (then only the latest is known, as before 0.73.20). g_dwNow: the copy being made (the owners' lock held).
constexpr int kDstW = 768;  // (0.73.28: 160 -> 320, with Belly Shape in Cloth's bones too; 0.73.45: 768, with Top Shape in Cloth's: a hoodie and a jacket, place and turn)
struct DstW { uint16_t idx = 0, ix = 0; bool q = false; float t[4] = {}, t0[4] = {}; };  // (0.73.28) q: a turn (16 bytes) written there, not a place (12)
struct DstRec { int n = 0; bool over = false; DstW w[kDstW]; };
DstRec g_dw[16], g_dwNow;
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
        g_dst[i].dirty = true, g_dst[i].tick = g_frameTick;
        g_dw[i].n = g_dwNow.n, g_dw[i].over = g_dwNow.over;  // (0.73.20) a plain copy: what was there of ours before is gone; now just this
        memcpy(g_dw[i].w, g_dwNow.w, sizeof(DstW) * size_t(std::max(0, std::min(kDstW, g_dwNow.n))));
    } else if (i >= 0 && plain) g_dst[i].dirty = false, g_dw[i].n = 0, g_dw[i].over = false;  // (copied over whole by the game, nothing of ours added)
    g_dwNow.n = 0, g_dwNow.over = false;
    countDirty();
}
// (review) Ours lately: dirty, or written within the last 3 of her pose frames
bool dstRecent(int i) { return i >= 0 && (g_dst[i].dirty || g_frameTick - g_dst[i].tick <= 3); }
void noteFrame(uintptr_t frame, uintptr_t owner) {
    if (g_folOwner.exchange(owner, std::memory_order_relaxed) != owner) {  // (review) somebody else now: the old addresses mean nothing
        for (int i = 0; i < 32; ++i) g_frames[i] = 0, g_frameSeen[i] = 0;
        layForget();  // (0.73.22 review)
    }
    if (frame < 0x10000 || (frame & 3)) return;
    g_lastFrame.store(frame, std::memory_order_relaxed);
    for (int i = 0; i < 16; ++i) if (g_dst[i].a == frame) g_dst[i] = Dst{}, g_dw[i].n = 0, g_dw[i].over = false;  // (review: a buffer of ours that is a pose frame now is no longer ours to write)
    countDirty();
    ++g_frameTick;
    int old = 0;
    for (int i = 0; i < 32; ++i) {
        if (g_frames[i] == frame) { g_frameSeen[i] = g_frameTick; return; }
        if (g_frameSeen[i] < g_frameSeen[old]) old = i;
    }
    g_frames[old] = frame, g_frameSeen[old] = g_frameTick;
}
// (review) Pose frames lie 0x4000 apart: an address on that grid within 64 of the newest is taken for one, known or not
bool onFrameGrid(uintptr_t a) {
    const uintptr_t l = g_lastFrame.load(std::memory_order_relaxed);
    if (!l || !a) return false;
    const int64_t d = int64_t(a) - int64_t(l);
    return d % 0x4000 == 0 && d >= -64ll * 0x4000 && d <= 64ll * 0x4000;
}
bool isFrame(uintptr_t a) {
    if (a && a == g_lastFrame.load(std::memory_order_relaxed)) return true;
    for (int i = 0; i < 32; ++i)  // (review) only frames seen in the last 60 pose jobs: memory the game has given to something else since isn't one
        if (g_frames[i] && g_frames[i] == a && g_frameTick - g_frameSeen[i] < 60) return true;
    return false;
}

// The probe's catch while a sample is taken (a quarter of a second): every copy job of the played body's owner and every pose job
// of its skeleton. Workers add to it under a lock they only try (busy: that one is left out); the script thread reads it once
// the sample is closed. state: 0 nothing, 1 taking, 2 closed.
struct JobRec { uintptr_t to = 0, from = 0, owner = 0, map = 0; double at = 0; uint32_t lim = 0; uint8_t plain = 0, shared = 0, posed = 0, fromFrame = 0, toFrame = 0; int n = 0;
    int bone[kClothBones] = {}; uint16_t tix[kClothBones] = {}; float f[kClothBones][3] = {}, t[kClothBones][3] = {}; uint64_t ok = 0, wrote = 0;
    uint32_t fw[3] = {}, back = 0, no[4] = {}; uint8_t fch[kFollow] = {}; };  // (0.73.13) the follow: values written per channel, put back, refused; per bone of its list, the channels written (8: put back)
struct PoseRec { uintptr_t frame = 0, skel = 0, map = 0, owner = 0; double at = 0; int n = 0;
    int bone[kClothBones] = {}; uint16_t tix[kClothBones] = {}, rix[kClothBones] = {}; float f[kClothBones][3] = {}, s[kClothBones][3] = {}; uint64_t inF = 0, inS = 0; };
struct Cap { std::atomic<int> state{0}; std::atomic_flag lock = ATOMIC_FLAG_INIT; int nj = 0, np = 0; std::atomic<int> jobs{0}, others{0}, poses{0}; JobRec j[kJobs]; PoseRec p[kPoses]; };
Cap g_cap;
}  // namespace cloth
