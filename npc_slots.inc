// Living Large: body physics for people close by (0.54.0), inside namespace cfit. Each has a place of its own, apart from the sets of Lucia and Jason (g_sets), so that
// somebody walking past never has their bodies bound anew. Only the springs: belly, chest, butt, thighs, arms and the clothes over them.
constexpr int kNpcMost = 12, kNpcSlots = 16;  // at once; the rest are for those just let go of
struct NpcSlot {
    std::atomic<uintptr_t> live{0};  // the skeleton the pose threads move; 0: none
    uintptr_t ped = 0, skel = 0;
    uint32_t ecs = 0;
    double freeAt = 0, look = 0;
    float in = 0, belly = 0, amt[kGroups] = {};  // in: how far faded in; belly, amt: at full
    bool wanted = false, half = false;  // half: the belly is bound, the rest comes in the next update
    int whose = 0, stage = 0;
    float part = 0;
    Swing swing;
    SkelSet k;
};
NpcSlot g_npcSlots[kNpcSlots];
std::atomic<int64_t> g_npcPoseNs{0};
std::atomic<int> g_npcPoses{0};
std::atomic<bool> g_npcFault{false};  // one of theirs went wrong: theirs are off until a restart, Lucia and Jason keep their physics
SkelSet* npcSet(uintptr_t skel) {
    for (NpcSlot& s : g_npcSlots) if (s.live.load(std::memory_order_acquire) == skel) return &s.k;
    return nullptr;
}
