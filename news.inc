// Living Large (0.73.5): the mod's lines from play in the game's own notices at the side, and the on-screen tips.
// newsf: a line from play, a toast (kind 11) or a milestone (kind 4, a tip box). It only cleans the line and queues it: ViceHook's
// hudNotice is called by news::tick (newstick.inc) alone, on the game's script thread, under the rate limits there. Menu answers
// and errors stay with notifyf (Kerosene's box), which is also the way out when hudNotice is missing or refuses.
// tips::due: a tip is owed. It shows once ever (tips.ini), when play is calm. Nothing here calls the game.
namespace news {
enum : int { TOAST = 0, MILESTONE = 1, LONG = 2, OWN = 4, FITNESS = 8 };  // (0.73.67) FITNESS: from the Fitness app (newstick.inc: its phone card)
bool g_cards = true;   // (0.73.67) On the Screen > Fitness as Phone Cards  // LONG: Notice Seconds + 2; OWN: the line starts with its own speaker ("Fitness:", "A friend:")
bool g_feed = true;    // Notices in the Game's Feed
bool g_colour = true;  // Name in Colour
int g_secs = 5;        // Notice Seconds
const char* const kColour = "~HC_0x96085f9c~";  // COLOR_YELLOW, the game's own form; ~s~ ends it
struct Line { char text[256]; int style; double at; char title[64]; char body[256]; float ring; int icon; };  // (0.73.82) title, body, ring, icon: a Fitness line (fitbox.inc)
SRWLOCK g_lock = SRWLOCK_INIT;
constexpr int kQueue = 8;
Line g_q[kQueue];
int g_n = 0;
int g_dropped = 0;  // put out of a full queue (the tick writes it to the log)

// The body of a line made safe for the game: no '~' (a food or place name must not make markup), control characters as spaces,
// and without "Living Large" at the start (the prefix goes on again when it is sent).
void clean(const char* in, char* out, size_t cap) {
    if (!strncmp(in, "Living Large: ", 14)) in += 14;
    else if (!strncmp(in, "Living Large ", 13)) in += 13;
    size_t n = 0;
    for (; *in && n + 1 < cap; ++in) {
        const unsigned char ch = static_cast<unsigned char>(*in);
        if (ch == '~') continue;
        out[n++] = ch < 0x20 || ch == 0x7F ? ' ' : char(ch);
    }
    out[n] = 0;
}
// What is sent: the name (in colour or plain) and the body, at most 255 bytes, cut on a UTF-8 boundary. WHO: "Living Large" or
// "Living Large tip". OWN: the speaker the line starts with is the coloured part instead.
void compose(char* out, size_t cap, const char* body, int style, bool colour, const char* who) {
    char b[600];
    const char* c = (style & OWN) ? strchr(body, ':') : nullptr;
    if (c && c - body < 48) {
        const int len = int(c - body + 1);
        if (colour) snprintf(b, sizeof b, "%s%.*s~s~%s", kColour, len, body, c + 1);
        else snprintf(b, sizeof b, "%s", body);
    } else if (colour) snprintf(b, sizeof b, "%s%s:~s~ %s", kColour, who, body);
    else snprintf(b, sizeof b, "%s: %s", who, body);
    size_t n = strlen(b);
    if (n > 255) {
        n = 255;
        while (n > 0 && (static_cast<unsigned char>(b[n]) & 0xC0) == 0x80) --n;  // (b[n] is where the cut falls: not inside a character)
        b[n] = 0;
    }
    snprintf(out, cap, "%s", b);
}
void queue(const Line& l);  // into the queue: full, the oldest toast goes, never a milestone
void newsf(int style, const char* fmt, ...) {
    char raw[512];
    va_list a;
    va_start(a, fmt);
    vsnprintf(raw, sizeof raw, fmt, a);
    va_end(a);
    Line l{};
    clean(raw, l.text, sizeof l.text);
    if (!l.text[0]) return;
    if (!g_feed) {  // Notices in the Game's Feed off: Kerosene's box at once, as before 0.73.5
        char b[256];
        compose(b, sizeof b, l.text, style, false, "Living Large");
        notifyf("%s", b);
        return;
    }
    l.style = style, l.at = g_now;
    queue(l);
}
// (0.73.82) A line from the Fitness app: TITLE in its box, the text under it, RING (0..1, or -1 for none) and ICON (fitbox::Icon).
// With Notices in the Game's Feed off it goes to Kerosene's box as "Fitness: <title>. <text>".
void fitnessf(const char* title, float ring, int icon, const char* fmt, ...) {
    char raw[512];
    va_list a;
    va_start(a, fmt);
    vsnprintf(raw, sizeof raw, fmt, a);
    va_end(a);
    Line l{};
    char t[64];
    clean(title, t, sizeof t);
    char both[600];
    snprintf(both, sizeof both, "Fitness: %s. %s", t, raw);
    clean(both, l.text, sizeof l.text);
    if (!g_feed) { notifyf("%s", l.text); return; }
    snprintf(l.title, sizeof l.title, "%s", t);
    clean(raw, l.body, sizeof l.body);
    l.style = MILESTONE | OWN | FITNESS, l.at = g_now, l.ring = ring, l.icon = icon;
    queue(l);
}
void queue(const Line& l) {
    const int style = l.style;
    AcquireSRWLockExclusive(&g_lock);
    if (g_n == kQueue) {  // full: the oldest toast goes, never a milestone
        int drop = -1;
        for (int i = 0; i < g_n && drop < 0; ++i) if (!(g_q[i].style & MILESTONE)) drop = i;
        if (drop < 0 && (style & MILESTONE)) drop = 0;
        if (drop < 0) {
            ++g_dropped;
            ReleaseSRWLockExclusive(&g_lock);
            return;
        }
        memmove(&g_q[drop], &g_q[drop + 1], sizeof(Line) * size_t(g_n - drop - 1));
        --g_n, ++g_dropped;
    }
    g_q[g_n++] = l;
    ReleaseSRWLockExclusive(&g_lock);
}
}  // namespace news
using news::newsf;
using news::fitnessf;

namespace tips {
enum Id { WELCOME, BELLY, TIER, RIP, TIGHT, SOAK, WEDGED, CRAVE, MOOD, STUFFED, COMA, SEAT, STAND, SLEEP, PEOPLE, N };
struct Tip { const char* id; const char* text; };
constexpr Tip kTips[N] = {  // (the wording: ModDev\ll-tips\TIPS.md; plain ASCII, no '~' and no '%')
    {"welcome", "Every setting is in F4 > Addons > Living Large. Each tip shows once; Tools > Reset Tips brings them back."},
    {"belly", "Firm and round, or soft and hanging: the belly's feel is yours. F4 > Addons > Living Large > Body in Motion > Lucia or Jason: Belly Type."},
    {"tier", "Each size up shows in how they move. Casual, Realistic or Hardcore: F4 > Addons > Living Large > Movement and Strength > Lucia or Jason: Difficulty."},
    {"rip", "Change clothes and the torn outfit is mended for next time. F4 > Addons > Living Large > Seats, Cars and Gaps > Seam Strain."},
    {"tight", "Outfits remember the size they were new at. Something new fits as they are now. F4 > Addons > Living Large > Seats, Cars and Gaps > Tight Clothes."},
    {"soak", "Indoors or in a car dries them fastest. A swim, rain or a cold drink help too. F4 > Addons > Living Large > Movement and Strength > Soaked Through."},
    {"wedged", "Roomier cars pinch less, and each car gets easier after some rides. F4 > Addons > Living Large > Seats, Cars and Gaps > Tight Seats."},
    {"crave", "Eating what they crave lifts the mood most; the favourite works too. See what they want at F4 > Addons > Living Large > Food > Craving."},
    {"mood", "Low mood? A seat, a stroll, a new outfit, the favourite food or a good night lift it. F4 > Addons > Living Large > Mood and Strangers > What Moves It."},
    {"stuffed", "Eating past full, again and again, stretches the stomach: room for more. F4 > Addons > Living Large > Weight and Measurements > Stretched."},
    {"coma", "After a big meal they sway and can't sprint for a while. It passes on its own. F4 > Addons > Living Large > Food > Food Coma."},
    {"seat", "Seats never break at home: sleep there once, or press This Is Home while there. F4 > Addons > Living Large > Seats, Cars and Gaps."},
    {"stand", "Sitting or leaning on a wall rests their feet in seconds; walking only slowly. F4 > Addons > Living Large > Steps, Rest and Aches > Tired of Standing."},
    {"sleep", "Their own bed, 7 to 10 hours, a good mood and a comfy stomach make the best night. F4 > Addons > Living Large > Mood and Strangers > Last Night."},
    {"people", "Strangers can be kind, cheeky or quiet: set it at F4 > Addons > Living Large > Mood and Strangers > How Often, Jokes, Kind Words."},
};
constexpr bool tipsFit() {
    for (const Tip& t : kTips) {
        const size_t n = std::char_traits<char>::length(t.text);
        if (n > 160) return false;
        for (size_t i = 0; i < n; ++i) if (t.text[i] == '~' || t.text[i] == '%' || static_cast<unsigned char>(t.text[i]) >= 0x80) return false;
    }
    return true;
}
static_assert(tipsFit(), "a tip is over 160 bytes, or has a '~', a '%' or a byte that isn't ASCII");

bool g_on = true;     // On-Screen Tips
int g_gapMin = 4;     // Minutes Between Tips
std::atomic<uint32_t> g_seen{0};  // shown already (tips.ini)
std::atomic<uint32_t> g_due{0};   // owed, this session
std::atomic<double> g_dueAt[N];   // when each was set off
std::atomic<bool> g_showAsk{false};  // Tools > Show a Tip Now
std::atomic<bool> g_cycleAsk{false};  // (0.73.5) Tools > Cycle Through Tips: a press starts it, another stops it
bool g_read = false;
// Safe anywhere: only a bit and a time. The tick lets go of those already shown.
void due(int i) {
    if (i < 0 || i >= N) return;
    const uint32_t bit = 1u << i;
    if (g_seen.load() & bit) return;
    if (g_due.fetch_or(bit) & bit) return;
    g_dueAt[i].store(g_now);
}
std::string file() { return g_dir + "tips.ini"; }
void save() {
    std::ofstream f(wpath(file()), std::ios::trunc);
    f << "# Living Large: the tips already shown, each once. Tools > Reset Tips empties this.\nseen=";
    const uint32_t s = g_seen.load();
    bool first = true;
    for (int i = 0; i < N; ++i) if (s & (1u << i)) f << (first ? "" : ",") << kTips[i].id, first = false;
    f << "\n";
}
void load() {
    g_read = true;
    bool ok = false;
    auto kv = readIni(file(), &ok);
    uint32_t s = 0;
    std::stringstream in(kv["seen"]);
    std::string id;
    int n = 0;
    while (std::getline(in, id, ','))
        for (int i = 0; i < N; ++i) if (id == kTips[i].id && !(s & (1u << i))) s |= 1u << i, ++n;
    g_seen.store(s);
    logf("tips: %s: %d of %d shown already", ok ? "tips.ini read" : "no tips.ini yet", n, int(N));
}
void onReset(void*) {  // Tools > Reset Tips
    g_seen.store(0);
    if (!g_dir.empty()) save();
    logf("tips: reset: every tip may show again");
    notifyf("Living Large: tips reset: they show again as things happen");
}
}  // namespace tips
