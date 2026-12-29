// Living Large: crouching (0.73.57). Included at the top of namespace fx (effects.inc).
//
// The user: "While crouching, if I press L3 or L3+R3 for the focus, the character stands up. Usually when in combat."
//
// What started it (found 2026-12-27, read in the 1.0.2.1 executable and watched live in her memory, read only):
//  - The game keeps her stance in her motion component (ECS type 0x2C): +0x10 the last one, +0x14 the one she is in, +0x18 the one asked
//    for. 0 is standing, 1 crouched (cfit::stanceOf). Crouching writes 1 at +0x18 and +0x14 follows 0.2-0.3 s later; standing up, 0.
//  - SET_PED_USING_ACTION_MODE (the "combat stance") asks her motion component for stance 0, standing, on every call, on or off
//    (game+4BDFF80 -> 9C4A90 -> A00F00). So do CLEAR_PED_TASKS and CLEAR_PED_TASKS_IMMEDIATELY. And the game drops a crouch while the
//    combat stance is held on her by a script (every crouch begun with ours on ended within 0.1-0.9 s: 0.73.24's log, and 0.73.55's).
//  - 0.69.1 put that combat stance on at every run-key press with a gun out, to make running with a gun out work. Running had been lost
//    for another reason, found two days later (0.71.11: the top-speed mark SET_PED_MAX_MOVE_BLEND_RATIO leaves on), and the stance never
//    made her run (0.73.55's log: with ours on, every press with a gun out still walked; without it, she ran). The run key is L3, and L3
//    is also half of focus (L3+R3), so in a fight, with the gun out, every focus press put the stance on and stood her up.
//  - 0.71.5 and 0.71.10-0.73.53 added more on the run key (the pace lifted at a press, flag 535 for walk-only places, "asked to run, still
//    walking", a press made while low held back) and guarded it all with a guess of the crouch from bent thighs and two rays, which missed
//    real crouches (0.73.55's log: "crouch 0" while crouched, "low" at 5.5 m/s). All of that is gone in 0.73.57.
//  - Catching breath and leaning at a wall started a scenario after a moment of standing still, crouched or not: that stands her up too.
//
// Now: the mod never sets the combat stance, nothing of it acts on the run key but the heavy gait giving way, and while she is crouched (or
// a crouch is asked for) no scenario of ours starts and she is never turned to a heading. g_crouched is the game's own stance, read every
// frame (effects.inc).

bool g_crouched = false;  // on foot and crouched, or a crouch asked for: the game's stance (cfit::stanceOf)

// What of ours starts something that can change how she stands. A start while she is crouched would stand her up: it is not made.
inline bool ourScenario(Entity p, Hash h, int a, BOOL b, Hash c, float d, BOOL e) {
    if (g_crouched) return false;
    TASK::TASK_START_SCENARIO_IN_PLACE_HASH(p, h, a, b, c, d, e);
    return true;
}
inline bool ourScenarioAt(Entity p, Hash h, Vector3 at, float hd, int a, BOOL b, BOOL c, int d, float e, BOOL f) {
    if (g_crouched) return false;
    TASK::TASK_START_SCENARIO_AT_POSITION(p, h, at, hd, a, b, c, d, e, f);
    return true;
}
inline bool ourHeading(Entity p, float h, int ms) {
    if (g_crouched) return false;
    TASK::TASK_ACHIEVE_HEADING(p, h, ms);
    return true;
}
// Clearing her tasks asks for the standing stance too (game+44F74C0 and game+1C976C0 -> 9C4A90): never while she is crouched. They end
// our own scenarios, the turn to a wall and a climb that is too tall, none of which can be going on in a crouch.
inline bool ourClearTasks(Entity p, BOOL a, BOOL b) {
    if (g_crouched) return false;
    TASK::CLEAR_PED_TASKS(p, a, b);
    return true;
}
inline bool ourClearTasksNow(Entity p, BOOL a, BOOL b) {
    if (g_crouched) return false;
    TASK::CLEAR_PED_TASKS_IMMEDIATELY(p, a, b);
    return true;
}
inline void ourNormalExit(Entity p) { PED::SET_PED_SHOULD_PLAY_NORMAL_SCENARIO_EXIT(p); }
inline BOOL ourQuickExit(Entity p, Vector3 at, int x) { return PED::SET_PED_SHOULD_PLAY_QUICK_SCENARIO_EXIT(p, at, x); }
// The rest change how she moves, not how she stands (none of them asks her motion component for a stance: read in the executable).
inline void ourTopSpeed(Entity p, float v) { PED::SET_PED_MAX_MOVE_BLEND_RATIO(p, v); }
inline void ourTopFree(Entity p) { PED::_0x213B0A1D34B279B2(p); }
inline void ourHurtWalk(Entity p, BOOL on, float v) { PED::_FAKE_SET_PED_LOCO_INJURED(p, on, v); }
inline void ourSway(Entity p, BOOL on, float v) { PED::_SET_PED_DRUNKNESS(p, on, v); }
inline void ourRagdollOn(Entity p, int f) { PED::SET_RAGDOLL_BLOCKING_FLAGS(p, f); }
inline void ourRagdollOff(Entity p, Hash f) { PED::CLEAR_RAGDOLL_BLOCKING_FLAGS(p, f); }
inline void ourPace(Entity p, float v) { PED::SET_PED_MOVE_RATE_OVERRIDE(p, v); }
