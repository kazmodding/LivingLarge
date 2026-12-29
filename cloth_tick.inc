// Living Large (0.73.12-0.73.14): Probe Cloth Copies and Cloth Follows Body, the script thread's side, inside namespace cfit (cloth.inc
// and cloth_copies.inc have the workers'). The lists of bones are made when the played body is bound; the follow's slider is eased
// here; the probe takes ten samples a second apart (stand still for five, walk for five) and writes them to cloth_probe.txt, then looks
// at what holds the copies (5.2 and 5.3 of ModDev\cloth-sim\FINDINGS.md): guarded reads only, a few hundred at most, one object a tick.
namespace cloth {
std::atomic<bool> g_probeAsk{false};
std::map<int, std::string> g_names;  // bone -> name, of the probe's last list (script thread)
std::vector<std::string> g_folNames; // the follow's list, by its place in it (script thread)
int g_folBody = 0, g_folWorn = 0;    // how many of its bones are the body's and the worn garments'
double g_drainFrom = 0;              // when the follow went off (draining)
bool hasI(const char* s, const char* sub) {
    const size_t n = strlen(sub);
    for (; *s; ++s) if (!_strnicmp(s, sub, n)) return true;
    return false;
}
}  // namespace cloth
// (0.73.14) The bones Cloth Follows Body writes. By default the butt alone: the body's own skin bones of the butt (BM_/MH_ with "butt" in the
// name, BM_pelvisRear and BM_pelvisRearLo: the mod's change, the place, and for BM_L/R_Butt the size where the copies are seen to hold it) and the worn
// garments' bones Butt Follow moves (pushed straight back in the copies as far as the skin under them came out, times the slider). No thighs,
// knees, calves, hip sides, belly or chest, and no turns: in 0.73.13 those made the legs' cloth jumpy and wide. kFollowWholeBody (off) gives
// 0.73.13's list: every bone of her body's own model named BM_ or MH_ and every bone of the worn garments' parts. Never SKEL_, FB_, the head's or the hair's.
void followList(const Skel& s, SkelSet& k) {
    FollowBones& f = k.follow;
    f.n = 0;
    cloth::g_folNames.clear(), cloth::g_folBody = cloth::g_folWorn = 0;
    static bool full = false;
    auto add = [&](int bone, int shp, int size, const char* name) {
        if (bone < 0 || bone >= int(s.count)) return;
        for (int i = 0; i < f.n; ++i) if (f.bone[i] == bone) return;
        if (f.n >= kFollow) { if (!full) full = true, logf("cloth follows body: more than %d bones; the rest are left out", kFollow); return; }
        f.bone[f.n] = int16_t(bone), f.shp[f.n] = int16_t(shp), f.size[f.n] = int8_t(size), ++f.n;
        cloth::g_folNames.push_back(name && name[0] ? name : "?");
        ++(shp >= 0 || shp <= -2 ? cloth::g_folWorn : cloth::g_folBody);
    };
    char t[32];
    if (!kFollowWholeBody) {
        auto nameOf = [&](int bone) {
            t[0] = 0;
            eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) { if (bone >= int(first) && bone < int(first) + n) boneName(list + size_t(bone - int(first)) * 0x50, t, sizeof t); });
            return t;
        };
        add(boneIndex(s.obj, "BM_L_Butt"), -1, 1, "BM_L_Butt");
        add(boneIndex(s.obj, "BM_R_Butt"), -1, 2, "BM_R_Butt");
        eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) {
            if (first != 0) return;  // (the body's own model)
            char b[32];
            for (uint16_t j = 0; j < n; ++j) {
                if (!boneName(list + size_t(j) * 0x50, b, sizeof b)) continue;
                const bool helper = _strnicmp(b, "bm_", 3) == 0 || _strnicmp(b, "mh_", 3) == 0;
                if (helper && (cloth::hasI(b, "butt") || cloth::hasI(b, "pelvisrear"))) add(int(first + j), -1, 0, b);
            }
        });
        for (int i = 0; i < k.nx; ++i)
            if (const Shp& e = k.x[i]; e.bt > 0 && e.nf) add(e.bone, i, 0, nameOf(e.bone));
        for (int j = 0; j < k.nbf; ++j) add(k.bf[j].bone, -2 - j, 0, nameOf(k.bf[j].bone));  // (0.73.18) Cloth Follows Belly's
        // (0.73.45) Top Shape in Cloth: every worn garment's own bone above the waist (the chest, the upper back, the shoulders, the neck, the armpits, the
        // arms), while its slider is above 0 or easing out: the whole change, place and turn, as Belly Shape in Cloth's. Never the waist (Spine0 to Spine2:
        // the belly's), the hips, the butt or the legs, by name, and nothing resting lower than 10 cm over the pelvis but the arms'. After the butt's and the
        // belly's (a bone listed there stays what it was), before Lower Sternum's (while this is on, its bones take the whole change, their room in it).
        if (cloth::g_topListed.load()) {
            static const char* const kNot[] = {"thigh", "pelvis", "butt", "calf", "knee", "shin", "ankle", "foot", "toe", "_spine0", "_spine1", "_spine2"};
            int nt = 0, ng = 0;
            std::string said;
            eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) {
                char b[32];
                if (first == 0 || !boneName(list, b, sizeof b) || !garmentName(b)) return;  // (not the body's own model: a garment's part)
                bool any = false;
                for (uint16_t j = 0; j < n && first + j < s.count; ++j) {
                    if (!boneName(list + size_t(j) * 0x50, b, sizeof b) || !garmentName(b)) continue;
                    bool out = false;
                    for (const char* w : kNot) out = out || cloth::hasI(b, w);
                    float o[7];
                    if (out || !restOf(s, int(first + j), o) || !std::isfinite(o[6]) || (o[6] < 0.10f && !cloth::hasI(b, "arm"))) continue;
                    const int was = f.n;
                    add(int(first + j), cloth::kTopShp, 0, b);
                    if (f.n == was) continue;
                    ++nt, any = true;
                    if (said.size() < 1500) said += (said.empty() ? "" : " ") + std::string(b);
                }
                ng += any;
            });
            static std::string saidTp = "-";
            if (said != saidTp) saidTp = said, logf("top shape in cloth: %d garment bones above the waist listed, of %d garment parts (place and turn)%s%s", nt, ng, nt ? ": " : "", said.c_str());
        }
        {   // (0.73.24) Room in Clothes' Lower Sternum in the copies: the worn clothes' lower-sternum bones at the front (GM_*_C_Spine3_CF, LF, RF) that
            // have that row's room; nothing while it is 0 (then no x[] has rsUp). After the belly's: a bone already listed stays what it was.
            int nst = 0;
            std::string said;
            for (int i = 0; i < k.nx; ++i) {
                const Shp& e = k.x[i];
                if (e.rsUp < 0) continue;
                const char* nm = nameOf(e.bone);
                const size_t ln = strlen(nm);
                if (!cloth::hasI(nm, "_c_spine3_") || ln < 3 || !(_stricmp(nm + ln - 3, "_cf") == 0 || _stricmp(nm + ln - 3, "_lf") == 0 || _stricmp(nm + ln - 3, "_rf") == 0)) continue;
                const int was = f.n;
                add(e.bone, cloth::kSternShp - i, 0, nm);
                if (f.n > was) ++nst, said += (said.empty() ? "" : " ") + std::string(nm);
            }
            static std::string saidSt = "-";
            if (said != saidSt) saidSt = said, logf("cloth follows belly: Lower Sternum: %d garment bones of the lower sternum in the copies (its room alone)%s%s", nst, nst ? ": " : "", said.c_str());
        }
        // (0.73.28) Belly Shape in Cloth: 0.73.13's whole change (place and turn) for the belly's area alone, while its slider is above 0 or easing out.
        // The belly's own skin bones (kSkin's belly ones, and any other BM_/MH_ bone of her body named for the stomach or the belly), then the worn
        // garments' bones in front of and beside the belly and the waist (Spine0 to Spine2 at the front or the side: _CF _LF _RF _L _R; the pelvis's at the
        // front alone; never Spine3, the back, the hips, the thighs, the butt or the chest). Last, so every bone listed before keeps its place and what it does.
        if (cloth::g_shapeListed.load()) {
            int nb = 0, ng = 0;
            std::string said;
            auto addShape = [&](int bone, const char* nm, bool worn) {
                const int was = f.n;
                add(bone, cloth::kShapeShp, 0, nm);
                if (f.n == was) return;
                ++(worn ? ng : nb);
                if (said.size() < 1500) said += (said.empty() ? "" : " ") + std::string(nm);
            };
            for (const SkinBone& b : kSkin) if (b.zone == BELLY) addShape(boneIndex(s.obj, b.name), b.name, false);
            eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) {
                char b[32];
                if (first == 0) {  // (the body's own model)
                    for (uint16_t j = 0; j < n; ++j) {
                        if (!boneName(list + size_t(j) * 0x50, b, sizeof b)) continue;
                        const bool helper = _strnicmp(b, "bm_", 3) == 0 || _strnicmp(b, "mh_", 3) == 0;
                        if (helper && (cloth::hasI(b, "stomach") || cloth::hasI(b, "belly"))) addShape(int(first + j), b, false);
                    }
                    return;
                }
                if (!boneName(list, b, sizeof b) || !garmentName(b)) return;
                for (uint16_t j = 0; j < n && first + j < s.count; ++j) {
                    if (!boneName(list + size_t(j) * 0x50, b, sizeof b) || !garmentName(b)) continue;
                    const bool spine = cloth::hasI(b, "_c_spine0_") || cloth::hasI(b, "_c_spine1_") || cloth::hasI(b, "_c_spine2_"), pelvis = cloth::hasI(b, "_c_pelvis_");
                    if (!spine && !pelvis) continue;  // (not Spine3, the lower sternum: the chest's)
                    const size_t ln = strlen(b);
                    const char* end = ln >= 3 ? b + ln - 3 : b;
                    const bool front = !_stricmp(end, "_cf") || !_stricmp(end, "_lf") || !_stricmp(end, "_rf");
                    const bool side = ln >= 2 && (!_stricmp(b + ln - 2, "_l") || !_stricmp(b + ln - 2, "_r"));
                    if (front || (spine && side)) addShape(int(first + j), b, true);  // (the pelvis's sides are the hips': front only)
                }
            });
            static std::string saidSh = "-";
            if (said != saidSh) saidSh = said, logf("belly shape in cloth: %d of the belly's skin bones and %d garment bones in front of the belly listed (place and turn): %s", nb, ng, said.c_str());
        }
        return;
    }
    eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) {
        const bool body = first == 0;
        if (!body && !(boneName(list, t, sizeof t) && garmentName(t))) return;  // (the head, the hair, anything that isn't a garment)
        for (uint16_t j = 0; j < n; ++j) {
            if (!boneName(list + size_t(j) * 0x50, t, sizeof t)) continue;
            const bool in = body ? (_strnicmp(t, "bm_", 3) == 0 || _strnicmp(t, "mh_", 3) == 0) : garmentName(t);
            if (!in || first + j >= s.count) continue;
            add(int(first + j), -1, 0, t);
            if (!body) --cloth::g_folBody, ++cloth::g_folWorn;  // (a garment's, copied as the body's are)
        }
    });
}
// The bones the probe looks at: first Butt Follow's garment bones and the butt's own skin bones, then the body's around the pelvis and
// the thighs, then the worn garments' at the back of the hips and the thighs. fol: where each is in the follow's list.
void clothList(const Skel& s, SkelSet& k) {
    ClothBones& c = k.cloth;
    c.n = 0;
    auto nameOf = [&](int bone, char* t, size_t m) {
        t[0] = 0;
        eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) { if (bone >= int(first) && bone < int(first) + n) boneName(list + size_t(bone - int(first)) * 0x50, t, m); });
    };
    auto add = [&](int bone, const char* name) {
        if (bone < 0 || bone >= int(s.count)) return;
        for (int i = 0; i < c.n; ++i) if (c.bone[i] == bone) return;
        if (c.n >= kClothBones) return;
        c.bone[c.n] = bone, c.fol[c.n] = -1, snprintf(c.name[c.n], sizeof c.name[0], "%s", name && name[0] ? name : "?"), ++c.n;
    };
    char t[32];
    for (int i = 0; i < k.nx; ++i)
        if (const Shp& e = k.x[i]; e.bt > 0 && e.nf) nameOf(e.bone, t, sizeof t), add(e.bone, t);
    static const char* const kButt[] = {"BM_L_Butt", "BM_R_Butt"};
    static const char* const kBody[] = {"SKEL_Pelvis", "SKEL_L_Thigh", "SKEL_R_Thigh", "BM_pelvis", "BM_pelvisRear", "BM_pelvisRearLo", "BM_L_Pelvis", "BM_R_Pelvis",
                                        "BM_L_Thigh", "BM_R_Thigh", "MH_L_Butt", "MH_R_Butt", "MH_L_Thigh", "MH_R_Thigh"};
    for (const char* b : kButt) add(boneIndex(s.obj, b), b);
    for (const char* b : kBody) add(boneIndex(s.obj, b), b);
    static const char* const kWorn[] = {"thighbutt_cb", "thigh01_cb", "pelvis_cb", "pelvis_lb", "pelvis_rb", "thigh02_"};
    eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) {
        char b0[32];
        if (!boneName(list, b0, sizeof b0) || !garmentName(b0)) return;
        for (uint16_t j = 0; j < n && c.n < kClothBones; ++j) {
            if (!boneName(list + size_t(j) * 0x50, t, sizeof t) || !garmentName(t)) continue;
            bool in = false;
            for (const char* w : kWorn) in = in || cloth::hasI(t, w);
            if (in) add(int(first + j), t);
        }
    });
    for (int i = 0; i < c.n; ++i)
        for (int j = 0; j < k.follow.n; ++j) if (k.follow.bone[j] == c.bone[i]) { c.fol[i] = int16_t(j); break; }
    cloth::g_names.clear();
    for (int i = 0; i < c.n; ++i) cloth::g_names[c.bone[i]] = c.name[i];
}
namespace cloth {
const SkelSet* folSet() {  // (0.73.46) the follow's body: the played one, or the wardrobe's double
    const Set* S = g_live.load(std::memory_order_acquire);
    for (int i = 0; S && i < S->ns; ++i) if (S->s[i].fol) return &S->s[i];
    return nullptr;
}
std::string path() { return g_dir + "cloth_probe.txt"; }
// (0.73.79) Both files only with On the Screen > Detailed Log on, and each started afresh past 1 MB: cloth_follow.txt was written every 5 s
// on the game's thread (385 KB by 2026-12-28), a file opened, grown and shut each time (the user: "refine anything that could create a hitch")
bool fileRoom(const std::string& p) {
    if (!g_detailLog.load(std::memory_order_relaxed)) return false;
    WIN32_FILE_ATTRIBUTE_DATA a{};
    if (GetFileAttributesExW(wpath(p).c_str(), GetFileExInfoStandard, &a) && (a.nFileSizeHigh || a.nFileSizeLow > 1048576u)) DeleteFileW(wpath(p).c_str());
    return true;
}
// (0.73.79) the lines of one report kept, and written at once when the next report begins (a line a time opened the file 6-20 times a report)
std::string g_folBuf;
void folFlush() {
    if (g_folBuf.empty()) return;
    if (fileRoom(g_dir + "cloth_follow.txt")) { std::ofstream f(wpath(g_dir + "cloth_follow.txt"), std::ios::app); if (f) f << g_folBuf; }
    g_folBuf.clear();
}
void folPut(const std::string& line) {  // (0.73.15) cloth_follow.txt: what Cloth Follows Body writes and the stutter counter
    if (!g_detailLog.load(std::memory_order_relaxed)) return g_folBuf.clear();
    if (!line.empty() && line[0] == '\n') folFlush();
    g_folBuf += line, g_folBuf += '\n';
    if (g_folBuf.size() > 32768) folFlush();
}
void put(const std::string& line) {
    if (!fileRoom(path())) return;
    std::ofstream f(wpath(path()), std::ios::app);
    if (f) f << line << "\n";
}
// what the probe caught, copied out for the script thread
JobRec g_js[kJobs];
PoseRec g_ps[kPoses];
int g_nj = 0, g_np = 0, g_seenJobs = 0, g_seenPoses = 0, g_seenOthers = 0;
float dist(const float* a, const float* b) { const float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2]; return std::sqrt(x * x + y * y + z * z) * 1000.f; }  // mm
// A copy's value against the game's place and ours: G the game's, M ours, = both (we didn't move it), else mm from the game's.
std::string code(const float* v, const float* game, const float* after) {
    if (!std::isfinite(v[0] + v[1] + v[2])) return "nan";
    const float g = dist(v, game), m = dist(v, after);
    if (g < 0.05f && m < 0.05f) return "=";
    if (g < 0.05f) return "G";
    if (m < 0.05f) return "M";
    char b[16];
    snprintf(b, sizeof b, "%.1f", g);
    return b;
}
const char* nameOf(int bone) {
    const auto it = g_names.find(bone);
    return it == g_names.end() ? "?" : it->second.c_str();
}
std::string hex(uintptr_t a) { char b[24]; snprintf(b, sizeof b, "%llx", static_cast<unsigned long long>(a)); return b; }
// Where an address is among what the sample caught ("" when it isn't).
std::string which(uintptr_t a) {
    for (int i = 0; i < g_np; ++i) if (g_ps[i].frame == a) return "pose frame " + std::to_string(i + 1);
    for (int i = 0; i < g_nj; ++i) if (g_js[i].to == a) return "copy " + std::to_string(i + 1) + "'s to";
    return "";
}
std::string folState() {
    char b[64];
    if (!following()) return "Cloth Follows Body off";
    snprintf(b, sizeof b, "Cloth Follows Body %s at %.0f %%", g_folLive.load() ? "WRITING" : "not writing", g_folK.load() * 100.f);
    return b;
}
struct Tally { int moved = 0, game = 0, ours = 0, other = 0, absent = 0; };
void writeSample(int sample, const Ped& me) {
    char b[600];
    const Vector3 c = ENTITY::GET_ENTITY_COORDS(me, FALSE);
    PoseNow p;
    const bool have = readPose(p);
    const double age = have ? (realNow() - p.at) * 1000.0 : -1.0;
    snprintf(b, sizeof b, "\n== sample %d of 10 (%s), ped at %.2f %.2f %.2f, %s", sample + 1, sample < 5 ? "standing" : "walking", c.x, c.y, c.z, folState().c_str());
    put(b);
    snprintf(b, sizeof b, "the played body's pose: %s (skeleton %s, %.0f ms old); pose jobs caught %d of %d; copy jobs of its owner caught %d of %d; copy jobs of other owners %d",
             have ? "read" : "none yet", have ? hex(p.skel).c_str() : "-", age, g_np, g_seenPoses, g_nj, g_seenJobs, g_seenOthers);
    put(b);
    for (int i = 0; i < g_np; ++i) {
        const PoseRec& r = g_ps[i];
        snprintf(b, sizeof b, "pose job %d: frame %s, map %s, owner %s, skeleton %s, +%.1f ms", i + 1, hex(r.frame).c_str(), hex(r.map).c_str(), hex(r.owner).c_str(), hex(r.skel).c_str(), (r.at - (g_np ? g_ps[0].at : r.at)) * 1000.0);
        put(b);
    }
    const double t0 = g_nj ? g_js[0].at : 0;
    for (int i = 0; i < g_nj; ++i) {
        const JobRec& r = g_js[i];
        const std::string w = which(r.from);
        snprintf(b, sizeof b, "copy %d: to %s from %s%s%s%s, %u bytes, plain %d, map %s%s, owner %s%s, +%.1f ms; %s; the follow wrote place %u, turn %u, size %u, put back %u, refused %u (not as copied %u, not the game's value %u)",
                 i + 1, hex(r.to).c_str(), hex(r.from).c_str(), w.empty() ? "" : " (", w.c_str(), w.empty() ? "" : ")",
                 r.lim, int(r.plain), hex(r.map).c_str(), (g_np && r.map != g_ps[g_np - 1].map) ? " (not the last pose job's)" : "", hex(r.owner).c_str(), r.shared ? " SHARED" : "", (r.at - t0) * 1000.0,
                 !r.plain ? "not a plain copy: another layout, left alone" : r.fromFrame ? "a copy of a pose frame" : r.toFrame ? "into a pose frame (the stored state going back in)" : "neither from nor into a pose frame",
                 r.fw[0], r.fw[1], r.fw[2], r.back, r.no[0] + r.no[1] + r.no[2] + r.no[3], r.no[0], r.no[1]);
        put(b);
    }
    if (!have) { put("(no pose of the played body yet: is the mod Enabled and the character bound? see ViceHook.log)"); return; }
    put("bone                          index fol  |  our push mm (x y z = length) | pose frame: t# r#  value | copies 1..n (G: the game's place, M: ours, =: both, -: not in it, number: mm from the game's; +: the follow wrote its place)");
    Tally T;
    for (int i = 0; i < p.n; ++i) {
        const int bone = p.bone[i];
        if (bone < 0) { snprintf(b, sizeof b, "(list %d: not in the skeleton now)", i + 1); put(b); continue; }
        const float* g = p.game[i];
        const float* a = p.after[i];
        const float push[3] = {(a[0] - g[0]) * 1000.f, (a[1] - g[1]) * 1000.f, (a[2] - g[2]) * 1000.f};
        const float pl = dist(a, g);
        std::string fr = " -";
        if (g_np) {
            const PoseRec& r = g_ps[g_np - 1];
            int at = -1;
            for (int q = 0; q < r.n; ++q) if (r.bone[q] == bone) at = q;
            char x[64];
            if (at < 0) fr = " (not caught)";
            else {
                snprintf(x, sizeof x, " %5s %5s ", (r.tix[at] & 0x8000) ? "none" : std::to_string(r.tix[at]).c_str(), (r.rix[at] & 0x8000) ? "none" : std::to_string(r.rix[at]).c_str());
                fr = x;
                fr += (r.inF >> at) & 1 ? code(r.f[at], g, a) : "-";
            }
        }
        std::string cs;
        bool anyIn = false, atGame = false, atOurs = false;
        for (int j = 0; j < g_nj; ++j) {
            const JobRec& r = g_js[j];
            int at = -1;
            for (int q = 0; q < r.n; ++q) if (r.bone[q] == bone) at = q;
            std::string one = at < 0 || !((r.ok >> at) & 1) ? "-" : code(r.t[at], g, a);
            if (at >= 0 && ((r.wrote >> at) & 1)) one += "+";
            if (at >= 0 && ((r.ok >> at) & 1)) {
                anyIn = true;
                atGame = atGame || dist(r.t[at], g) < 0.05f;
                atOurs = atOurs || dist(r.t[at], a) < 0.05f;
            }
            cs += (j ? " " : "") + one;
        }
        if (pl > 1.f) {
            ++T.moved;
            if (!anyIn) ++T.absent;
            else if (atOurs) ++T.ours;
            else if (atGame) ++T.game;
            else ++T.other;
        }
        snprintf(b, sizeof b, "%-29s %5d %-4s | %+6.1f %+6.1f %+6.1f = %5.1f |%s | %s", nameOf(bone), bone, p.fol[i] >= 0 ? "yes" : "", push[0], push[1], push[2], pl, fr.c_str(), cs.c_str());
        put(b);
    }
    snprintf(b, sizeof b, "of the %d bones we moved more than 1 mm: in the copies at the game's place %d, at ours %d, somewhere else %d, not in the copies %d", T.moved, T.game, T.ours, T.other, T.absent);
    put(b);
}

// ---- 5.2 and 5.3: what holds the copies. Reads go by ReadProcessMemory after VirtualQuery says the memory is there (never a fault,
// never a guard page touched) ----
bool rpm(uintptr_t a, void* out, size_t n) {
    if (!readable(a, n)) return false;
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<LPCVOID>(a), out, n, &got) && got == n;
}
bool pointerish(uint64_t q) { return q >= 0x10000 && q < 0x7FFFFFFF0000ull && !(q & 7); }
struct Root { uintptr_t a; std::string what; };
struct Target { uintptr_t a; std::string what; };
struct Cand { uintptr_t obj = 0; int cnt = 0, ptr = 0; uintptr_t arr = 0; uint32_t n = 0; float first[64][4] = {}; };
struct Scan {
    bool on = false, second = false, particles = false;
    size_t at = 0;
    int reads = 0, hits = 0;
    std::vector<Root> roots;
    std::vector<Target> targets;
    std::vector<uintptr_t> objs;  // what holds a copy: looked at for 5.3
    float ped[3] = {};
} g_scan;
std::vector<Cand> g_cands;  // from the first look, compared at the second
constexpr int kScanReads = 2500;
void startScan(bool second, const Ped& me) {
    Scan& s = g_scan;
    s = Scan{};
    s.on = true, s.second = second;
    const Vector3 c = ENTITY::GET_ENTITY_COORDS(me, FALSE);
    s.ped[0] = c.x, s.ped[1] = c.y, s.ped[2] = c.z;
    auto root = [&](uintptr_t a, const std::string& w) {
        if (a < 0x10000) return;
        for (const Root& r : s.roots) if (r.a == a) return;
        if (s.roots.size() < 14) s.roots.push_back({a, w});
    };
    auto target = [&](uintptr_t a, const std::string& w) {
        if (a < 0x10000) return;
        for (const Target& t : s.targets) if (t.a == a) return;
        if (s.targets.size() < 40) s.targets.push_back({a, w});
    };
    for (int i = 0; i < g_nj; ++i) root(g_js[i].owner, "the copies' owner");
    for (int i = 0; i < g_np; ++i) root(g_ps[i].owner, "the pose job's owner"), root(g_ps[i].skel, "the skeleton");
    Skel k;
    if (g_main.ped && openSkel(g_main.ped, k)) {
        int part = 0;
        eachPart(k, [&](uintptr_t pt, uintptr_t list, uint16_t, uint32_t) {
            char b0[32];
            ++part;
            uintptr_t holder = 0;
            if (!boneName(list, b0, sizeof b0) || !garmentName(b0)) return;
            const std::string m = modelName(pt, &holder);
            if (holder) root(holder, "the model holder of part " + std::to_string(part) + " (" + m + ")");
        });
    }
    for (int i = 0; i < g_np; ++i) target(g_ps[i].frame, "pose frame " + std::to_string(i + 1)), target(g_ps[i].map, "the pose job's map");
    for (int i = 0; i < g_nj; ++i) target(g_js[i].to, "copy " + std::to_string(i + 1) + "'s to"), target(g_js[i].from, "copy " + std::to_string(i + 1) + "'s from");
    char b[200];
    snprintf(b, sizeof b, "\n== %s look at what holds the copies (5.2): %d places to start from, %d addresses to find", second ? "second (walking)" : "first (standing)", int(s.roots.size()), int(s.targets.size()));
    put(b);
    for (const Root& r : s.roots) put("  start: " + hex(r.a) + " " + r.what);
}
const Target* found(uint64_t q) {
    for (const Target& t : g_scan.targets) if (t.a == q) return &t;
    return nullptr;
}
// 5.2, one place a tick: its first 0x400 bytes, and the first 0x400 of everything they point to, for the addresses of the copies
void scanRoot(const Root& r) {
    Scan& s = g_scan;
    static uint64_t a[128], x[128];
    char b[300];
    if (!rpm(r.a, a, sizeof a)) { put("  " + hex(r.a) + " (" + r.what + "): can't be read"); ++s.reads; return; }
    ++s.reads;
    for (int i = 0; i < 128 && s.reads < kScanReads; ++i) {
        if (const Target* t = found(a[i])) {
            snprintf(b, sizeof b, "  HIT %s +0x%x == %s (%s)", r.what.c_str(), i * 8, hex(t->a).c_str(), t->what.c_str());
            put(b), ++s.hits;
            if (s.objs.size() < 10 && std::find(s.objs.begin(), s.objs.end(), r.a) == s.objs.end()) s.objs.push_back(r.a);
        }
        if (!pointerish(a[i]) || a[i] == r.a) continue;
        ++s.reads;
        if (!rpm(uintptr_t(a[i]), x, sizeof x)) continue;
        for (int j = 0; j < 128; ++j)
            if (const Target* t = found(x[j])) {
                snprintf(b, sizeof b, "  HIT %s +0x%x -> %s +0x%x == %s (%s)", r.what.c_str(), i * 8, hex(uintptr_t(a[i])).c_str(), j * 8, hex(t->a).c_str(), t->what.c_str());
                put(b), ++s.hits;
                if (s.objs.size() < 10 && std::find(s.objs.begin(), s.objs.end(), uintptr_t(a[i])) == s.objs.end()) s.objs.push_back(uintptr_t(a[i]));
            }
    }
}
// 5.3, one object a tick: a count of 100 to 20000 beside a pointer to that many 16-byte points that lie around the body
void scanObj(uintptr_t obj) {
    Scan& s = g_scan;
    static uint8_t o[0x200];
    static float v[256][4];
    char b[300];
    ++s.reads;
    if (!rpm(obj, o, sizeof o)) return;
    for (int c = 0; c + 4 <= int(sizeof o) && s.reads < kScanReads; c += 4) {
        uint32_t n = 0;
        memcpy(&n, o + c, 4);
        if (n < 100 || n > 20000) continue;
        for (int d = -16; d <= 16; d += 8) {
            const int at = ((c + d) / 8) * 8;
            if (at < 0 || at + 8 > int(sizeof o) || at == (c / 8) * 8) continue;
            uint64_t q = 0;
            memcpy(&q, o + at, 8);
            if (!pointerish(q)) continue;
            const uint32_t m = std::min<uint32_t>(n, 256);
            ++s.reads;
            if (!rpm(uintptr_t(q), v, size_t(m) * 16)) continue;
            int fin = 0, world = 0, model = 0;
            float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
            for (uint32_t i = 0; i < m; ++i) {
                if (!std::isfinite(v[i][0] + v[i][1] + v[i][2])) continue;
                ++fin;
                const float dx = v[i][0] - s.ped[0], dy = v[i][1] - s.ped[1], dz = v[i][2] - s.ped[2];
                world += dx * dx + dy * dy + dz * dz < 1.69f;
                model += std::fabs(v[i][0]) < 1.2f && std::fabs(v[i][1]) < 1.2f && std::fabs(v[i][2]) < 1.5f && (v[i][0] != 0 || v[i][1] != 0 || v[i][2] != 0);
                for (int a = 0; a < 3; ++a) lo[a] = std::min(lo[a], v[i][a]), hi[a] = std::max(hi[a], v[i][a]);
            }
            if (world * 10 < int(m) * 9 && model * 10 < int(m) * 9) continue;
            snprintf(b, sizeof b, "  POINTS? %s +0x%x count %u, +0x%x -> %s: of the first %u, %d near the ped in the world, %d near the body's middle; box %.2f..%.2f %.2f..%.2f %.2f..%.2f",
                     hex(obj).c_str(), c, n, at, hex(uintptr_t(q)).c_str(), m, world, model, lo[0], hi[0], lo[1], hi[1], lo[2], hi[2]);
            put(b), ++s.hits;
            if (!s.second && g_cands.size() < 16) {
                Cand k;
                k.obj = obj, k.cnt = c, k.ptr = at, k.arr = uintptr_t(q), k.n = n;
                memcpy(k.first, v, sizeof k.first);
                g_cands.push_back(k);
            }
        }
    }
}
void compareCands() {
    char b[300];
    if (g_cands.empty()) { put("  (the first look found no points to compare)"); return; }
    static float v[64][4];
    for (const Cand& k : g_cands) {
        uint64_t q = 0;
        uint32_t n = 0;
        const bool same = rpm(k.obj + size_t(k.ptr), &q, 8) && rpm(k.obj + size_t(k.cnt), &n, 4) && q == k.arr && n == k.n;
        int changed = 0, read = 0;
        if (same && rpm(k.arr, v, sizeof v))
            for (int i = 0; i < 64 && uint32_t(i) < k.n; ++i, ++read)
                changed += std::fabs(v[i][0] - k.first[i][0]) + std::fabs(v[i][1] - k.first[i][1]) + std::fabs(v[i][2] - k.first[i][2]) > 1e-4f;
        snprintf(b, sizeof b, "  points %s +0x%x (count %u): %s; of the first %d, %d moved since the first look", hex(k.obj).c_str(), k.ptr, k.n,
                 same ? "the same pointer and count" : "pointer or count changed (or unreadable)", read, changed);
        put(b);
    }
}
// One step of the look; false when it's over.
bool scanStep() {
    Scan& s = g_scan;
    if (!s.on) return false;
    if (!s.particles) {
        if (s.at < s.roots.size() && s.reads < kScanReads) { scanRoot(s.roots[s.at++]); return true; }
        s.particles = true, s.at = 0;
        for (const Root& r : s.roots) if (r.what.rfind("the model holder", 0) == 0 && s.objs.size() < 16) s.objs.push_back(r.a);
        char b[160];
        snprintf(b, sizeof b, "  %d hits; now points and pins (5.3) in %d objects", s.hits, int(s.objs.size()));
        put(b);
        return true;
    }
    if (s.at < s.objs.size() && s.reads < kScanReads) { scanObj(s.objs[s.at++]); return true; }
    if (s.second) put("== the points found at the first look, again (walking now):"), compareCands();
    char b[120];
    snprintf(b, sizeof b, "  (%d reads)", s.reads);
    put(b);
    s.on = false;
    return false;
}
// (0.73.13) What Cloth Follows Body wrote in this sample, bone by bone and channel by channel: what the mod changed on the skeleton
// (the newest pose's), the bone's numbers in the copies' map, and for each copy caught the channels written there. full: every bone; else
// only the tally.
FolNow g_folSnap;
void writeFollow(int sample, bool full) {
    char b[400];
    const uint32_t s0 = g_folSeq.load(std::memory_order_acquire);
    if (!s0) { put("Cloth Follows Body: no pose of hers since it was turned on"); return; }
    memcpy(&g_folSnap, &g_fol[s0 & 3], sizeof g_folSnap);
    const FolNow& F = g_folSnap;
    snprintf(b, sizeof b, "Cloth Follows Body, sample %d: %s; %d bones listed (%d the butt's skin, %d the garments' behind it), %d to write now; sizes, bone by bone: BM_L_Butt written %llu, "
                          "refused %llu, can't tell %llu; BM_R_Butt written %llu, refused %llu, can't tell %llu (all bones at the map's third number: %d the game's size, %d not, %d not 1; %d none)",
             sample + 1, folState().c_str(), F.listed, g_folBody, g_folWorn, F.n, static_cast<unsigned long long>(g_sizeW[0].load()), static_cast<unsigned long long>(g_sizeNo[0].load()),
             static_cast<unsigned long long>(g_sizeOne[0].load()), static_cast<unsigned long long>(g_sizeW[1].load()), static_cast<unsigned long long>(g_sizeNo[1].load()),
             static_cast<unsigned long long>(g_sizeOne[1].load()), g_svAgree.load(), g_svDiffer.load(), g_svNotOne.load(), g_svNone.load());
    put(b);
    const float k = F.k > 1e-4f ? F.k : 1.f;
    int changed[3] = {}, wrote[3] = {}, back = 0;
    uint16_t m[6] = {};
    const uintptr_t map = g_nj ? g_js[0].map : 0;
    if (full) put("bone                          index | place mm (x y z = length) | turn deg | size % (x y z) | map: t# r# 3rd 4th 5th 6th | copies 1..n (t place, r turn, s size written; b put back; .: a copy of a pose frame, nothing written; -: not one)");
    for (int i = 0; i < F.n; ++i) {
        const Fol& e = F.f[i];
        for (int c = 0; c < 3; ++c) changed[c] += (e.ch >> c) & 1;
        uint8_t any = 0;
        std::string cs;
        for (int j = 0; j < g_nj; ++j) {
            const JobRec& r = g_js[j];
            const uint8_t w = e.idx >= 0 && e.idx < kFollow ? r.fch[e.idx] : 0;
            any |= w;
            std::string one;
            if (w & 1) one += "t";
            if (w & 2) one += "r";
            if (w & 4) one += "s";
            if (w & 8) one += "b";
            if (one.empty()) one = r.fromFrame && r.plain ? "." : "-";
            cs += (j ? " " : "") + one;
        }
        for (int c = 0; c < 3; ++c) wrote[c] += (any >> c) & 1;
        back += (any & 8) ? 1 : 0;
        if (!full) continue;
        const float dt[3] = {e.dt[0] / k * 1000.f, e.dt[1] / k * 1000.f, e.dt[2] / k * 1000.f};
        float turn = 0;
        if (e.ch & 2) turn = 2.f * std::acos(std::min(1.f, std::fabs(e.dq[3]))) / k / kDeg;
        const bool mapOk = map && rpm(map + size_t(e.bone) * 12, m, sizeof m);
        char ms[64];
        if (mapOk) snprintf(ms, sizeof ms, "%5u %5u %5u %5u %5u %5u", m[0], m[1], m[2], m[3], m[4], m[5]);
        else snprintf(ms, sizeof ms, "(no map)");
        snprintf(b, sizeof b, "%-29s %5d | %+6.1f %+6.1f %+6.1f = %5.1f | %6.2f | %+5.1f %+5.1f %+5.1f | %s | %s",
                 e.idx >= 0 && size_t(e.idx) < g_folNames.size() ? g_folNames[size_t(e.idx)].c_str() : "?", int(e.bone),
                 (e.ch & 1) ? dt[0] : 0.f, (e.ch & 1) ? dt[1] : 0.f, (e.ch & 1) ? dt[2] : 0.f, (e.ch & 1) ? std::sqrt(dt[0] * dt[0] + dt[1] * dt[1] + dt[2] * dt[2]) : 0.f, turn,
                 (e.ch & 4) ? e.ds[0] / k * 100.f : 0.f, (e.ch & 4) ? e.ds[1] / k * 100.f : 0.f, (e.ch & 4) ? e.ds[2] / k * 100.f : 0.f, ms, cs.c_str());
        put(b);
    }
    uint32_t no[4] = {};
    for (int j = 0; j < g_nj; ++j) for (int c = 0; c < 4; ++c) no[c] += g_js[j].no[c];
    snprintf(b, sizeof b, "of the bones the mod changed: place %d, written in a copy %d; turn %d, written %d; size %d, written %d; put back in %d. Refused in this sample: not as copied %u, "
                          "not the game's value there %u, a copy not of a pose frame %u, a shared owner %u",
             changed[0], wrote[0], changed[1], wrote[1], changed[2], wrote[2], back, no[0], no[1], no[2], no[3]);
    put(b);
}
// Probe Cloth Copies and Cloth Follows Body, on the script thread's update. enabled: the mod is Enabled.
void tick(const Ped& me, bool enabled) {
    static bool faultSaid = false;
    if (g_fault.load() && !faultSaid) {
        faultSaid = true;
        logf("cloth: a read of ours went wrong in the game's animation workers; Probe Cloth Copies and Cloth Follows Body are off until the game restarts");
        notifyf("Living Large: the cloth probe and Cloth Follows Body are off until the game restarts (see the log)");
    }
    // (0.73.13) Cloth Follows Body: the slider eased, 100 % in half a second (nothing jumps in one frame); off when it is 0, the mod
    // isn't Enabled, or in a scene (eased out there too)
    {
        static double at = -1, from = -1;
        static float saidPct = -1;
        static bool told = false;
        static int scaleSaid = 0;
        const double rn = realNow();
        const float dt = at < 0 ? 0.f : float(std::min(0.1, std::max(0.0, rn - at)));
        at = rn;
        const float raw = g_folPct.load(), rawB = g_bellyPct.load(), rawSh = g_shapePct.load();
        const float pctSh = std::isfinite(rawSh) ? std::max(0.f, std::min(2.f, rawSh)) : 0.f;  // (0.73.28) Belly Shape in Cloth
        const float rawTp = g_topPct.load(), pctTp = std::isfinite(rawTp) ? std::max(0.f, std::min(2.f, rawTp)) : 0.f;  // (0.73.45) Top Shape in Cloth
        const float pct = std::isfinite(raw) ? std::max(0.f, std::min(2.f, raw)) : 0.f, pctB = std::isfinite(rawB) ? std::max(0.f, std::min(2.f, rawB)) : 0.f;
        const bool can = enabled && !g_fault.load();
        // (0.73.46) the follow's body: in the wardrobe the double (g_folWant). Quiet stops it only on the played body (a scene); a change of body eases
        // everything out first, and it moves over once nothing of it is left in the old body's copies (or half a second at 0 has passed)
        const uintptr_t wantPed = g_folWant.load(), onPed = g_folPed.load();
        const bool moving = wantPed != onPed;
        const bool quiet = moving || (g_poseQuiet.load(std::memory_order_relaxed) && !onPed);
        const float target = can && !quiet ? pct : 0.f, targetB = can && !quiet ? pctB : 0.f;
        float k = g_folK.load(), kB = g_bellyK.load(), kSh = g_shapeK.load();
        if (!std::isfinite(kSh)) kSh = 0.f;
        const float targetSh = can && !quiet ? pctSh : 0.f;
        kSh = kSh < targetSh ? std::min(targetSh, kSh + 2.f * dt) : std::max(targetSh, kSh - 2.f * dt);  // (0.73.28) eased as the others
        float kTp = g_topK.load();  // (0.73.45) Top Shape in Cloth, eased the same way
        if (!std::isfinite(kTp)) kTp = 0.f;
        const float targetTp = can && !quiet ? pctTp : 0.f;
        kTp = kTp < targetTp ? std::min(targetTp, kTp + 2.f * dt) : std::max(targetTp, kTp - 2.f * dt);
        k = k < target ? std::min(target, k + 2.f * dt) : std::max(target, k - 2.f * dt);
        kB = kB < targetB ? std::min(targetB, kB + 2.f * dt) : std::max(targetB, kB - 2.f * dt);  // (0.73.18) Cloth Follows Belly, eased the same way
        // (0.73.22) Cloth Room From Belly / Butt: eased by kRoomRate (1 cm in a quarter of a second); out with the rest
        const float rawRB = g_roomBelly.load(), rawRT = g_roomButt.load();
        const float sRB = std::isfinite(rawRB) ? std::max(0.f, std::min(kRoomMost, rawRB)) : 0.f, sRT = std::isfinite(rawRT) ? std::max(0.f, std::min(kRoomMost, rawRT)) : 0.f;  // (the sliders)
        const float tRB = can && !quiet ? sRB : 0.f, tRT = can && !quiet ? sRT : 0.f;
        float rB = g_roomBellyK.load(), rT = g_roomButtK.load();
        if (!std::isfinite(rB)) rB = 0.f;
        if (!std::isfinite(rT)) rT = 0.f;
        rB = rB < tRB ? std::min(tRB, rB + kRoomRate * dt) : std::max(tRB, rB - kRoomRate * dt);
        rT = rT < tRT ? std::min(tRT, rT + kRoomRate * dt) : std::max(tRT, rT - kRoomRate * dt);
        static double zeroAt = -1;  // (0.73.46) since when everything has been at 0 while the body changes
        if (moving) {
            const bool zero = !(k > 0) && !(kB > 0) && !(kSh > 0) && !(kTp > 0) && !(rB > 0) && !(rT > 0);
            if (!zero) zeroAt = -1;
            else if (zeroAt < 0) zeroAt = g_now;
            if (zero && (g_dirtyN.load() == 0 || g_now - zeroAt > 0.5 || !g_follow.load())) {
                {  // the old body's buffers mean nothing for the new one
                    OwnLock lk;
                    for (Dst& d : g_dst) d = Dst{};
                    for (DstRec& w : g_dw) w.n = 0, w.over = false;
                    for (Role& x : g_roles) x = Role{};
                    layForget(), countDirty();
                }
                g_folPed.store(wantPed), zeroAt = -1;
                if (g_follow.load()) {  // (off, the lists are made when it comes on: it binds again then)
                    ++g_version, g_refreshAt = 0, told = false, from = g_now;
                    logf("cloth follows body: now on %s (bound again)", wantPed ? "the wardrobe's double of her, the one shown there" : "the played body");
                }
            }
        } else zeroAt = -1;
        const bool want = !g_fault.load() && ((can && (pct > 0 || pctB > 0 || pctSh > 0 || pctTp > 0)) || k > 0 || kB > 0 || kSh > 0 || kTp > 0);
        if (const bool listed = !g_fault.load() && ((can && pctSh > 0) || kSh > 0); listed != g_shapeListed.load()) {  // (0.73.28) its bones in the list while it is on or easing out; a change binds again
            g_shapeListed.store(listed), ++g_version, g_refreshAt = 0;
            logf("belly shape in cloth: %s", listed ? "on; the belly's bones go into the follow's list (bound again)" : "off; its bones leave the follow's list (bound again)");
        }
        if (const bool listed = !g_fault.load() && ((can && pctTp > 0) || kTp > 0); listed != g_topListed.load()) {  // (0.73.45) the same for Top Shape in Cloth
            g_topListed.store(listed), ++g_version, g_refreshAt = 0;
            logf("top shape in cloth: %s", listed ? "on; the clothes' bones above the waist go into the follow's list (bound again)" : "off; its bones leave the follow's list (bound again)");
        }
        if (want != g_follow.load()) {
            if (want) {
                for (auto& w : g_folW) w.store(0);
                for (auto& w : g_folNo) w.store(0);
                for (int z = 0; z < 2; ++z) g_sizeW[z].store(0), g_sizeNo[z].store(0), g_sizeOne[z].store(0);
                g_folCopies.store(0), g_folBack.store(0);
                g_seedExact.store(0), g_seedNear.store(0), g_seedNaN.store(0), g_seedOther.store(0);
                for (auto& x : g_ref) x.store(0);
                g_loose.store(0), g_layKept.store(0);
                for (int j = 0; j < kBellyF; ++j) g_bfHeld[j].store(0), g_bfClamped[j].store(0);  // (0.73.22)
                for (int j = 0; j < kBellyF; ++j) g_bfLiveMost[j].store(0.f), g_bfMarginMost[j].store(0.f), g_bfFrontMost[j].store(0.f);  // (0.73.19; front 0.73.20)
                g_draining.store(false), g_follow.store(true), from = g_now, told = false;
                ++g_version, g_refreshAt = 0;  // (bound again: the list is made while it is on)
                logf("cloth follows body: on (butt slider %.0f %%, belly slider %.0f %%, belly shape in cloth %.0f %%, top shape in cloth %.0f %%, eased in over %.1f s)", pct * 100.f, pctB * 100.f, pctSh * 100.f,
                     pctTp * 100.f, std::max(std::max(std::max(pct, pctB), pctSh), pctTp) * 0.5f);
                if (g_detailLog.load(std::memory_order_relaxed)) { std::ofstream f(wpath(g_dir + "cloth_follow.txt"), std::ios::trunc); if (f) f << "# Living Large 0.73.24: Clothes > Cloth Follows Body and Cloth Follows Belly. What it writes, and every 5 s each buffer her copies go into: how often it got the push,\n"
                                                                                   "# and each belly bone's push: out of the belly's rest shape, and the belly's live swing on top of it (mm, in its parent's frame: times the parent's size\n"
                                                                                   "# for real mm), and how far the belly's front swings there (the skeleton's space, real mm): the live swing follows that point.\n"; }
                { OwnLock lk; for (Role& x : g_roles) x = Role{}; layForget(); }  // (layForget: 0.73.22 review)
            } else {
                g_folLive.store(false), g_follow.store(false), k = 0, kB = 0, kSh = 0, kTp = 0, rB = 0, rT = 0;
                g_draining.store(true), g_drainFrom = g_now;  // (copies of what it wrote get the game's values back until none can hold ours)
                logf("cloth follows body: off; it wrote %llu places, %llu turns and %llu sizes into %llu copies, put back %llu", static_cast<unsigned long long>(g_folW[0].load()),
                     static_cast<unsigned long long>(g_folW[1].load()), static_cast<unsigned long long>(g_folW[2].load()), static_cast<unsigned long long>(g_folCopies.load()),
                     static_cast<unsigned long long>(g_folBack.load()));
            }
        }
        g_folK.store(k), g_bellyK.store(kB), g_shapeK.store(kSh), g_topK.store(kTp), g_roomBellyK.store(rB), g_roomButtK.store(rT);
        if (draining() && !g_follow.load() && (g_dirtyN.load() == 0 || g_now - g_drainFrom > 3.0 || g_fault.load())) {
            g_draining.store(false);
            logf("cloth follows body: nothing of it left in the game's copies%s (put back %llu in all)", g_dirtyN.load() ? " (3 s passed; buffers not copied again since)" : "",
                 static_cast<unsigned long long>(g_folBack.load()));
        }
        g_folLive.store(g_follow.load() && (k > 0 || kB > 0 || kSh > 0 || kTp > 0) && !g_fault.load());
        if (pct != saidPct) {
            if (saidPct >= 0) logf("cloth follows body: slider %.0f %%", pct * 100.f), told = false, from = g_now;  // (0.73.18: each bone's push again 3 s later)
            saidPct = pct;
        }
        static float saidRB = -1, saidRT = -1;  // (0.73.22)
        if (sRB != saidRB) {
            if (saidRB >= 0) logf("cloth room from belly: %.1f cm", sRB * 100.f), told = false, from = g_now;
            saidRB = sRB;
        }
        if (sRT != saidRT) {
            if (saidRT >= 0) logf("cloth room from butt: %.1f cm", sRT * 100.f), told = false, from = g_now;
            saidRT = sRT;
        }
        static float saidPctB = -1;
        if (pctB != saidPctB) {
            if (saidPctB >= 0) logf("cloth follows belly: slider %.0f %%", pctB * 100.f), told = false, from = g_now;
            saidPctB = pctB;
        }
        static float saidPctSh = -1;  // (0.73.28)
        if (pctSh != saidPctSh) {
            if (saidPctSh >= 0) logf("belly shape in cloth: slider %.0f %%", pctSh * 100.f), told = false, from = g_now;
            saidPctSh = pctSh;
        }
        static float saidPctTp = -1;  // (0.73.45)
        if (pctTp != saidPctTp) {
            if (saidPctTp >= 0) logf("top shape in cloth: slider %.0f %%", pctTp * 100.f), told = false, from = g_now;
            saidPctTp = pctTp;
        }
        if (g_follow.load() && !told && g_now - from > 3.0) {
            told = true;
            const SkelSet* p = folSet();
            const uint32_t s0 = g_folSeq.load();
            logf("cloth follows body: %d bones listed (%d the body's, %d the worn garments'; no SKEL_, head or hair), %d changed by the mod now; in its first 3 s it wrote %llu places, %llu turns, "
                 "%llu sizes into %llu copies, put back %llu; refused: not as copied %llu, not the game's value %llu, not a pose frame's copy %llu, shared owner %llu",
                 p ? p->follow.n : 0, g_folBody, g_folWorn, s0 ? g_fol[s0 & 3].n : 0, static_cast<unsigned long long>(g_folW[0].load()), static_cast<unsigned long long>(g_folW[1].load()),
                 static_cast<unsigned long long>(g_folW[2].load()), static_cast<unsigned long long>(g_folCopies.load()), static_cast<unsigned long long>(g_folBack.load()),
                 static_cast<unsigned long long>(g_folNo[0].load()), static_cast<unsigned long long>(g_folNo[1].load()), static_cast<unsigned long long>(g_folNo[2].load()),
                 static_cast<unsigned long long>(g_folNo[3].load()));
            // (0.73.14) once: each bone written and its push now (0.73.15: into cloth_follow.txt; the log dropped these lines)
            folPut("\n== 3 s after it came on or a slider moved: each bone it writes, and its push now");
            const FolNow* F = s0 ? &g_fol[s0 & 3] : nullptr;
            char b[300];
            for (int i = 0; p && i < p->follow.n && i < kFollow; ++i) {
                const Fol* e = nullptr;
                for (int j = 0; F && j < F->n && !e; ++j) if (F->f[j].idx == i) e = &F->f[j];
                const char* nm = size_t(i) < g_folNames.size() ? g_folNames[size_t(i)].c_str() : "?";
                const float mm = e ? std::sqrt(e->dt[0] * e->dt[0] + e->dt[1] * e->dt[1] + e->dt[2] * e->dt[2]) * 1000.f : 0.f;
                const int sh = p->follow.shp[i];
                if (!e) snprintf(b, sizeof b, "  %-26s %s: not written now", nm, sh >= 0 ? "garment" : sh == kTopShp ? "top shape in cloth" : sh == kShapeShp ? "belly shape in cloth" : sh <= kSternShp ? "lower sternum garment" : sh <= -2 ? "belly garment" : "the butt's skin (off: kFollowSkin)");
                else if (sh == kShapeShp || sh == kTopShp) snprintf(b, sizeof b, "  %-26s %s: place %.1f mm, turn %.1f deg; the mod's size change there %+.3f/%+.3f/%+.3f (not written)", nm,  // (0.73.45: and Top Shape in Cloth's)
                                                   sh == kTopShp ? "top shape in cloth" : "belly shape in cloth", (e->ch & 1) ? mm : 0.f,
                                                   (e->ch & 2) ? 2.f * std::acos(std::min(1.f, std::fabs(e->dq[3]))) * 57.2958f : 0.f, e->ds[0], e->ds[1], e->ds[2]);  // (0.73.28)
                else if (sh <= kSternShp) snprintf(b, sizeof b, "  %-26s lower sternum garment: pushed %.1f mm in the copies (Room in Clothes' Lower Sternum alone)", nm, mm);  // (0.73.24)
                else if (sh <= -2) snprintf(b, sizeof b, "  %-26s belly garment: pushed %.1f mm in the copies: %.1f mm out of the rest shape (the belly's skin under it out %.1f mm), the belly's live swing %.1f mm and room %.1f mm on top", nm, mm, e->base * 1000.f, e->skin * 1000.f, e->live * 1000.f, e->room * 1000.f);
                else if (p->follow.shp[i] >= 0) snprintf(b, sizeof b, "  %-26s garment: pushed back %.1f mm in the copies (the skin under it out %.1f mm, room %.1f mm)", nm, mm, e->skin * 1000.f, e->room * 1000.f);
                else snprintf(b, sizeof b, "  %-26s the butt's skin: place %.1f mm%s", nm, (e->ch & 1) ? mm : 0.f, (e->ch & 4) ? ", and its size" : "");
                folPut(b);
            }
            folPut(kFollowSizes ? "  sizes: written where the copy holds the bone's own size" : "  sizes: not written (kFollowSizes off, 0.73.15: the game's size and ours fought)");
        }
        // (0.73.15) the stutter counter, every 5 s while on: each buffer her copies go into, and frame after frame whether it got the push
        static double rolesAt = 0;
        static int roleReports = 0;
        if (g_follow.load() && g_now >= rolesAt && roleReports < 120) {
            rolesAt = g_now + 5.0, ++roleReports;
            Role r[16];
            {
                OwnLock lk;
                memcpy(r, g_roles, sizeof r);
            }
            char b[800];
            snprintf(b, sizeof b, "\n== %.0f s on, %s; put back %llu values so far", g_now - from, folState().c_str(), static_cast<unsigned long long>(g_folBack.load()));
            folPut(b);
            snprintf(b, sizeof b, "  seeding copies found at our bones: exactly ours %llu (put back), ours worked on %llu (our push taken out), not a number %llu (the game keeps none), other %llu",
                     static_cast<unsigned long long>(g_seedExact.load()), static_cast<unsigned long long>(g_seedNear.load()), static_cast<unsigned long long>(g_seedNaN.load()), static_cast<unsigned long long>(g_seedOther.load()));
            folPut(b);
            snprintf(b, sizeof b, "  places refused: not as copied %llu, not a number %llu, a copy of ours already %llu, the copy's layout not confirmed %llu, farther than the push plus 3 cm %llu; written though more than 1 cm from the pose's game place %llu",
                     static_cast<unsigned long long>(g_ref[0].load()), static_cast<unsigned long long>(g_ref[1].load()), static_cast<unsigned long long>(g_ref[2].load()),
                     static_cast<unsigned long long>(g_ref[3].load()), static_cast<unsigned long long>(g_ref[4].load()), static_cast<unsigned long long>(g_loose.load()));
            folPut(b);
            snprintf(b, sizeof b, "  (0.73.22) places written by a layout confirmed lately with the same map (kLayoutKeep %s) %llu; room now: from the belly %.1f mm, from the butt %.1f mm",
                     kLayoutKeep ? "on" : "off", static_cast<unsigned long long>(g_layKept.load()), g_roomBellyK.load() * 1000.f, g_roomButtK.load() * 1000.f);
            folPut(b);
            if (const SkelSet* ps = folSet(); ps && g_bellyK.load() > 0) {  // (0.73.19) each belly bone: its push out of the rest shape, and the belly's live swing on top
                static const char* const kFrom[4] = {"no swing (belly physics off?)", "its own swing in the skeleton", "the skin's swing near it", "the belly's front"};
                for (int i = 0; i < ps->follow.n && i < kFollow; ++i) {
                    const int j = -2 - ps->follow.shp[i];
                    if (ps->follow.shp[i] > -2 || j >= kBellyF) continue;
                    const int fr = g_bfFrom[j].load();
                    const float mx = g_bfMix[j].load(), sh = g_bfShare[j].load();
                    char src[160];
                    if (fr == 3) snprintf(src, sizeof src, "the belly's front: upper spring %.0f %%, lower %.0f %%, full share; to the sides and swinging in the skin near it, share %.0f %%", (1.f - (sh > 0 ? mx : 1.f)) * 100.f, (sh > 0 ? mx : 1.f) * 100.f, sh * 100.f);
                    else snprintf(src, sizeof src, "%s", kFrom[fr >= 0 && fr < 4 ? fr : 0]);
                    snprintf(b, sizeof b, "  belly %-26s base push %.1f mm, live swing now %.1f mm, most in the last 5 s %.1f mm (parent's size %.2f), the belly's front there now %.1f mm, most %.1f mm, margin while moving most %.1f mm; in 5 s held %u poses, step cut %u poses (swing from %s)",
                             size_t(i) < g_folNames.size() ? g_folNames[size_t(i)].c_str() : "?", g_bfBase[j].load() * 1000.f, g_bfLive[j].load() * 1000.f, g_bfLiveMost[j].exchange(0.f) * 1000.f,
                             g_bfScale[j].load(), g_bfFront[j].load() * 1000.f, g_bfFrontMost[j].exchange(0.f) * 1000.f, g_bfMarginMost[j].exchange(0.f) * 1000.f, g_bfHeld[j].exchange(0), g_bfClamped[j].exchange(0), src);
                    folPut(b);
                }
            }
            static const char* const kKind[6] = {"?", "a copy of a pose frame", "a copy of one of ours (back into a pose frame)", "into a pose frame", "other", "into one we push, from elsewhere"};
            for (const Role& x : r) {
                if (!x.a || !x.n) continue;
                snprintf(b, sizeof b, "  %s: last %-46s copies %u (of a pose frame %u, from elsewhere %u, of ours %u, into a pose frame %u, other %u), pushed %u, not %u (follow not writing %u, pose too old %u, shared %u, all bones refused %u), switched pushed/not %u times, read back by a seeding copy %u times%s%s",
                         hex(x.a).c_str(), kKind[x.kind < 6 ? x.kind : 0], x.n, x.k[1], x.k[5], x.k[2], x.k[3], x.k[4], x.pushed, x.not_[0] + x.not_[1] + x.not_[2] + x.not_[3], x.not_[0], x.not_[1], x.not_[2], x.not_[3], x.toggles, x.seeds,
                         x.src ? ", from elsewhere last from " : "", x.src ? hex(x.src).c_str() : "");
                folPut(b);
            }
        }
        if (const int sc = g_scaleOk.load(); sc != scaleSaid) {
            scaleSaid = sc;
            if (sc) logf("cloth follows body: over all the bones looked at, %d hold the game's size at the map's third number, %d don't, %d of them a size other than 1 (sizes are now told bone by bone)",
                         g_svAgree.load(), g_svDiffer.load(), g_svNotOne.load());
        }
    }
    // the probe
    static int sample = -1;
    static double nextAt = 0, capEnd = 0;
    static bool finishing = false;
    if (g_probeAsk.exchange(false)) {
        if (g_probing.load()) {
            g_probing.store(false), g_cap.state.store(0);
            put("\n(stopped by hand)");
            logf("cloth probe: stopped");
            notifyf("Probe Cloth Copies: stopped");
            return;
        }
        if (g_fault.load()) { notifyf("Probe Cloth Copies: off until the game restarts (see the log)"); return; }
        {
            std::ofstream f(wpath(path()), std::ios::trunc);
            if (!f) { notifyf("Probe Cloth Copies: can't write cloth_probe.txt"); return; }
            f << "# Living Large 0.73.24: Tools > Probe Cloth Copies. Reads only; what it shows written is Clothes > Cloth Follows Body's. Where the skeleton has each bone after the mod,\n"
                 "# and where the animation frame and its copies (which the game's cloth and hair are worked out from) have it. Local places, millimetres.\n"
                 "# 'our push': where the skeleton has the bone after the mod, less where the game had it this frame. A copy showing G for a bone we moved\n"
                 "# means the copy never got our change; M means it did (at 100 %; at another slider value a number). Ten samples a second apart: standing for five, walking for five.\n"
                 "# After samples 1 and 6, every bone Cloth Follows Body wrote: what the mod changed (place, turn, size), its numbers in the copies' map, and per copy the channels written.\n";
            f << "# the pose's copies: " << (g_copyWhy.empty() ? (g_copyTried ? "hooked" : "not hooked yet") : "can't be had: " + g_copyWhy) << "\n";
        }
        g_cands.clear(), g_scan = Scan{};
        g_probing.store(true), sample = 0, nextAt = g_now + 1.0, finishing = false;
        ++g_version, g_refreshAt = 0;
        logf("cloth probe: started (stand still for 5 s, then walk for 5 s; %s)", folState().c_str());
        notifyf("Probe Cloth Copies: stand still for 5 seconds, then walk for 5 seconds");
        return;
    }
    if (!g_probing.load()) { sample = -1; return; }
    if (g_scan.on) { scanStep(); return; }
    if (finishing) {
        g_probing.store(false), g_cap.state.store(0);
        put("\n== done");
        logf("cloth probe: done, written to cloth_probe.txt");
        notifyf("Probe Cloth Copies: done, written to cloth_probe.txt");
        return;
    }
    const int st = g_cap.state.load();
    if (st == 0 && g_now >= nextAt) {
        if (g_cap.lock.test_and_set(std::memory_order_acquire)) return;
        g_cap.nj = g_cap.np = 0, g_cap.jobs.store(0), g_cap.others.store(0), g_cap.poses.store(0);
        g_cap.lock.clear(std::memory_order_release);
        g_cap.state.store(1, std::memory_order_release), capEnd = g_now + 0.25;
    } else if (st == 1 && g_now >= capEnd) g_cap.state.store(2, std::memory_order_release);
    else if (st == 2) {
        if (g_cap.lock.test_and_set(std::memory_order_acquire)) return;
        g_nj = g_cap.nj, g_np = g_cap.np, g_seenJobs = g_cap.jobs.load(), g_seenPoses = g_cap.poses.load(), g_seenOthers = g_cap.others.load();
        for (int i = 0; i < g_nj; ++i) g_js[i] = g_cap.j[i];
        for (int i = 0; i < g_np; ++i) g_ps[i] = g_cap.p[i];
        g_cap.lock.clear(std::memory_order_release);
        g_cap.state.store(0, std::memory_order_release);
        writeSample(sample, me);
        if (following()) writeFollow(sample, sample == 0 || sample == 5);
        ++sample, nextAt = g_now + 0.75;
        if (sample == 5) notifyf("Probe Cloth Copies: now walk for 5 seconds");
        if (sample == 2) startScan(false, me);
        if (sample == 9) startScan(true, me);
        if (sample >= 10) finishing = true;
    }
}
// The probe and the follow off, nothing left: the copies are made again by the game every frame, from its own animation. The slider
// keeps its value (the follow comes back, eased in, when the mod is Enabled again). Safe to call more than once.
void off(const char* why) {
    const bool was = g_follow.load() || g_probing.load() || draining();
    g_folLive.store(false), g_follow.store(false), g_folK.store(0.f), g_bellyK.store(0.f), g_shapeK.store(0.f), g_topK.store(0.f), g_roomBellyK.store(0.f), g_roomButtK.store(0.f), g_probing.store(false), g_cap.state.store(0);  // (room: 0.73.22)
    const int scrubbed = scrub();  // (after g_folLive went false, under the owners' lock: ours out of every buffer that may hold it)
    { OwnLock lk; layForget(); }  // (0.73.22 review) no layout kept across an off
    g_draining.store(g_dirtyN.load() > 0), g_drainFrom = g_now;  // (and copies of them still put back, should one have been missed)
    if (scrubbed) logf("cloth follows body: %d values of ours taken out of the game's buffers (%s)", scrubbed, why);
    if (was) logf("cloth: probe and Cloth Follows Body off (%s); the follow wrote %llu places, %llu turns and %llu sizes in all", why, static_cast<unsigned long long>(g_folW[0].load()),
                  static_cast<unsigned long long>(g_folW[1].load()), static_cast<unsigned long long>(g_folW[2].load()));
}
}  // namespace cloth
void clothTick(const Ped& me, bool enabled) { cloth::tick(me, enabled); }
void clothOff(const char* why) { cloth::off(why); }
