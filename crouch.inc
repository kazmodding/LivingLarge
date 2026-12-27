// Living Large: crouching (0.73.53). Included at the top of namespace fx (effects.inc).
// The user: "While crouching, if I press L3 or L3+R3 for the focus, the character stands up. Usually when in combat."
// The game never says she is crouched in this build (IS_PED_DUCKING doesn't answer), so the mod guesses from the pose (effects.inc, cover).
// Two things here:
//  - The run key (L3, also pressed for focus with R3) is not acted on while she is low (crouched, or seated): a press made then waits until
//    she has been up for 0.3 s, and is dropped after 2 s. Until 0.73.52 the run key's helpers acted on it at once whenever the guess missed the
//    crouch: the combat stance with a gun out (known to stand her up, 0.71.10), the pace lift, the heavy gait giving way, and 1.5 s on, "asked to
//    run, still walking", which put back the hurt walk, the drunk sway and the top speed.
//  - A watch, for the log only: after a run press while low, what of ours was called on her before she rose, and which of the game's ped
//    config flags changed (read only, 0-1115, a few each frame), to find a real crouch signal. Also at every crouch the guess sees begin or end.

namespace crouch {
struct Mark { double at = -1; char what[48] = ""; };
Mark g_ring[64];
int g_next = 0;
void mark(const char* fmt, ...) {
    Mark& m = g_ring[g_next++ % 64];
    va_list a;
    va_start(a, fmt);
    vsnprintf(m.what, sizeof m.what, fmt, a);
    va_end(a);
    m.at = g_now;
}
// what of ours happened since `from`, oldest first, as "-0.8 combat stance on, -0.1 tasks cleared"
std::string since(double from) {
    std::string s;
    for (int i = 0; i < 64; ++i) {
        const Mark& m = g_ring[(g_next + i) % 64];
        if (m.at < from || m.at < 0) continue;
        char b[72];
        snprintf(b, sizeof b, "%s%+.2f %s", s.empty() ? "" : ", ", m.at - g_now, m.what);
        if (s.size() < 900) s += b;
    }
    return s.empty() ? "nothing" : s;
}
double g_lowAt = -100, g_upAt = -100;  // the last time she was seen low / up, on foot
bool g_low = false;
bool lowNow() { return g_low; }
bool lowLately() { return g_now - g_lowAt < 1.5; }

// the game's ped config flags, read a few each frame (0-1115: the game's own bound, read only)
constexpr int kFlags = 1116, kPerFrame = 80;
uint8_t g_flag[kFlags] = {}, g_done[kFlags] = {};
int g_scan = 0, g_passes = 0;
struct Diff { int due = -1; uint8_t base[kFlags]; char why[96]; };
Diff g_diff[3];
int g_diffLines = 0;
void scan(const Ped& me) {
    for (int k = 0; k < kPerFrame; ++k) {
        g_flag[g_scan] = PED::GET_PED_CONFIG_FLAG(me, g_scan) != FALSE;
        if (++g_scan == kFlags) {
            g_scan = 0, ++g_passes;
            memcpy(g_done, g_flag, sizeof g_done);
            for (Diff& d : g_diff) {
                if (d.due < 0 || g_passes < d.due) continue;
                std::string on, off;
                int n = 0;
                for (int f = 0; f < kFlags; ++f) {
                    if (g_done[f] == d.base[f] || n++ >= 40) continue;
                    std::string& to = g_done[f] ? on : off;
                    to += (to.empty() ? "" : " ") + std::to_string(f);
                }
                if (g_diffLines++ < 40) logf("crouch: config flags %s: on %s; off %s%s", d.why, on.empty() ? "-" : on.c_str(), off.empty() ? "-" : off.c_str(), n > 40 ? " (more)" : "");
                d.due = -1;
            }
        }
    }
}
// compare the last whole read with one made after the next two passes (the flags as they are a moment later)
void diffLater(const char* fmt, ...) {
    if (g_passes == 0 || g_diffLines >= 40) return;
    for (Diff& d : g_diff) {
        if (d.due >= 0) continue;
        memcpy(d.base, g_done, sizeof d.base);
        va_list a;
        va_start(a, fmt);
        vsnprintf(d.why, sizeof d.why, fmt, a);
        va_end(a);
        d.due = g_passes + 2;
        return;
    }
}
}  // namespace crouch

// What of ours is done to her that can change how she stands: each goes through these, so the watch knows (crouch::mark).
inline void ourStance(Entity p, BOOL on, int x) { PED::SET_PED_USING_ACTION_MODE(p, on, x); crouch::mark("combat stance %s", on ? "on" : "off"); }
inline void ourTopSpeed(Entity p, float v) { PED::SET_PED_MAX_MOVE_BLEND_RATIO(p, v); crouch::mark("top speed held at %.2f", v); }
inline void ourTopFree(Entity p) { PED::_0x213B0A1D34B279B2(p); crouch::mark("top speed let go"); }
inline void ourHurtWalk(Entity p, BOOL on, float v) {  // (on every frame while it shows: only its start is noted; every call to take it off is)
    static bool was = false;
    PED::_FAKE_SET_PED_LOCO_INJURED(p, on, v);
    if (on == FALSE || !was) crouch::mark("hurt walk %s", on ? "on" : "off");
    was = on != FALSE;
}
inline void ourSway(Entity p, BOOL on, float v) {
    static bool was = false;
    PED::_SET_PED_DRUNKNESS(p, on, v);
    if (on == FALSE || !was) crouch::mark("drunk sway %s", on ? "on" : "off");
    was = on != FALSE;
}
inline void ourClearTasks(Entity p, BOOL a, BOOL b) { TASK::CLEAR_PED_TASKS(p, a, b); crouch::mark("tasks cleared"); }
inline void ourClearTasksNow(Entity p, BOOL a, BOOL b) { TASK::CLEAR_PED_TASKS_IMMEDIATELY(p, a, b); crouch::mark("tasks cleared at once"); }
inline void ourScenario(Entity p, Hash h, int a, BOOL b, Hash c, float d, BOOL e) { TASK::TASK_START_SCENARIO_IN_PLACE_HASH(p, h, a, b, c, d, e); crouch::mark("scenario %08X", unsigned(h)); }
inline void ourScenarioAt(Entity p, Hash h, Vector3 at, float hd, int a, BOOL b, BOOL c, int d, float e, BOOL f) {
    TASK::TASK_START_SCENARIO_AT_POSITION(p, h, at, hd, a, b, c, d, e, f);
    crouch::mark("scenario %08X at a wall", unsigned(h));
}
inline void ourHeading(Entity p, float h, int ms) { TASK::TASK_ACHIEVE_HEADING(p, h, ms); crouch::mark("turned to a heading"); }
inline void ourConfigFlag(Entity p, int f, BOOL v) { PED::SET_PED_CONFIG_FLAG(p, f, v); crouch::mark("config flag %d %s", f, v ? "on" : "off"); }
inline void ourRagdollOn(Entity p, int f) {
    static int was = -1;
    PED::SET_RAGDOLL_BLOCKING_FLAGS(p, f);
    if (f != was) crouch::mark("footing flags %d", f), was = f;
}
inline void ourRagdollOff(Entity p, Hash f) { PED::CLEAR_RAGDOLL_BLOCKING_FLAGS(p, f); crouch::mark("footing flags %u off", unsigned(f)); }
inline void ourPace(Entity p, float v) {
    static float was = 1.f;
    PED::SET_PED_MOVE_RATE_OVERRIDE(p, v);
    if (std::fabs(v - was) > 0.05f || (v == 1.f && was != 1.f)) crouch::mark("pace %.2f", v), was = v;
}
inline void ourNormalExit(Entity p) { PED::SET_PED_SHOULD_PLAY_NORMAL_SCENARIO_EXIT(p); crouch::mark("scenario: normal way out"); }
inline BOOL ourQuickExit(Entity p, Vector3 at, int x) { crouch::mark("scenario: quick way out"); return PED::SET_PED_SHOULD_PLAY_QUICK_SCENARIO_EXIT(p, at, x); }

namespace crouch {
bool g_runEdge = false;  // a press of the run key to act on this frame (a press made while low counts once they are up)
// Once a frame, after the cover guess (effects.inc). seated: the mod's own "seated by the body itself".
void tick(const Ped& me, int player, bool foot, bool swim, bool seated, bool inCover, float speed, bool runDown, bool fight) {
    static bool runWas = false;
    static double held = -1;
    const float sit = cfit::g_sitNow.load(std::memory_order_relaxed);
    const bool wasLow = g_low;
    g_low = foot && !swim && (inCover || seated || sit > 0.25f);
    if (g_low) g_lowAt = g_now;
    else g_upAt = g_now;
    // the run key: a press while low waits
    const bool edge = runDown && !runWas;
    runWas = runDown;
    g_runEdge = false;
    static int heldLines = 0;
    if (edge && g_low) {
        held = g_now;
        if (heldLines++ < 30) logf("run key: pressed while low (thighs %.2f, crouch %d, seated %d): nothing of ours until they are up", sit, int(inCover), int(seated));
    } else if (edge) g_runEdge = true, held = -1;
    if (held >= 0) {
        if (g_now - held > 2.0) held = -1;
        else if (!g_low && g_now - g_lowAt > 0.3) {
            g_runEdge = true, held = -1;
            if (heldLines++ < 30) logf("run key: up %.1f s after the press made while low: it counts now", g_now - g_lowAt);
        }
    }
    if (foot) crouch::scan(me);
    // the watch
    struct Watch { double at = -1; int no = 0; };
    static Watch w;
    static int watches = 0, poseLines = 0;
    static bool poseLow = false;
    const bool wasPose = poseLow;
    if (!poseLow && foot && !swim && !seated && sit > 0.25f) poseLow = true;
    else if (poseLow && (!foot || sit < 0.15f)) poseLow = false;
    if (poseLow != wasPose && poseLines++ < 16) {
        VhPad pad;
        const bool padOk = getPadState(&pad);
        logf("crouch: the pose %s (thighs %.2f, %.1f m/s, pad buttons %04X)", poseLow ? "goes low" : "comes up", sit, speed, padOk ? unsigned(pad.buttons) : 0u);
        diffLater("as the pose %s", poseLow ? "went low" : "came up");
    }
    if (edge && (g_low || lowLately()) && w.at < 0 && watches < 12) {
        w.at = g_now, w.no = ++watches;
        const Ped& p = me;
        logf("crouch watch %d: run key while low (thighs %.2f, crouch %d, seated %d, %.1f m/s, gun %d, aiming %d, the game's combat stance %d, in a fight %d)", w.no, sit, int(inCover), int(seated),
             speed, int(WEAPON::IS_PED_ARMED(p, 7) != FALSE), int(PLAYER::IS_PLAYER_FREE_AIMING(player) != FALSE), int(PED::IS_PED_USING_ACTION_MODE(p) != FALSE), int(fight));
        diffLater("watch %d: from the press to a moment later", w.no);
    }
    if (w.at >= 0) {
        const double t = g_now - w.at;
        if (sit < 0.15f && !inCover) {
            logf("crouch watch %d: up %.2f s after the press (%.1f m/s, the game's combat stance %d); ours in the 1.5 s before: %s", w.no, t, speed, int(PED::IS_PED_USING_ACTION_MODE(me) != FALSE),
                 since(g_now - 1.5).c_str());
            w.at = -1;
        } else if (t > 4.0) {
            logf("crouch watch %d: still low 4 s after the press; ours meanwhile: %s", w.no, since(w.at).c_str());
            w.at = -1;
        }
    }
    (void)wasLow;
}
}  // namespace crouch
