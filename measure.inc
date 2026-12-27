// Living Large: measurements (0.60.0), inside namespace life, after weight.inc. Sizes in centimetres as a tape round the body shows them, from the body's own
// surface while they stand (cfit::g_girth). One line per in-game day in measures.csv: slot,day,who,weight,chest,waist,belly,hips. Nothing here changes anything.
struct Tape { int slot = -1, day = 0, who = 0, ago = 0, play = 1; float v[5] = {}; };  // kg, then cm; 0: not known. ago: days before now (tapesOf). play: the playthrough (0.73.55)
std::vector<Tape> g_tapes;
double g_chartTill = 0;
std::string tapePath() { return g_dir + "measures.csv"; }
bool tapeOf(const char* line, Tape& t) {
    char who[16] = "";
    const int got = sscanf(line, "%d,%d,%15[^,],%f,%f,%f,%f,%f,%d", &t.slot, &t.day, who, &t.v[0], &t.v[1], &t.v[2], &t.v[3], &t.v[4], &t.play);
    if (got < 8) return false;
    if (got < 9 || t.play < 1) t.play = 1;  // (a line from before 0.73.55: playthrough 1)
    for (float& v : t.v) if (!std::isfinite(v) || v < 0 || v > 900) v = 0;
    t.who = strcmp(who, "jason") == 0 ? JASON : LUCIA;
    return true;
}
void loadTapes() {
    g_tapes.clear();
    std::ifstream f(wpath(tapePath()));
    std::string line;
    while (std::getline(f, line)) { Tape t; if (tapeOf(line.c_str(), t)) g_tapes.push_back(t); }
    if (g_tapes.size() > 2000) g_tapes.erase(g_tapes.begin(), g_tapes.end() - 2000);
}
// what: 0 weight, 1 chest, 2 waist, 3 belly, 4 hips. Of now, or 0
float sizeNow(int w, int what) {
    if (what == 0) return std::max(0.f, kgOf(w));
    const float m = cfit::g_girth[w == JASON ? 0 : 1][what - 1].load(std::memory_order_relaxed);
    return m > 0.3f && m < 4.f ? m * 100.f : 0.f;
}
void tapeDay(int w) {  // the day is over
    Tape t;
    t.slot = g_loadedSlot, t.day = g_day, t.who = w, t.play = g_play;
    bool any = false;
    for (int i = 0; i < 5; ++i) t.v[i] = sizeNow(w, i), any |= t.v[i] > 0;
    if (!any) return;
    g_tapes.push_back(t);
    const bool fresh = GetFileAttributesW(wpath(tapePath()).c_str()) == INVALID_FILE_ATTRIBUTES;
    std::ofstream f(wpath(tapePath()), std::ios::app);
    if (!f) return;
    if (fresh) f << "slot,day,who,weight_kg,chest_cm,waist_cm,belly_cm,hips_cm,playthrough\n";
    char b[160];
    snprintf(b, sizeof b, "%d,%d,%s,%.1f,%.0f,%.0f,%.0f,%.0f,%d\n", t.slot, t.day, whoKey(w), t.v[0], t.v[1], t.v[2], t.v[3], t.v[4], t.play);
    f << b;
}
// The last days of this character, the latest first (a day loaded again and played twice: its latest line). (0.67.0) By character
// only, across loads: the slot is often not known (-1) and the day count starts again with it, which hid every earlier day.
std::vector<Tape> tapesOf(int w, size_t most) {
    std::vector<Tape> out;
    for (auto it = g_tapes.rbegin(); it != g_tapes.rend() && out.size() < most; ++it) {
        if (it->who != w || it->play != g_play || (it->slot == g_loadedSlot && it->day == g_day)) continue;  // today is "now"; (0.73.55) this playthrough's
        bool seen = false;
        for (const Tape& o : out) seen |= o.slot == it->slot && o.day == it->day;
        if (seen) continue;
        out.push_back(*it), out.back().ago = int(out.size());
    }
    return out;
}
void sizeText(int w, int what, char* o, uint32_t n) {
    const std::vector<Tape> had = tapesOf(w, 40);
    float now = sizeNow(w, what);
    if (now <= 0) for (const Tape& t : had) if (t.v[what] > 0) { now = t.v[what]; break; }
    if (now <= 0) { snprintf(o, n, "stand still for a moment, outside the menu"); return; }
    const Tape* then = nullptr;  // a week ago, or as long ago as is known
    for (const Tape& t : had) { if (t.v[what] > 0) then = &t; if (then && t.ago >= 7) break; }
    if (!then) { snprintf(o, n, "about %.0f cm", now); return; }
    const int days = then->ago, by = int(std::lround(now)) - int(std::lround(then->v[what]));
    if (by == 0) snprintf(o, n, "about %.0f cm, as %d day%s ago", now, days, days == 1 ? "" : "s");
    else snprintf(o, n, "about %.0f cm, %+d in %d day%s", now, by, days, days == 1 ? "" : "s");
}
void daysText(int w, int what, char* o, uint32_t n) {
    const std::vector<Tape> had = tapesOf(w, 6);
    std::string s;
    char b[24];
    for (size_t i = had.size(); i-- > 0;) if (had[i].v[what] > 0) snprintf(b, sizeof b, "%.0f > ", had[i].v[what]), s += b;
    const float now = sizeNow(w, what);
    if (s.empty()) { snprintf(o, n, "from tomorrow on"); return; }
    if (now > 0) snprintf(b, sizeof b, "%.0f", now), s += b;
    else s.resize(s.size() - 3);
    snprintf(o, n, "%s %s", s.c_str(), what ? "cm" : "kg");
}
int pageWho();
void measureRows(void* c, KeroMenu page) {
    static const char* const kNames[4][2] = {{"Chest", "Round the fullest part. An estimate: the ribs are worked out from the waist."}, {"Waist", "Where it is narrowest, above the belly."},
                                             {"Belly", "Round its fullest part."}, {"Hips", "Round the widest part of hips and butt."}};
    g_api->add_header(c, page, "Measurements");
    for (int i = 0; i < 4; ++i)
        g_api->add_info(c, page, kNames[i][0], (std::string(kNames[i][1]) + " As a tape without clothes would show it, and what it has changed by in a week of the game's days.").c_str(),
                        [](void* u, char* o, uint32_t n) { sizeText(pageWho(), int(reinterpret_cast<intptr_t>(u)), o, n); }, reinterpret_cast<void*>(intptr_t(i + 1)));
    g_api->add_info(c, page, "Weight by Day", "The last six of the game's days and now. All of them: measures.csv.", [](void*, char* o, uint32_t n) { daysText(pageWho(), 0, o, n); }, nullptr);
    g_api->add_info(c, page, "Waist by Day", "The last six of the game's days and now. All of them: measures.csv.", [](void*, char* o, uint32_t n) { daysText(pageWho(), 2, o, n); }, nullptr);
    g_api->add_action(c, page, "Show Chart", "Weight and waist of the last two weeks as a small chart on the screen, for 15 seconds. Again: away.", [](void*) { g_chartTill = g_now < g_chartTill ? 0 : g_now + 15.0; }, nullptr);
}
void chartTick() {
    if (g_now >= g_chartTill) return;
    const int w = pageWho();
    static double at = -1;
    static int who = -1;
    static std::vector<Tape> days;
    if (g_now > at + 1.0 || g_now < at || who != w) {
        at = g_now, who = w, days = tapesOf(w, 13);
        std::reverse(days.begin(), days.end());
        Tape t;
        t.day = g_day;
        for (int i = 0; i < 5; ++i) t.v[i] = sizeNow(w, i);
        days.push_back(t);
    }
    const float a = float(std::min(1.0, g_chartTill - g_now));  // (fades out)
    auto rgba = [&](uint32_t rgb, float o) { return (rgb << 8) | uint32_t(std::max(1.f, std::min(255.f, o * a * 255.f))); };
    const float x = 0.36f, wide = 0.28f, high = 0.075f;
    drawRect(x - 0.012f, 0.055f, wide + 0.024f, 0.255f, rgba(0x14181B, 0.82f));
    static const int kWhat[2] = {0, 2};
    static const char* const kName[2] = {"Weight", "Waist"};
    static const uint32_t kRgb[2] = {0x5A9FD6, 0xE8B040};
    for (int k = 0; k < 2; ++k) {
        const float top = 0.095f + 0.115f * float(k);
        float lo = 1e9f, hi = 0, first = 0, last = 0;
        for (const Tape& t : days) if (const float v = t.v[kWhat[k]]; v > 0) { lo = std::min(lo, v), hi = std::max(hi, v), last = v; if (first <= 0) first = v; }
        char b[96];
        if (hi <= 0) snprintf(b, sizeof b, "%s: not measured yet", kName[k]);
        else snprintf(b, sizeof b, "%s: %.*f %s (%+.*f in %d days)", kName[k], k ? 0 : 1, last, k ? "cm" : "kg", k ? 0 : 1, last - first, days.front().ago);
        drawText(b, x, top - 0.030f, 0.022f, rgba(0xFFFFFF, 0.95f), 0);
        if (hi <= 0) continue;
        const float span = std::max(hi - lo, k ? 6.f : 4.f), base = lo - 0.35f * span, step = wide / 14.f;
        drawRect(x, top + high, wide, 0.0015f, rgba(0xFFFFFF, 0.35f));
        for (size_t i = 0; i < days.size(); ++i) {
            const float v = days[i].v[kWhat[k]];
            if (v <= 0) continue;
            const float h = high * std::min(1.f, std::max(0.05f, (v - base) / (span * 1.35f)));
            drawRect(x + step * float(i), top + high - h, step * 0.72f, h, rgba(kRgb[k], i + 1 == days.size() ? 1.f : 0.65f));
        }
    }
}
