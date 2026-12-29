// Living Large (0.73.5): what news.inc queued goes to the game here, on the game's script thread only (tickBody), and the tips come
// when play is calm. Limits: at most 2 toasts up, 3 s between any two sends, the same text again within 60 s dropped, a toast
// waiting over 30 s dropped (milestones wait), one kind-4 notice up at a time, and a tip only with no toast up and 3 s after one.
namespace news {
constexpr bool kAllAsTips = true;  // (0.73.17) every line from play in the tip box (kind 4), one at a time, not as side toasts (kind 11)
using Notice = int (*)(int, const char*, float);
Notice g_fn = nullptr;
// (0.73.67) The user: "the game has that fitness app template ready, we want to use the same notification system... the game sends the
// fitness app notification with our own information inside of it." The game's card for a message from an app or a contact (the small
// card at the side, with a sender and its picture), through ViceHook's hudTextCard (ViceHook 0.33.0 on: Kerosene 0.15.0's; looked up,
// so an older ViceHook keeps the notice at the side). The Fitness app's lines (tier changes, the day, a new stage) go there, with
// "Fitness" as the sender; the rest stay notices.
using Card = int (*)(const char*, const char*, uint64_t, float, int);
Card g_card = nullptr;
bool g_tried = false, g_refusedSaid = false;
double g_toastEnd[2] = {-1e9, -1e9};  // the two toasts that may be up
double g_lastSend = -1e9, g_kind4Until = -1e9, g_lastTip = -1e9, g_welcomeAt = -1, g_play = 0;
int g_showNext = 0;
struct Recent { char text[256]; double at; };
Recent g_recent[8] = {};
int g_recentAt = 0;

bool onScriptThread() { return GetCurrentThreadId() == g_tickThread; }
int toastsUp() { return int(g_toastEnd[0] > g_now) + int(g_toastEnd[1] > g_now); }
double lastToastEnd() { return std::max(g_toastEnd[0], g_toastEnd[1]); }
bool seenLately(const char* body) {
    for (const Recent& r : g_recent) if (g_now - r.at < 60.0 && !strcmp(r.text, body)) return true;
    return false;
}
// To the game: its id, or 0 (refused, or not to be called here)
int send(int kind, const char* text, float secs) {
    if (!g_fn || !onScriptThread()) return 0;
    return g_fn(kind, text, secs);
}
void refused(const char* what) {
    if (!g_refusedSaid) g_refusedSaid = true, logAlways("notices: the game's notices refused %s (id 0): Kerosene instead", what);
}
// Everything in the queue let go (loading, the mod off, Turn Everything Off); WHY for the log
void drop(const char* why) {
    AcquireSRWLockExclusive(&g_lock);
    const int n = g_n;
    g_n = 0;
    ReleaseSRWLockExclusive(&g_lock);
    static int told = 0;
    if (n && told++ < 20) logf("notices: %d line(s) let go (%s)", n, why);
}
// A tip, now: to the game as a tip box for 9 s, or to Kerosene. True when it went somewhere.
bool showTip(int i, const char* why) {
    char text[256];
    int id = 0;
    if (g_fn && g_feed) {
        compose(text, sizeof text, tips::kTips[i].text, MILESTONE, g_colour, "Living Large tip");
        id = send(4, text, 9.f);
        if (!id) refused("a tip");
    }
    if (!id) {
        compose(text, sizeof text, tips::kTips[i].text, MILESTONE, false, "Living Large tip");
        notifyf("%s", text);
    }
    g_lastSend = g_now, g_kind4Until = g_now + 9.0;
    logf("tips: \"%s\" %s (%s)", tips::kTips[i].id, id ? "shown at the side" : "shown in Kerosene's box", why);
    return true;
}

void tick(const Ped& me, int who, double dt, bool still) {  // still: the photo mode
    if (!g_tried) {
        g_tried = true;
        const HMODULE vh = GetModuleHandleW(L"ViceHook.dll");
        g_fn = vh ? reinterpret_cast<Notice>(GetProcAddress(vh, "hudNotice")) : nullptr;
        logf("notices: %s", g_fn ? "lines from play go to the game's notices at the side (hudNotice)" : "this ViceHook has no hudNotice: lines from play stay in Kerosene's box");
        g_card = vh ? reinterpret_cast<Card>(GetProcAddress(vh, "hudTextCard")) : nullptr;
        logf("notices: %s", g_card ? "the Fitness app's lines go in the game's phone card (hudTextCard)" : "this ViceHook has no hudTextCard (0.33.0 on): the Fitness app's lines stay notices");
    }
    if (!tips::g_read && !g_dir.empty()) tips::load();
    if (tips::g_showAsk.exchange(false)) {  // Tools > Show a Tip Now: the next one in the list, at once, not marked as seen
        const int i = g_showNext;
        g_showNext = (g_showNext + 1) % tips::N;
        showTip(i, "Show a Tip Now");
    }
    {   // (0.73.5) Tools > Cycle Through Tips: every tip in turn, one each 10 s, from the first; none marked as seen. Pressed again: stops
        static int next = -1;
        static double at = 0;
        if (tips::g_cycleAsk.exchange(false)) {
            next = next < 0 ? 0 : -1, at = g_now;
            logf("tips: cycling through all %d %s", tips::N, next < 0 ? "stopped" : "started");
        }
        if (next >= 0 && !still && g_now >= at) {
            char why[48];
            snprintf(why, sizeof why, "Cycle Through Tips, %d of %d", next + 1, tips::N);
            showTip(next, why);
            at = g_now + 10.0;
            if (++next >= tips::N) next = -1, logf("tips: cycling through all %d done", tips::N);
        }
    }
    {
        static int dropped = 0;
        AcquireSRWLockShared(&g_lock);
        const int d = g_dropped;
        ReleaseSRWLockShared(&g_lock);
        if (d != dropped) {
            static int told = 0;
            if (told++ < 20) logf("notices: the queue was full: %d line(s) let go in all", d);
            dropped = d;
        }
    }
    if (!g_enabled) { drop("the mod is off"); return; }
    if (life::quiet()) { drop("just loaded"), g_play = 0; return; }
    const unsigned st = g_api && KEROSENE_API_HAS(g_api, get_state) ? unsigned(g_api->get_state(C())) : 0u;
    const bool clean = (st & KEROSENE_STATE_CLEAN_MODE) != 0, menuOpen = (st & KEROSENE_STATE_MENU_OPEN) != 0;
    const bool alive = who >= 0 && me.valid() && ENTITY::DOES_ENTITY_EXIST(me) && !PED::IS_PED_DEAD_OR_DYING(me, TRUE);
    const bool inPlay = alive && !still && !g_scene && !cfit::g_poseQuiet.load(std::memory_order_relaxed);
    {   // the state, for the log
        static int was = -1;
        const int now = inPlay ? 1 : 0;
        static int told = 0;
        if (now != was && told++ < 60) logf("notices: %s", inPlay ? "in play: notices may go" : "not in play (a scene, the wardrobe, no character): notices wait");
        was = now;
    }
    if (inPlay) g_play += dt;

    // the queue: old toasts and repeats out; then at most one line to the game
    AcquireSRWLockExclusive(&g_lock);
    Line pick{};
    bool have = false;
    int expired = 0, repeats = 0;
    for (int i = 0; i < g_n;) {
        const Line& l = g_q[i];
        const bool old = !(l.style & MILESTONE) && g_now - l.at > (kAllAsTips ? 15.0 : 30.0),  /* (0.73.17: one box at a time: lines go sooner, or tips never come) */ gone = !(l.style & MILESTONE) && clean;
        const bool again = seenLately(l.text);
        if (old || gone || again) {
            if (old || gone) ++expired;
            else ++repeats;
            memmove(&g_q[i], &g_q[i + 1], sizeof(Line) * size_t(g_n - i - 1)), --g_n;
            continue;
        }
        if (!have && (!g_fn || (inPlay && g_now - g_lastSend >= 3.0 && ((kAllAsTips || (l.style & MILESTONE)) ? g_now >= g_kind4Until : toastsUp() < 2)))) {
            pick = l, have = true;
            memmove(&g_q[i], &g_q[i + 1], sizeof(Line) * size_t(g_n - i - 1)), --g_n;
            continue;
        }
        ++i;
    }
    const int waiting = g_n;
    ReleaseSRWLockExclusive(&g_lock);
    {
        static int told = 0;
        if ((expired || repeats) && told++ < 40) logf("notices: %d waited too long or Kerosene's clean recording is on, %d said in the last minute already: let go", expired, repeats);
    }
    if (have) {
        Recent& r = g_recent[g_recentAt++ % 8];
        snprintf(r.text, sizeof r.text, "%s", pick.text), r.at = g_now;
        const bool ms = (pick.style & MILESTONE) != 0, box = ms || kAllAsTips;
        const float secs = ms ? 8.f : float(g_secs + ((pick.style & LONG) ? 2 : 0));
        char text[256];
        // (0.73.67) the Fitness app's own card: the sender "Fitness", the line without its "Fitness:" in front
        if ((pick.style & FITNESS) && g_cards && g_card && onScriptThread()) {
            const char* body = pick.text;
            if (!strncmp(body, "Fitness:", 8)) body += 8;
            while (*body == ' ') ++body;
            char b[256];
            snprintf(b, sizeof b, "%s", body);
            const int cid = g_card("Fitness", b, 0, 8.f, 0);
            static int toldCard = 0;
            if (toldCard++ < 40) logf("notices: Fitness card \"%.60s\" %s", b, cid ? "shown" : "refused: as a notice");
            if (cid) {
                g_kind4Until = g_now + 8.0, g_lastSend = g_now;
                goto sent;
            }
        }
        compose(text, sizeof text, pick.text, pick.style, g_colour, "Living Large");
        const int id = send(box ? 4 : 11, text, secs);
        if (id) {
            if (box) g_kind4Until = g_now + secs;
            else (g_toastEnd[0] <= g_toastEnd[1] ? g_toastEnd[0] : g_toastEnd[1]) = g_now + secs;
            g_lastSend = g_now;
        } else {
            if (g_fn) refused(ms ? "a milestone" : "a toast");
            compose(text, sizeof text, pick.text, pick.style, false, "Living Large");
            notifyf("%s", text);
        }
        static int told = 0;
        if (told++ < 60) logf("notices: %s \"%.60s\" %s", ms ? "milestone" : "line", pick.text, id ? (box ? "in the tip box" : "at the side") : "in Kerosene's box");
    }
sent:

    // the tips, once a second
    static double next = 0;
    if (g_now < next) return;
    next = g_now + 1.0;
    const uint32_t seen = tips::g_seen.load();
    tips::g_due.fetch_and(~seen);
    if (!(seen & (1u << tips::WELCOME)) && g_play >= 120.0) tips::due(tips::WELCOME);
    if (stageOf(0) > kVanillaMax || stageOf(1) > kVanillaMax) tips::due(tips::BELLY);
    if (!tips::g_on || !tips::g_read || !inPlay || g_play < 90.0 || clean || menuOpen || waiting > 0) return;
    if (g_now < g_kind4Until || toastsUp() > 0 || g_now - lastToastEnd() < 3.0 || g_now - g_lastSend < 3.0) return;
    if (g_now - g_lastTip < 60.0 * tips::g_gapMin || g_now < fx::g_run.fightUntil) return;
    if (fx::wantedNow(me) > 0) return;
    if (PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE)) {
        const Vehicle v = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
        if (v.valid() && ENTITY::DOES_ENTITY_EXIST(v) && ENTITY::GET_ENTITY_SPEED(v) > 8.f) return;
    }
    const uint32_t owed = tips::g_due.load() & ~seen;
    int best = -1;
    double bestAt = 0;
    for (int i = 0; i < tips::N; ++i) {
        if (!(owed & (1u << i))) continue;
        const double at = tips::g_dueAt[i].load();
        if (g_now - at < 8.0) continue;  // the event's own toast first
        if (i == tips::BELLY && (!(seen & (1u << tips::WELCOME)) || (g_welcomeAt >= 0 && g_now - g_welcomeAt < 600.0))) continue;
        if (best < 0 || at < bestAt) best = i, bestAt = at;
    }
    if (best < 0) return;
    showTip(best, "the first time");
    tips::g_seen.fetch_or(1u << best), tips::g_due.fetch_and(~(1u << best));
    tips::save();
    g_lastTip = g_now;
    if (best == tips::WELCOME) g_welcomeAt = g_now;
}
}  // namespace news
