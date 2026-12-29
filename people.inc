// Living Large: mood, strangers, food and sleep in the game (0.37.0), inside namespace fx. The sums are in mood.inc.
int g_jokes = 100, g_kind = 100, g_stares = 100, g_often = 100, g_sounds = 50, g_comfort = 100, g_weak = 100, g_messages = 100, g_figPct = 100;
bool g_shadeOn = true;
int g_fig[2] = {};                 // Where Weight Goes: each character's
float g_figFrom[2] = {-1, -1};     // the weight when it was chosen
Mood g_mood;
Kept g_kept[2];                    // Jason, Lucia
std::map<int, std::array<Kept, 2>> g_keptSlots;  // as each save slot was last written
std::map<uint32_t, float> g_outfits[2];          // the weight each outfit was first worn at
std::set<uint32_t> g_burstFits[2];               // outfits that lost a button or a seam (0.50.1): it happens once, until the outfit fits again
// (0.72.0) seams.inc
std::set<uint32_t> g_poppedFits[2];     // outfits that have lost a button to the strain (saved with the mood)
struct Seam { float strain = 0; uint32_t fit = 0; bool warned = false; };
Seam g_seam[2];
float g_soak[2] = {};                   // sweat soaked into the clothes, 0-100
float g_soakNow = 0, g_thirst = 0;      // the played character's soak, and the thirst of a long soak (0-1)
bool g_insideNow = false;               // (0.72.1) indoors, and the game's rain (0-1): read every 2 s by soakTick, for what strangers say
float g_rainNow = 0;
double g_drankAt = -1e9;                // the last drink (weight.inc)
float g_fitHoldNow = 0, g_heatTightNow = 0, g_seatTightNow = 0;  // 0-1, for effects.inc
bool g_burstNow = false;

struct Food { std::string name; float kcal = 0; int times[2] = {}; };  // what they ate, by item: the user's name for it, what it last gave, how often each had it
std::map<uint32_t, Food> g_foods;
std::map<uint64_t, int> g_rides[2];              // how often each rode in which model (squeeze.inc)
float g_tight = 0;                 // how tight the clothes are now, 0-1
double g_mealEnd = -1e9;           // when they last ate up
struct Seen { Ped by; double until = -1; bool mean = false; } g_seen;  // somebody who just said something or stared: where they look (body.inc)
uint32_t g_lastItem = 0;           // what was in their hands last
double g_lastItemAt = -100;
int moodWho(int who) { return who == JASON ? 0 : 1; }
Kept& keptNow() { return g_kept[moodWho(g_run.who)]; }

std::string moodPath() { return g_dir + "mood.ini"; }
// (0.73.55) What each save carries of the long run, beside its mood: the weight each outfit was first worn at, the outfits that lost a
// button or a seam, the rides and how often each food was had. In mood.ini with no prefix (as before); with each save in
// progress\slot<N>.ini after "rec.". The foods' kilocalories and names are what the mod learnt of them, not of a save: they stay here.
void writeRecords(std::ostream& f, const std::string& pre) {
    for (int w = 0; w < 2; ++w) {
        const std::string key = pre + whoKey(w == 0 ? JASON : LUCIA);
        for (const auto& o : g_outfits[w]) f << key << ".outfit." << o.first << "=" << o.second << "\n";
        for (const uint32_t b : g_burstFits[w]) f << key << ".burst." << b << "=1\n";
        for (const uint32_t b : g_poppedFits[w]) f << key << ".popped." << b << "=1\n";  // (0.72.0)
        for (const auto& r : g_rides[w]) f << key << ".ride." << r.first << "=" << r.second << "\n";
        for (const auto& d : g_foods) if (d.second.times[w]) f << key << ".ate." << d.first << "=" << d.second.times[w] << "\n";
    }
}
void clearRecords() {
    for (int w = 0; w < 2; ++w) g_outfits[w].clear(), g_rides[w].clear(), g_burstFits[w].clear(), g_poppedFits[w].clear();
    for (auto& d : g_foods) d.second.times[0] = d.second.times[1] = 0;
}
void readRecords(const std::map<std::string, std::string>& kv, const std::string& pre) {
    clearRecords();
    for (int w = 0; w < 2; ++w) {
        const std::string key = pre + whoKey(w == 0 ? JASON : LUCIA);
        const std::string outfit = key + ".outfit.", ride = key + ".ride.", ate = key + ".ate.", burst = key + ".burst.", popped = key + ".popped.";
        for (const auto& e : kv) {
            const int n = std::max(0, std::min(100000, atoi(e.second.c_str())));
            if (e.first.compare(0, popped.size(), popped) == 0) { if (g_poppedFits[w].size() < 200) g_poppedFits[w].insert(uint32_t(strtoul(e.first.c_str() + popped.size(), nullptr, 10))); }
            else if (e.first.compare(0, burst.size(), burst) == 0) { if (g_burstFits[w].size() < 200) g_burstFits[w].insert(uint32_t(strtoul(e.first.c_str() + burst.size(), nullptr, 10))); }
            else if (e.first.compare(0, ride.size(), ride) == 0) { if (g_rides[w].size() < 150) g_rides[w][strtoull(e.first.c_str() + ride.size(), nullptr, 10)] = n; }
            else if (e.first.compare(0, ate.size(), ate) == 0) g_foods[uint32_t(strtoul(e.first.c_str() + ate.size(), nullptr, 10))].times[w] = n;
            else if (e.first.compare(0, outfit.size(), outfit) == 0 && g_outfits[w].size() < 200) {
                const float v = strtof(e.second.c_str(), nullptr);
                if (std::isfinite(v) && v > 0) g_outfits[w][uint32_t(strtoul(e.first.c_str() + outfit.size(), nullptr, 10))] = v;
            }
        }
    }
}
void saveMood() {
    std::ofstream f(wpath(moodPath()), std::ios::trunc);
    if (!f) return;
    f << "# Living Large: how each character feels, the weight each outfit was first worn at, favourite foods. Written by the mod.\n";
    auto put = [&](const std::string& p, const Kept& k) {
        f << p << "mood=" << k.mood << "\n" << p << "day=" << k.day << "\n" << p << "strain=" << k.strain << "\n" << p << "deficit=" << k.deficit << "\n" << p << "favourite=" << k.fav << "\n"
          << p << "bad_night=" << int(k.badNight) << "\n" << p << "sleep=" << k.sleep << "\n" << p << "usual_size=" << k.usual << "\n" << p << "usual_said=" << k.usualSaid << "\n"  // (0.73.0)
          << p << "shape_size=" << k.lastSize << "\n" << p << "shape_food=" << k.lastFood << "\n" << p << "shape_active=" << k.lastActive << "\n" << p << "shape_minutes=" << k.lastMin << "\n"  // (0.73.50)
          << p << "shape_care=" << k.lastCare << "\n" << p << "today_active=" << k.todayActive << "\n" << p << "today_rest=" << k.todayRest << "\n" << p << "today_good=" << k.todayGood << "\n"
          << p << "today_junk=" << k.todayJunk << "\n" << p << "today_junks=" << k.todayJunks << "\n";  // (0.73.62)
    };
    for (int w = 0; w < 2; ++w) {
        const std::string key = whoKey(w == 0 ? JASON : LUCIA);
        put("current." + key + ".", g_kept[w]);
        f << key << ".figure=" << g_fig[w] << "\n" << key << ".figure_from=" << g_figFrom[w] << "\n";
        for (const auto& s : g_keptSlots) put("slot" + std::to_string(s.first) + "." + key + ".", s.second[size_t(w)]);
    }
    writeRecords(f, "");
    for (const auto& d : g_foods) {
        f << "food." << d.first << "=" << d.second.kcal << "\n";
        if (!d.second.name.empty()) f << "name." << d.first << "=" << d.second.name << "\n";
    }
}
void loadMood() {
    const auto kv = readIni(moodPath());
    auto num = [&](const std::string& key, float def, float lo, float hi) {
        auto it = kv.find(key);
        const float v = it != kv.end() ? strtof(it->second.c_str(), nullptr) : def;
        return std::isfinite(v) ? std::min(hi, std::max(lo, v)) : def;
    };
    auto get = [&](const std::string& p) {
        Kept k;
        k.mood = num(p + "mood", 55, 0, 100), k.day = num(p + "day", 0, -12, 12), k.strain = num(p + "strain", 0, 0, 100), k.deficit = num(p + "deficit", 0, 0, 6000);
        k.badNight = num(p + "bad_night", 0, 0, 1) > 0.5f;
        k.sleep = num(p + "sleep", k.badNight ? 30.f : 65.f, 0, 100), k.wokeAt = g_now - 1440.0;  // (0.67.0; a load: the night half worn off)
        k.usual = num(p + "usual_size", -1, -1, float(kStages - 1) + 0.5f), k.usualSaid = int(num(p + "usual_said", 0, -1, 1));  // (0.73.0)
        k.lastSize = num(p + "shape_size", 0, -5, 5), k.lastFood = num(p + "shape_food", 0, 0, 3), k.lastActive = num(p + "shape_active", 0, -9, 0);  // (0.73.50)
        k.lastMin = num(p + "shape_minutes", -1, -1, 1440);
        k.lastCare = num(p + "shape_care", 0, -6, 2), k.todayActive = num(p + "today_active", 0, 0, 10), k.todayRest = num(p + "today_rest", 0, 0, 3);  // (0.73.62)
        k.todayGood = num(p + "today_good", 0, 0, 3), k.todayJunk = num(p + "today_junk", 0, 0, 2), k.todayJunks = int(num(p + "today_junks", 0, 0, 99));
        if (auto it = kv.find(p + "favourite"); it != kv.end()) k.fav = uint32_t(strtoul(it->second.c_str(), nullptr, 10));
        return k;
    };
    g_keptSlots.clear();
    for (const auto& e : kv)
        if (e.first.compare(0, 4, "slot") == 0) g_keptSlots[atoi(e.first.c_str() + 4)];
    g_foods.clear();
    for (const auto& e : kv) {
        if (e.first.compare(0, 5, "food.") == 0) { const float v = strtof(e.second.c_str(), nullptr); g_foods[uint32_t(strtoul(e.first.c_str() + 5, nullptr, 10))].kcal = std::isfinite(v) ? v : 0.f; }
        else if (e.first.compare(0, 5, "name.") == 0) g_foods[uint32_t(strtoul(e.first.c_str() + 5, nullptr, 10))].name = e.second.substr(0, 40);
    }
    for (int w = 0; w < 2; ++w) {
        const std::string key = whoKey(w == 0 ? JASON : LUCIA);
        g_kept[w] = get("current." + key + ".");
        for (auto& s : g_keptSlots) s.second[size_t(w)] = get("slot" + std::to_string(s.first) + "." + key + ".");
        g_fig[w] = int(num(key + ".figure", 0, 0, 4)), g_figFrom[w] = num(key + ".figure_from", -1, -1, 1000);
    }
    readRecords(kv, "");  // (0.73.55: the same keys as before, read by the code each save's copy is read with)
}
void moodKept(int slot) { g_keptSlots[slot] = {g_kept[0], g_kept[1]}, saveMood(); }  // the game saved there
void moodLoaded(int slot) {
    auto it = g_keptSlots.find(slot);
    for (int w = 0; w < 2; ++w) {
        const uint32_t fav = g_kept[w].fav;  // (a save from before this version: the favourite stays)
        g_kept[w] = it != g_keptSlots.end() ? it->second[size_t(w)] : Kept{};
        if (!g_kept[w].fav) g_kept[w].fav = fav;
    }
    g_mood = Mood{};
}
// (0.73.55) a new playthrough: each starts as a character the mod has never seen, no favourite, nothing worn or eaten yet
void moodFresh() {
    for (int w = 0; w < 2; ++w) g_kept[w] = Kept{};
    g_mood = Mood{};
    clearRecords();
    saveMood();
}

// Recordings (0.42.0): recorded\\NAME1.wav to NAME9.wav in the addon's folder, 44100 a second, one channel, 16 bits. Without them the mod makes its own sounds.
const std::vector<std::vector<int16_t>>& recorded(const std::string& name) {
    static std::map<std::string, std::vector<std::vector<int16_t>>> known;
    auto it = known.find(name);
    if (it != known.end()) return it->second;
    std::vector<std::vector<int16_t>>& all = known[name];
    for (int n = 1; n <= 9; ++n) {
        std::ifstream f(wpath(g_dir + "recorded\\" + name + char('0' + n) + ".wav"), std::ios::binary);
        if (!f) break;
        std::vector<char> b((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        if (b.size() < 44 || b.size() > 2000000 || memcmp(&b[0], "RIFF", 4) != 0 || memcmp(&b[8], "WAVE", 4) != 0) continue;
        bool fits = false;
        for (size_t at = 12; at + 8 <= b.size();) {
            uint32_t len = 0;
            memcpy(&len, &b[at + 4], 4);
            if (len > b.size() - at - 8) len = uint32_t(b.size() - at - 8);
            if (memcmp(&b[at], "fmt ", 4) == 0 && len >= 16) {
                uint16_t form = 0, ways = 0, bits = 0; uint32_t rate = 0;
                memcpy(&form, &b[at + 8], 2), memcpy(&ways, &b[at + 10], 2), memcpy(&rate, &b[at + 12], 4), memcpy(&bits, &b[at + 22], 2);
                fits = form == 1 && ways == 1 && rate == 44100 && bits == 16;
            } else if (memcmp(&b[at], "data", 4) == 0) {
                if (fits && len >= 400) { std::vector<int16_t> s(len / 2); memcpy(s.data(), &b[at + 8], s.size() * 2); all.push_back(std::move(s)); }
                break;
            }
            at += 8 + size_t(len) + (len & 1);
        }
    }
    logf("sounds: %s: %s", name.c_str(), all.empty() ? "made by the mod" : (std::to_string(all.size()) + " recorded").c_str());
    return all;
}
// A sound of the body. From files, so that Windows holds nothing of ours when the plugin goes (Insert).
void hear(Noise what) {
    if (g_sounds <= 0) return;
    acted("Body Sounds");  // (0.73.0)
    static const char* const kName[NOISES] = {"sound_growl.wav", "sound_hiccup.wav", "sound_sigh.wav", "sound_button.wav", "sound_creak.wav", "sound_rip.wav", "sound_crack.wav", "sound_peel.wav", "sound_burp.wav", "sound_groan.wav", "sound_scrape.wav"};
    static int made[NOISES] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
    std::wstring path = wpath(g_dir + kName[what]);
    static const char* const kReal[NOISES] = {"growl", "hiccup", "sigh", "button", "creak", "rip", "crack", "peel", "burp", "groan", "scrape"};
    static const std::vector<std::vector<int16_t>> none;
    // (hiccups and sighs are a voice: Lucia's are hiccupN.wav, Jason's hiccup_mN.wav (0.50.2); Jason has no sigh)
    const bool man = g_run.who == JASON && (what == HICCUP || what == SIGH || what == BURP);
    const std::string name = man ? std::string(kReal[what]) + "_m" : std::string(kReal[what]);
    const auto& real = man && what == SIGH ? none : recorded(name);
    if (!real.empty()) {
        static int last[NOISES][2] = {}, done[NOISES][2][9] = {};  // (done: the loudness its copy was written at, one more)
        int& l = last[what][man];
        const int n = int(real.size()), i = l = n < 2 ? 0 : (l + 1 + std::min(n - 2, int(rnd01() * float(n - 1)))) % n;
        path = wpath(g_dir + "sounds\\" + name + char('1' + i) + ".wav");
        if (done[what][man][i] != g_sounds + 1) {
            CreateDirectoryW(wpath(g_dir + "sounds").c_str(), nullptr);
            const std::vector<int16_t>& s = real[size_t(i)];
            std::vector<uint8_t> b(44 + s.size() * 2);
            auto put = [&](size_t at, uint32_t v, int bytes) { for (int j = 0; j < bytes; ++j) b[at + size_t(j)] = uint8_t(v >> (8 * j)); };
            memcpy(&b[0], "RIFF", 4), put(4, uint32_t(b.size() - 8), 4), memcpy(&b[8], "WAVEfmt ", 8), put(16, 16, 4), put(20, 1, 2), put(22, 1, 2), put(24, 44100, 4);
            put(28, 88200, 4), put(32, 2, 2), put(34, 16, 2), memcpy(&b[36], "data", 4), put(40, uint32_t(s.size() * 2), 4);
            const float by = std::min(1.f, g_sounds / 100.f);
            for (size_t j = 0; j < s.size(); ++j) put(44 + j * 2, uint16_t(int16_t(float(s[j]) * by)), 2);
            std::ofstream f(path, std::ios::binary | std::ios::trunc);
            if (!f || !f.write(reinterpret_cast<const char*>(b.data()), std::streamsize(b.size()))) return;
            done[what][man][i] = g_sounds + 1;
        }
        g_voiceUntil = g_now + double(real[size_t(i)].size()) / 44100.0;
    } else if (made[what] != g_sounds) {
        const std::vector<uint8_t> b = wave(what, g_sounds / 100.f);
        std::ofstream f(path, std::ios::binary | std::ios::trunc);
        if (!f) return;
        f.write(reinterpret_cast<const char*>(b.data()), std::streamsize(b.size()));
        made[what] = g_sounds;
    }
    using Play = BOOL(WINAPI*)(LPCWSTR, HMODULE, DWORD);
    static const Play play = [] { const HMODULE m = LoadLibraryW(L"winmm.dll"); return m ? reinterpret_cast<Play>(GetProcAddress(m, "PlaySoundW")) : nullptr; }();
    if (play) play(path.c_str(), nullptr, 0x00020000 | 0x0001 | 0x0002);  // SND_FILENAME | SND_ASYNC | SND_NODEFAULT
}

bool quietSeat();
// A burp (0.52.0): one after eating a lot, once the last bite is down; the next only after the stomach has emptied a good part
bool g_burps = true;
void burpNow() { hear(BURP), cfit::g_burpAt.store(int64_t((cfit::clockNow() + 0.02) * 1e6), std::memory_order_relaxed); }
void burpTick(int who, float full, bool may) {
    static bool done[2] = {};
    static double at = -1;
    bool& d = done[moodWho(who)];
    if (full < 0.6f) d = false;
    if (full < 0.85f || g_now - g_mealEnd > 60.0) { at = -1; return; }
    if (d) return;
    if (at < g_mealEnd) at = g_mealEnd + 2.5 + 3.0 * rnd01();
    if (g_now < at || g_now < g_voiceUntil + 0.6 || !may) return;
    d = true;
    if (g_burps) burpNow(), logf("mood: a burp (%.0f%% full)", full * 100.f), acted("Burps");
}

// ---- a line somebody says: over their head while they are in view, else low in the middle -------------------------------------
struct Said { const char* text = nullptr; Ped by; double from = 0, until = -1; uint32_t colour = 0xFFFFFF; bool sent = false; uint32_t handle = 0; };
Said g_line[2];  // the second: whoever laughs along
// (0.73.1) Lines as Game Subtitles: what strangers say goes through the game's own subtitles (ViceHook's hudSubtitle, 0.14.0 on, looked up at run
// time; seen working on larp 2026-12-23), the speaker first. A laugh-along while the first line is up joins it on the same line. When the game
// takes none (or an older ViceHook), the line is drawn over the speaker as before.
bool g_gameSubs = true;
namespace gsub {
using Sub = uint32_t (*)(const char*, int);
using Clear = BOOL (*)(uint32_t);
Sub sub = nullptr;
Clear clear = nullptr;
bool ready() {
    static bool tried = false;
    if (!tried) {
        tried = true;
        const HMODULE vh = GetModuleHandleW(L"ViceHook.dll");
        sub = vh ? reinterpret_cast<Sub>(GetProcAddress(vh, "hudSubtitle")) : nullptr, clear = vh ? reinterpret_cast<Clear>(GetProcAddress(vh, "hudSubtitleClear")) : nullptr;
        logf("speech: %s", sub && clear ? "lines go through the game's own subtitles" : "this ViceHook has no subtitle function: lines are drawn over the speaker");
    }
    return sub && clear;
}
const char* const kWho[2] = {"Stranger", "Passer-by"};
}  // namespace gsub
void drawSaid(Said& l, float low) {
    if (!l.text || g_now < l.from) return;
    if (g_now >= l.until) { l = Said{}; return; }
    if (g_api && KEROSENE_API_HAS(g_api, get_state) && (g_api->get_state(C()) & KEROSENE_STATE_CLEAN_MODE)) return;
    float x = 0.5f, y = low;
    if (alive(l.by)) {
        Vector3 p = ENTITY::GET_ENTITY_COORDS(l.by, FALSE);
        p.z += 1.05f;
        alignas(16) float sx[4] = {}, sy[4] = {};
        if (GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD(p, reinterpret_cast<Any>(sx), reinterpret_cast<Any>(sy)) && sx[0] > 0.08f && sx[0] < 0.92f && sy[0] > 0.06f && sy[0] < 0.92f)
            x = sx[0], y = sy[0];
    }
    const float a = std::min(1.f, std::min(float(g_now - l.from) / 0.2f, float(l.until - g_now) / 0.5f));
    const uint32_t al = uint32_t(std::max(1.f, a * 235.f));
    drawText(l.text, x + 0.001f, y + 0.0015f, 0.024f, al, 1);
    drawText(l.text, x, y, 0.024f, (l.colour << 8) | al, 1);
}
void drawSaid() {
    const bool clean = g_api && KEROSENE_API_HAS(g_api, get_state) && (g_api->get_state(C()) & KEROSENE_STATE_CLEAN_MODE);
    if (g_gameSubs && !clean && gsub::ready())
        for (int i = 0; i < 2; ++i) {
            Said& l = g_line[i];
            if (!l.text || l.sent || g_now < l.from || g_now >= l.until) continue;
            Said& o = g_line[1 - i];
            const bool with = o.text && o.sent && o.handle && g_now >= o.from && g_now < o.until;
            char text[400];
            if (with) snprintf(text, sizeof text, "%s: %s   %s: %s", gsub::kWho[0], g_line[0].text, gsub::kWho[1], g_line[1].text);  // (both up: one line, the first speaker first)
            else snprintf(text, sizeof text, "%s: %s", gsub::kWho[i], l.text);
            const double until = with ? std::max(l.until, o.until) : l.until;
            const int ms = int(std::max(1.0, std::min(30000.0, (until - g_now) * 1000.0)));
            if (with) gsub::clear(o.handle);
            const uint32_t h = gsub::sub(text, ms);
            l.sent = true, l.handle = h;
            if (with) o.handle = h, o.until = until, l.until = until;
            static int told = 0;
            if (told++ < 20) logf("speech: \"%s\" %s", text, h ? "as a subtitle" : "refused by the game: drawn instead");
        }
    for (int i = 0; i < 2; ++i) {
        Said& l = g_line[i];
        if (l.sent && l.handle) { if (g_now >= l.until) l = Said{}; continue; }  // (the game shows it)
        drawSaid(l, i ? 0.825f : 0.86f);
    }
}
void sayOver(int i, const Ped& by, const char* text, uint32_t colour, double wait, double secs) {
    Said& l = g_line[i & 1];
    if (l.sent && l.handle && gsub::clear && !(g_line[1 - (i & 1)].handle == l.handle && g_now < g_line[1 - (i & 1)].until)) gsub::clear(l.handle);  // (0.73.1) a new line takes the old one's place
    l.text = text, l.by = by, l.from = g_now + wait, l.until = g_now + wait + secs, l.colour = colour, l.sent = false, l.handle = 0;
}

// ---- people who see them -------------------------------------------------------------------------------------------------------
bool idles(const Ped& e) {  // stands about with nothing to do: whoever walks or is busy would not go back to it
    return ENTITY::GET_ENTITY_SPEED(e) < 0.15f && !PED::IS_PED_USING_ANY_SCENARIO(e, FALSE) && !TASK::IS_PED_ACTIVE_IN_SCENARIO(e, FALSE) && !TASK::IS_PED_RUNNING_TASK_ITEM_INTERACTION(e, FALSE);
}
bool stranger(const Ped& e, const Ped& me) {
    return PED::IS_PED_HUMAN(e) && !PED::IS_PED_DEAD_OR_DYING(e, TRUE) && !PED::IS_PED_IN_ANY_VEHICLE(e, FALSE, FALSE, FALSE) && !PED::IS_PED_RAGDOLL(e) && !PED::IS_PED_FLEEING(e) &&
           !PED::IS_PED_IN_COMBAT(e, me) && !PED::IS_PED_IN_MELEE_COMBAT(e) && whoOf(e) < 0 && !ENTITY::IS_ENTITY_A_MISSION_ENTITY(e);
}
// Somebody else nearby laughs along with a joke, or at a popped button (0.38.0): a line, and a turn of the head if they only stand there.
void snicker(const Ped& me, const Vector3& here, const Ped& not_, float chance, double wait, int kind = 0) {  // (kind 1: 0.72.0, a seam or a button just went; 2: 0.73.1, wedged in a car seat)
    const bool rip = kind == 1;
    static int last = -1;
    if (g_jokes <= 0 || rnd01() > chance * Mood::by(g_jokes)) return;
    if (g_now < g_run.fightUntil || wantedNow(me) > 0) return;
    Ped who;
    float best = 9.f;
    forNearby(me, [&](const Ped& e) {
        if (e == not_) return false;
        const Vector3 q = ENTITY::GET_ENTITY_COORDS(e, FALSE);
        const float dx = q.x - here.x, dy = q.y - here.y, d = std::sqrt(dx * dx + dy * dy);
        if (d < best && d > 1.f && std::fabs(q.z - here.z) < 1.5f && stranger(e, me)) best = d, who = e;
        return false;
    });
    if (!who.valid()) return;
    if (kind == 2) { static int lastW = -1; int j = int(rnd01() * 0.999f * float(std::size(kWedged))); if (j == lastW) j = (j + 1) % int(std::size(kWedged)); lastW = j; return sayOver(1, who, kWedged[j], 0xFFD0A0, wait, 2.8); }
    if (rip) return sayOver(1, who, kRipReact[std::min(int(std::size(kRipReact)) - 1, int(rnd01() * float(std::size(kRipReact))))], 0xFFD0A0, wait, 2.6);
    int i = int(rnd01() * 0.999f * float(std::size(kSnickers)));
    if (i == last) i = (i + 1) % int(std::size(kSnickers));
    last = i;
    sayOver(1, who, kSnickers[i], 0xFFD0A0, wait, 2.6);
    if (idles(who)) TASK::TASK_TURN_PED_TO_FACE_ENTITY(who, me, 3000, -1.f, -1.f, -1.f);
    Mood::add(keptNow(), -1.f * Mood::hurtBy(keptNow(), g_now), SRC_PEOPLE);  // (0.73.1: -1, was -1.5)
    static int told = 0;
    if (told++ < 20) logf("people: somebody at %.1f m laughs along", best);
    acted("Jokes");
}
// (0.73.0) Loud Sneaking: crouched and on the move, heavy steps and breath give them away, more with the stage and the less breath is left. The
// game's header (Kerosene 0.14.5) has no native that makes the played one louder to the game's people, so this is what can be done safely: louder
// skin claps (slap.inc, needs Skin Sounds), a breath now and then when the breath is half used or more (needs Panting Sound), and every 8 s at most
// somebody near who only stands about turns to look (the same turn as Stares). No mission people, nobody in a fight, never when wanted; it alerts nobody.
void sneakTick(const Ped& me, const Vector3& here, float dt, bool foot, bool swim, bool special, float speed, int s) {
    const float part = partOf(s), used = std::min(1.f, std::max(0.f, g_run.breath / 100.f));
    const bool sneaks = g_sneak > 0 && g_crouched && foot && !swim && !special && speed > 0.3f && part > 0 && g_run.deb > 0;
    const float to = sneaks ? Mood::by(g_sneak) * (0.25f + 0.75f * part) * (0.6f + 0.4f * used + (winded() ? 0.4f : 0.f)) : 0.f;
    g_sneakNow += (to - g_sneakNow) * (1.f - std::exp(-std::max(0.f, dt) / 0.7f));
    if (!std::isfinite(g_sneakNow) || g_sneakNow < 0.002f) g_sneakNow = 0;
    static bool was = false;
    static int told = 0;
    if (sneaks != was && told < 30) ++told, logf("sneaking: %s (loudness %.2f, breath %.0f%% used)", sneaks ? "crouched and moving: heavy steps heard" : "over", to, g_run.breath);
    was = sneaks;
    if (g_sneakNow > 0.05f) actedFor("Loud Sneaking", dt);
    if (!sneaks || g_now < g_run.fightUntil || wantedNow(me) > 0) return;
    static double pantAt = 0, lookAt = 0;
    if (g_pant > 0 && used > 0.5f && g_now >= pantAt && g_now >= g_run.nextPant) {
        pantAt = g_now + (5.0 + 5.0 * rnd01()) / std::max(0.3f, g_sneakNow);
        g_run.nextPant = g_now + g_cfg.pantEvery;
        AUDIO::PLAY_PAIN(me, g_pant, 0.f, FALSE, FALSE);
    }
    if (g_now < lookAt) return;
    lookAt = g_now + 8.0;
    if (rnd01() > 0.6f * std::min(1.f, g_sneakNow)) return;
    const float reach = 3.f + 4.f * std::min(1.f, g_sneakNow);
    Ped who;
    float best = reach;
    forNearby(me, [&](const Ped& e) {
        const Vector3 q = ENTITY::GET_ENTITY_COORDS(e, FALSE);
        const float dx = q.x - here.x, dy = q.y - here.y, d = std::sqrt(dx * dx + dy * dy);
        if (d < best && std::fabs(q.z - here.z) < 2.f && stranger(e, me) && idles(e)) best = d, who = e;
        return false;
    });
    if (!who.valid()) return;
    TASK::TASK_TURN_PED_TO_FACE_ENTITY(who, me, 2500, -1.f, -1.f, -1.f);
    static int looks = 0;
    if (looks++ < 30) logf("sneaking: somebody at %.1f m hears the steps and turns to look (loudness %.2f)", best, g_sneakNow);
}
// Somebody who stands in the way makes a show of stepping aside (0.38.0). Twice a second, while walking.
int g_aside = 100;
void aside(const Ped& me, int s, const Vector3& here, float speed) {
    static double next = 0;
    if (g_aside <= 0 || partOf(s) < 0.2f || speed < 0.5f || g_now < next) return;
    const Vector3 f = ENTITY::GET_ENTITY_FORWARD_VECTOR(me);
    Ped who;
    float best = 3.0f, right = 0;
    forNearby(me, [&](const Ped& e) {
        const Vector3 q = ENTITY::GET_ENTITY_COORDS(e, FALSE);
        const float dx = q.x - here.x, dy = q.y - here.y, ahead = dx * f.x + dy * f.y, r = dx * f.y - dy * f.x;
        if (ahead < 0.8f || ahead > best || std::fabs(r) > 0.9f || std::fabs(q.z - here.z) > 0.8f || !stranger(e, me) || !idles(e)) return false;
        best = ahead, who = e, right = r;
        return false;
    });
    if (!who.valid()) return;
    next = g_now + 4.0;
    if (rnd01() > 0.5f * Mood::by(g_aside) * (0.5f + partOf(s))) return;
    // to the side they stand on already, if there is room
    const Vector3 q = ENTITY::GET_ENTITY_COORDS(who, FALSE);
    float p[3], n[3];
    for (float side : {right >= 0 ? 1.f : -1.f, right >= 0 ? -1.f : 1.f}) {
        const Vector3 to = vec3(q.x + f.y * 1.5f * side, q.y - f.x * 1.5f * side, q.z);
        if (ray(vec3(q.x, q.y, q.z), vec3(q.x + f.y * 2.f * side, q.y - f.x * 2.f * side, q.z), who, p, n)) continue;  // something there
        if (!ray(to, vec3(to.x, to.y, to.z - 1.8f), who, p, n) || std::fabs(p[2] - (q.z - 1.f)) > 0.35f) continue;       // no ground, or a step
        TASK::TASK_GO_STRAIGHT_TO_COORD(who, to.x, to.y, to.z, 1.0f, Any(4000), 0, Any(0), 0.5f, 0.f, 0);
        static int last = -1;
        int i = int(rnd01() * 0.999f * float(std::size(kAside)));
        if (i == last) i = (i + 1) % int(std::size(kAside));
        last = i;
        if (g_jokes > 0 && !g_line[0].text) sayOver(0, who, kAside[i], 0xFFD0A0, 0.0, 2.6);
        Mood::add(keptNow(), -0.6f * Mood::hurtBy(keptNow(), g_now), SRC_PEOPLE);  // (0.73.1: -0.6, was -1)
        next = g_now + 45.0 / std::max(0.2f, Mood::by(g_aside));
        static int told = 0;
        if (told++ < 20) logf("people: one at %.1f m steps aside", best);
        acted("Step Aside");
        return;
    }
}
double g_speakNow = -1;  // Try It: the next one who can, says something
// (0.72.1) A parked or slow car within 3 m of them, for what strangers say. Only when one is about to speak.
bool carNear(const Ped& me, const Vector3& here) {
    alignas(16) uint64_t buf[8] = {};
    PED::GET_PED_NEARBY_VEHICLES(me, reinterpret_cast<Any>(buf));
    const uint64_t arr = buf[0];
    if (!readableMem(arr, 0x30)) return false;
    const uint64_t* q = reinterpret_cast<const uint64_t*>(arr);
    const uint64_t count = q[2];
    if (count == 0 || count > 512 || !readableMem(arr + 0x28, size_t(count) * 16)) return false;
    for (uint64_t i = 0; i < count && i < 12; ++i) {
        Vehicle v;
        v.a = q[5 + i * 2], v.b = q[6 + i * 2];
        if (!alive(v) || !ENTITY::IS_ENTITY_A_VEHICLE(v) || ENTITY::GET_ENTITY_SPEED(v) > 2.f) continue;
        const Vector3 p = ENTITY::GET_ENTITY_COORDS(v, FALSE);
        const float dx = here.x - p.x, dy = here.y - p.y;
        if (dx * dx + dy * dy < 9.f && std::fabs(here.z - p.z) < 2.f) return true;
    }
    return false;
}
void meet(const Ped& me, int s, const Vector3& here, When when, bool newOutfit, Kept& k, int hour, float full, bool home) {  // twice a second, when all is calm
    static double next = 0;
    static std::vector<Entity> met;
    static int lastJoke = -1, lastKind = -1, told = 0;
    if (next <= 0) next = g_now + 20.0;
    const bool asked = g_speakNow > 0;
    if (!asked && (g_now < next || g_often <= 0 || (g_jokes <= 0 && g_kind <= 0 && g_stares <= 0))) return;
    Ped who;
    float best = asked ? 15.f : 7.f;
    forNearby(me, [&](const Ped& e) {
        const Vector3 q = ENTITY::GET_ENTITY_COORDS(e, FALSE);
        const float dx = q.x - here.x, dy = q.y - here.y, d = std::sqrt(dx * dx + dy * dy);
        if (!(d < best) || d < 1.2f || std::fabs(q.z - here.z) > 1.5f || (!asked && std::find(met.begin(), met.end(), e) != met.end())) return false;
        if (!stranger(e, me) || (!asked && !PED::IS_PED_FACING_PED(e, me, 70.f))) return false;
        best = d, who = e;
        return false;
    });
    if (asked && !who.valid()) { if (g_now - g_speakNow > 3.0) g_speakNow = -1, notifyf("Living Large: nobody within 15 metres. Try it in a busy street"); return; }
    if (!who.valid() || (!asked && !ENTITY::HAS_ENTITY_CLEAR_LOS_TO_ENTITY(who, me, TRUE, FALSE))) return;
    g_speakNow = -1;
    met.push_back(who);
    if (met.size() > 24) met.erase(met.begin());
    if (!asked && rnd01() > 0.45f) return;  // most just walk by
    static int turn = 0;
    const Tone tone = asked ? (turn++ % 2 ? KIND : JOKE) : toneOf(float(g_jokes) * perk::jokesBy(), float(g_kind) * perk::kindBy(), float(g_stares), partOf(s), k.mood, newOutfit, when, rnd01());
    if (tone == NOTHING) return;
    next = g_now + (40.0 + 70.0 * rnd01()) / std::max(0.2f, g_often / 100.f);
    // (0.73.0) Getting Used to It: while a gain is new, it stings a self-conscious one a little more
    const float bigger = g_usedTo > 0 && k.usual >= 0 && k.att == SELF_CONSCIOUS ? Mood::to01((life::stageNow(g_run.who) - k.usual - 0.25f) / 0.75f) : 0.f;
    const float shrug = (1.f - 0.6f * Mood::to01((k.mood - 60.f) / 40.f)) * Mood::hurtBy(k, g_now) * (1.f + 0.4f * bigger);  // confident: it hardly matters (0.67.0: and how they feel about their size, and the night)
    auto say = [&](const char* text, uint32_t colour) { tips::due(tips::PEOPLE), sayOver(0, who, text, colour, 0.0, 4.0); };
    // (0.72.0) a tight or burst outfit, or soaked through, is what they talk about about half the time
    static int lastT[6] = {-1, -1, -1, -1, -1, -1};
    const bool tightNow = g_snug > 0 && g_tight > 0.4f, wetNow = g_soakBy > 0 && g_soakNow > 60.f;
    const char* about = nullptr;
    auto from = [&](auto& list, int slot) { const int j = pickLine(list, when, lastT[slot], rnd01()); if (j >= 0) lastT[slot] = j, about = list[j].text; };
    const bool night = hour >= 21 || hour < 5;
    if (tone == JOKE || tone == KIND) {
        const float d = rnd01();
        if (g_burstNow && d < 0.6f) tone == JOKE ? from(kBurstMean, 0) : from(kBurstKind, 1);
        else if (tightNow && d < 0.5f) tone == JOKE ? from(kTightMean, 2) : from(kTightKind, 3);
        else if (wetNow && d < 0.5f) tone == JOKE ? from(kSweatMean, 4) : from(kSweatKind, 5);
    }
    // (0.72.1) the moment and the place: only the first that is true gets its roll, else the lists for any time
    static int lastM[22];
    static bool primed = false;
    if (!primed) primed = true, std::fill(std::begin(lastM), std::end(lastM), -1);
    auto pick = [&](auto& list, int slot) { const int j = pickLine(list, when, lastM[slot], rnd01(), night); if (j >= 0) lastM[slot] = j, about = list[j].text; };
    const bool joke = tone == JOKE;
    if (!about && (tone == JOKE || tone == KIND)) {
        const float d = rnd01(), part = partOf(s);
        if (!joke && (k.mood > 50.f || newOutfit) && d < (newOutfit ? 0.3f : 0.2f)) pick(kAdmire, 0);
        else if (full > 0.85f) { if (d < 0.45f) joke ? pick(kStuffedMean, 1) : pick(kStuffedKind, 2); }
        else if (newOutfit) { if (d < 0.5f) joke ? pick(kNewMean, 3) : pick(kNewKind, 4); }
        else if (g_rainNow > 0.3f && !g_insideNow) { if (d < 0.4f) joke ? pick(kRainMean, 5) : pick(kRainKind, 6); }
        else if (night) { if (d < 0.35f) joke ? pick(kNightMean, 7) : pick(kNightKind, 8); }
        else if (hour >= 5 && hour < 11 && d < 0.35f) joke ? pick(kMorningMean, 9) : pick(kMorningKind, 10);
        if (!about && g_insideNow && !home) { if (rnd01() < 0.35f) joke ? pick(kIndoorsMean, 11) : pick(kIndoorsKind, 12); }
        else if (!about && !g_insideNow && rnd01() < 0.35f && carNear(me, here)) joke ? pick(kCarMean, 13) : pick(kCarKind, 14);
        if (!about && part >= 0.75f && rnd01() < 0.3f) joke ? pick(kBigMean, 15) : pick(kBigKind, 16);
        else if (!about && part >= 0.2f && part < 0.4f && rnd01() < 0.25f) joke ? pick(kEarlyMean, 17) : pick(kEarlyKind, 18);
    }
    if (tone == JOKE) {
        const int i = about ? -1 : pickLine(kJokes, when, lastJoke, rnd01(), night);
        if (!about && i < 0) return;
        if (!about) lastJoke = i;
        say(about ? about : kJokes[i].text, 0xFFB080), Mood::add(k, -4.f * shrug, SRC_PEOPLE);  // (0.73.1: -4, was -5)
        snicker(me, here, who, 0.5f, 1.4);
    } else if (tone == KIND) {
        const int i = about ? -1 : pickLine(kKind, when, lastKind, rnd01());
        if (!about && i < 0) return;
        if (!about) lastKind = i;
        say(about ? about : kKind[i].text, 0xB0E8FF), Mood::add(k, 6.f * Mood::liftBy(k), SRC_PEOPLE);
    } else Mood::add(k, -1.f * shrug, SRC_PEOPLE);  // (0.73.1: a stare -1, was -1.5)
    g_seen.by = who, g_seen.until = g_now + (tone == STARE ? 3.0 : 4.0), g_seen.mean = tone != KIND;
    const bool idle = idles(who);
    if (idle && g_stares > 0) TASK::TASK_TURN_PED_TO_FACE_ENTITY(who, me, 3000, -1.f, -1.f, -1.f);
    acted(tone == JOKE ? "Jokes" : tone == KIND ? "Kind Words" : "Stares");
    if (told++ < 40) logf("people: %s at %.1f m%s, mood now %.0f", tone == JOKE ? "a joke" : tone == KIND ? "a kind word" : "a stare", best, idle ? ", turns to look" : "", k.mood);
}

// Is the sun off them: indoors, or something between them and it. The sun goes from east over south to west, as the clock says. Once a second.
bool inShade(const Ped& me, const Vector3& here, int hour) {
    static double next = 0;
    static bool shade = false;
    if (g_now < next) return shade;
    next = g_now + 1.0;
    if (INTERIOR::GET_INTERIOR_FROM_ENTITY(me) != 0) return shade = true;
    const float a = 3.14159265f * std::min(1.f, std::max(0.f, (float(hour) + 0.5f - 6.f) / 14.f));
    Vector3 from = here, to = here;
    from.z += 1.1f;
    to.x = from.x + 45.f * std::cos(a), to.y = from.y - 18.f * std::sin(a), to.z = from.z + std::max(8.f, 45.f * std::sin(a));
    float at[3], normal[3];
    return shade = ray(from, to, me, at, normal);
}

// ---- from lifestyle.inc and weight.inc ------------------------------------------------------------------------------------------
std::string foodName(uint32_t item);
bool atHome();
void fed(int w, float kc) {  // a meal over
    Kept& k = g_kept[moodWho(w)];
    const bool seen = g_lastItem && g_now - g_lastItemAt < 30.0, fav = k.fav && g_lastItem == k.fav && seen;
    g_mealEnd = g_now;
    if (seen && (g_foods.size() < 200 || g_foods.count(g_lastItem))) {
        Food& d = g_foods[g_lastItem];
        d.kcal = kc, ++d.times[moodWho(w)];
        // the same thing three times, and nothing chosen yet: they have found their favourite (0.38.0)
        if (!k.fav && d.times[moodWho(w)] >= 3) {
            k.fav = g_lastItem;
            newsf(news::TOAST, "Living Large: %s has had this three times now: the new favourite food (Food page)", whoName(w));
            logf("mood: item %08X becomes %s's favourite", g_lastItem, whoName(w));
        }
    }
    static uint32_t before[2] = {};
    static int again[2] = {};
    const int i = moodWho(w);
    const FoodRow* what = seen ? food::row(g_lastItem) : nullptr;
    again[i] = seen && before[i] == g_lastItem ? again[i] + 1 : 0, before[i] = seen ? g_lastItem : 0;
    const bool craved = g_mood.craves(g_now);
    const auto favHad = g_foods.find(k.fav);
    const float comfortBy = perk::comfort(i, fav, k.mood, k.fav, favHad != g_foods.end() ? favHad->second.times[i] : 0);
    float by = g_mood.fed(k, g_now, kc, fav, life::fullness(w), what ? what->taste : 0, again[i]);
    if (what) {  // (0.73.62) fresh things and water help Out of Shape; fried, sweet or fizzy ones, past the third of a day, add to it
        const uint16_t t = what->taste;
        const bool water = t == 0 && what->kcal == 0, good = water || ((t & FRESH) && !(t & (FRIED | BOOZE))), junk = !good && ((t & (FRIED | FIZZY)) || ((t & SWEET) && !(t & FRESH)));
        if (const float d = Mood::ateKind(k, good, junk); d != 0) logf("mood: %s, out of shape %+.1f (%s), now %.0f", foodName(g_lastItem).c_str(), d, good ? "fresh or water" : "fried, sweet or fizzy, past the third today", k.strain);
    }
    if (comfortBy != 1.f && by > 0) acted("Comfort Food"), Mood::add(k, by * (comfortBy - 1.f), SRC_FOOD), by *= comfortBy, logf("perks: comfort food, the lift times %.1f", comfortBy);
    if (const char* p = perk::ate(i, what ? what->taste : 0, kc, life::fullness(w), winded(), g_now)) { logf("perks: %s", p), acted("Perks"); if (on(NOTICES)) newsf(news::TOAST, "Living Large: %s", p); }
    if (craved && g_mood.hit && on(NOTICES)) newsf(news::TOAST, "Living Large: exactly what %s wanted", whoName(w));
    static int told = 0;
    if (told++ < 60) logf("mood: ate %.0f kcal of %s%s%s: %+.0f, now %.0f", kc, seen ? foodName(g_lastItem).c_str() : "something", fav ? ", the favourite" : "", craved && g_mood.hit ? ", what they craved" : "", by, k.mood);
}
void dayOver(int w, float eaten, float used, float effort, int stage) {
    Kept& k = g_kept[moodWho(w)];
    const float was = k.strain;
    Mood::dayOver(k, eaten, used, effort / 60.f, partOf(stage), rnd01(), rnd01());
    if (g_health > 0 && on(NOTICES) && ((was < 40.f && k.strain >= 40.f) || (was < 70.f && k.strain >= 70.f)))  // (0.73.50: Out of Shape, was "sluggish")
        newsf(news::TOAST, "Living Large: %s %s (%.0f of 100). Walking, running, swimming, cycling, a good night and fresh food or water bring it down", whoName(w),
              k.strain >= 70.f ? "is out of shape" : "is getting a bit out of shape", k.strain);
    logf("mood: %s's day over: out of shape %.0f -> %.0f (size %+.1f, ate more than used %+.1f; during the day: %.1f active minutes %+.1f, sleep and food %+.1f), the next day %+.0f", whoName(w),
         was + k.lastActive + k.lastCare, k.strain, k.lastSize, k.lastFood, k.lastMin, k.lastActive, k.lastCare, k.day);
}
double g_sleptAt = -1e9;
// (0.67.0) How well: 0-100 from the hours, snoring (the heavier, the likelier), a full stomach, the mood and strain at bedtime, sore
// feet, and home or not. Good: breath back faster, a little more from training, a better mood. Bad: slower before noon, breath
// short, cravings more often, stumbles, jokes sting more. Both wear off over the day (Mood::rested).
void slept(int w, int hours) {  // the clock went on by some hours at once
    Kept& k = g_kept[moodWho(w)];
    if (const float now = life::stageNow(w); g_usedTo > 0 && k.usual >= 0 && now >= 0)  // (0.73.0) the night counts for getting used to it: a game hour is 120 s
        k.usual += (now - k.usual) * (1.f - std::exp(-float(hours) * 120.f * Mood::by(g_usedTo) / 2880.f));
    const float part = partOf(stageOf(w)), by = Mood::by(g_sleepBy), full = life::weighs() ? life::fullness(w) : 0.f;
    struct Why { float v; const char* text; } why[7] = {
        {hours < 6 ? -8.f * float(6 - hours) : hours >= 7 && hours <= 10 ? 6.f : hours > 11 ? -6.f : 0.f, hours < 6 ? "too few hours" : hours > 11 ? "slept too long, groggy" : "a full night"},
        {-(rnd01() < 0.25f + 0.65f * part ? 12.f + 18.f * part : 0.f) * by, "snoring, awake every hour"},
        {full > 0.85f ? -14.f * by : full > 0.7f ? -7.f * by : full < 0.05f && life::weighs() ? -6.f * by : 0.f, full > 0.7f ? "a heavy meal before bed" : "went to bed hungry"},
        {k.mood < 40.f ? -(40.f - k.mood) * 0.45f * by : k.mood > 65.f ? 5.f : 0.f, k.mood < 40.f ? "a low mood kept them up" : "went to bed content"},
        {-0.15f * k.strain * by, "out of shape, achy"},
        {g_tired[moodWho(w)].sore > 60.f ? -5.f * by : 0.f, "sore feet and back"},
        {atHome() ? 8.f : -4.f * by, atHome() ? "their own bed" : "not their own bed"},
    };
    float q = 68.f + 10.f * (rnd01() - 0.5f);
    for (const Why& y : why) q += y.v;
    q = std::min(100.f, std::max(0.f, q));
    const Why* worst = &why[0];
    const Why* best = &why[0];
    for (const Why& y : why) { if (y.v < worst->v) worst = &y; if (y.v > best->v) best = &y; }
    g_sleptAt = g_now;
    k.sleep = g_sleepBy > 0 ? q : 65.f, k.wokeAt = g_now, k.badNight = k.sleep < 40.f;
    if (g_sleepBy > 0) acted("Bad Nights"), tips::due(tips::SLEEP);  // (0.73.0: a night that counts)
    Mood::add(k, (k.sleep - 55.f) / 4.f * std::min(1.f, by), SRC_REST);
    if (g_sleepBy > 0) if (const float off = Mood::restedWell(k, k.sleep); off > 0) logf("mood: %s's good night: out of shape %.1f off, now %.0f", whoName(w), off, k.strain);  // (0.73.62)
    const char* word = k.sleep >= 80 ? "slept wonderfully" : k.sleep >= 60 ? "slept well" : k.sleep >= 40 ? "slept so-so" : k.sleep >= 20 ? "slept badly" : "barely slept";
    if (on(NOTICES) && g_sleepBy > 0)
        newsf(news::TOAST | news::LONG, "Living Large: %s %s (%.0f of 100): %s", whoName(w), word, k.sleep, k.sleep >= 60 ? best->text : worst->v < 0 ? worst->text : "a restless night");
    logf("mood: %s slept %d hours: %.0f of 100 (hours %+.0f, snoring %+.0f, stomach %+.0f, mood %+.0f, strain %+.0f, sore %+.0f, bed %+.0f)", whoName(w), hours, k.sleep,
         why[0].v, why[1].v, why[2].v, why[3].v, why[4].v, why[5].v, why[6].v);
}

// (0.73.0) Getting Used to It: the size they are used to follows the real one over about three game days (2880 s of play is one). A whole stage or
// more away from it: noticed once (again only after it has come within half a stage), with a small change of mood by Feelings About Gaining.
void usualTick(int who, Kept& k) {
    static double last = -1;
    if (last >= 0 && g_now - last < 1.0) return;
    const float secs = last < 0 ? 0.f : float(std::min(5.0, g_now - last));
    last = g_now;
    if (g_usedTo <= 0) { if (k.usual >= 0) k.usual = -1, k.usualSaid = 0, logf("usual size: off: forgotten"); return; }
    const float now = life::stageNow(who);
    if (now < 0) return;
    if (k.usual < 0) { k.usual = now, k.usualSaid = 0, logf("usual size: %s is used to stage %.2f", whoName(who), now); return; }
    k.usual += (now - k.usual) * (1.f - std::exp(-secs * Mood::by(g_usedTo) / 2880.f));
    if (!std::isfinite(k.usual)) k.usual = now;
    const float d = now - k.usual;
    if (std::fabs(d) < 0.5f && k.usualSaid) k.usualSaid = 0, logf("usual size: %s is used to it now (stage %.2f)", whoName(who), k.usual);
    const int way = d >= 1.f ? 1 : d <= -1.f ? -1 : 0;
    if (!way || way == k.usualSaid) return;
    k.usualSaid = way;
    const int att = std::max(0, std::min(2, k.att));
    const char* line = (way > 0 ? kUsualGain : kUsualLoss)[att][std::min(2, int(rnd01() * 3.f))];
    Mood::add(k, kUsualMood[way > 0 ? 0 : 1][att], SRC_LOOKS);
    if (on(NOTICES)) newsf(news::TOAST, "Living Large: %s", line);
    acted("Getting Used to It");
    logf("usual size: %s is %s than usual (stage %.2f, used to %.2f): \"%s\", mood %+.0f", whoName(who), way > 0 ? "bigger" : "smaller", now, k.usual, line, kUsualMood[way > 0 ? 0 : 1][att]);
}
// (0.73.0) Pleasantly Full: about a third to three quarters full lifts the mood slowly and brings breath back a little faster; it comes and goes over tens of seconds
void pleasantTick(Mood& m, Kept& k, const Feels& n, float dt) {
    const float f = n.counts && std::isfinite(n.full) ? n.full : 0.f;
    const float band = f <= 0.10f || f >= 0.90f ? 0.f : f < 0.35f ? (f - 0.10f) / 0.25f : f <= 0.75f ? 1.f : (0.90f - f) / 0.15f;
    const float to = g_pleasant > 0 ? band * Mood::by(g_pleasant) : 0.f;
    g_fullNice += (to - g_fullNice) * (1.f - std::exp(-std::max(0.f, dt) / 20.f));
    if (!std::isfinite(g_fullNice) || (to == 0 && g_fullNice < 0.003f)) g_fullNice = 0.f;
    if (g_fullNice <= 0) return;
    m.breathBack *= 1.f + 0.08f * g_fullNice;
    Mood::add(k, 0.02f * g_fullNice * dt, SRC_FOOD);  // (0.73.1: twice as much)
    actedFor("Pleasantly Full", dt);
    static bool high = false;
    static double saidAt = -1e9;
    if (!high && g_fullNice > 0.6f) {
        high = true, logf("pleasantly full: %.0f%% full, breath back +%.0f%%", f * 100.f, 8.f * g_fullNice);
        if (g_now - saidAt > 1200.0 && on(NOTICES)) saidAt = g_now, newsf(news::TOAST, "Living Large: pleasantly full");
    } else if (high && g_fullNice < 0.3f) high = false, logf("pleasantly full: over (%.0f%% full)", f * 100.f);
}
// ---- outfits: new ones lift the mood, old ones get tight ---------------------------------------------------------------------------
uint32_t outfitNow() {  // 0: nothing known
    uint32_t h = 2166136261u;
    bool any = false;
    for (const char* name : {cfit::wornName(0), cfit::wornName(1)}) {
        for (const char* p = name; *p; ++p) h = (h ^ uint8_t(*p)) * 16777619u, any = true;
        h = (h ^ 1u) * 16777619u;
    }
    return any ? h : 0u;
}
float outfitTick(int who, Kept& k, bool& isNew) {  // how tight, 0-1
    static uint32_t seen[2] = {}, now[2] = {};
    static double since = 0, next = 0, newAt[2] = {-1e9, -1e9};
    static float tight[2] = {};
    const int i = moodWho(who);
    isNew = g_now - newAt[i] < 900.0;
    if (g_now < next) return tight[i];
    next = g_now + 1.0;
    const uint32_t h = outfitNow();
    const float kg = life::kgOf(who);
    if (kg <= 0) return tight[i] = 0.f;
    if (!h) return tight[i];
    if (h != now[i]) { now[i] = h, since = g_now; if (!cfit::g_gapOn.empty()) cfit::g_gapOn.clear(), ++cfit::g_version; }
    if (g_now - since < 4.0) return tight[i];  // (the game dresses them piece by piece; trying on in a shop)
    auto& all = g_outfits[i];
    auto it = all.find(h);
    if (it == all.end()) {
        const bool first = all.empty();
        if (all.size() >= 200) all.erase(all.begin());
        it = all.emplace(h, kg).first;
        if (!first && g_now - newAt[i] > 300.0) newAt[i] = g_now, Mood::add(k, 8.f, SRC_LOOKS), logf("mood: a new outfit: now %.0f", k.mood);
    } else if (kg < it->second) it->second = kg;  // (smaller now: it fits again from here)
    if (h != seen[i]) {
        // (0.73.1) what was taken off is mended while it's off: a torn seam sewn, a lost button back on. Worn again, it is whole (and as tight as ever)
        {   // (0.73.1) out of a tight outfit into a roomier one: relief
            const auto was = all.find(seen[i]);
            if (seen[i] && was != all.end() && g_snug > 0 && tightOf(kg, was->second) > 0.4f && tightOf(kg, it->second) < 0.25f)
                Mood::add(k, 5.f * Mood::liftBy(k), SRC_LOOKS), logf("mood: out of a tight outfit into a roomier one: a relief (mood %.0f)", k.mood);
        }
        if (const uint32_t off = seen[i]; off && (g_burstFits[i].erase(off) | g_poppedFits[i].erase(off))) {
            saveMood(), logf("mood: the outfit taken off is mended: whole again when worn next");
            if (on(NOTICES)) newsf(news::TOAST, "Living Large: changed clothes. The torn outfit will be mended for next time");
        }
        seen[i] = h;
        if (g_snug > 0 && tightOf(kg, it->second) > 0.4f) {
            tips::due(tips::TIGHT);  // (0.73.5)
            if (on(NOTICES)) newsf(news::TOAST, "Living Large: this outfit has become tight: %.0f %s more than when it was new", wtv(kg - it->second), wtu());
        }
    }
    tight[i] = g_snug > 0 ? tightOf(kg, it->second) : 0.f;
    if (tight[i] < 0.2f && g_burstFits[i].erase(h)) logf("mood: this outfit fits again: it may burst once more");
    return tight[i];
}
void looser(int who) {  // a button gone: some room again
    auto& all = g_outfits[moodWho(who)];
    if (auto it = all.find(outfitNow()); it != all.end()) it->second += 6.f;
}
void gape() {  // .. and what it held together stands open at the belly until other clothes are put on (0.38.0)
    const std::string top = cfit::wornName(0), low = cfit::wornName(1), g = cfit::garmentOf(top.empty() || (!low.empty() && rnd01() < 0.4f) ? low : top);
    if (g.empty()) return;
    cfit::g_gapOn = g, ++cfit::g_version;
    logf("mood: %s stands open at the belly now", g.c_str());
}

#include "seams.inc"

// ---- where the weight goes: for the body's controls (living_large.cpp), once a second --------------------------------------------------
void figureTick() {
    for (int w : {JASON, LUCIA}) {
        const int i = moodWho(w), kind = std::max(0, std::min(4, g_fig[i]));
        const float by = std::round(figureBy(life::kgOf(w), g_figFrom[i], g_figPct) * 50.f) / 50.f;
        for (const Share& s : kFigure)
            if (w != JASON || strcmp(s.key, "breast_size")) setFigure(w, s.key, by * s.by[kind]);
    }
}
void onFigure(void* u, int32_t v) {
    const int w = int(reinterpret_cast<intptr_t>(u)), i = moodWho(w);
    v = std::max(0, std::min(4, v));
    if (v == g_fig[i]) return;
    g_fig[i] = v, g_figFrom[i] = v ? life::kgOf(w) : -1.f;
    if (v && g_figFrom[i] <= 0) g_fig[i] = 0, notifyf("Living Large: the weight isn't known yet: switch Calories and Weight on and try again");
    logf("figure: %s's weight goes to %d from %.1f kg on", whoName(w), g_fig[i], g_figFrom[i]);
    saveMood();
}

// Every update, before the breath's sums. Fills g_mood's numbers.
std::string craving(const Kept& k) { return g_mood.craveFor || !k.fav ? food::tasteName(g_mood.craveFor) : foodName(k.fav); }  // what they want now
void moodTick(const Ped& me, int who, int s, float dt, const Vector3& here, bool foot, bool special, bool swim, bool runs, float speed) {
    const int i = moodWho(who);
    Kept& k = g_kept[i];
    Mood& m = g_mood;
    static int was = -1;
    if (was != who) was = who, m = Mood{};
    static double look = 0;
    const bool looks = g_now >= look;
    if (looks) look = g_now + 0.5;
    if (looks && TASK::IS_PED_RUNNING_TASK_ITEM_INTERACTION(me, FALSE)) {  // what is in their hands, for the favourite food
        const uint32_t item = uint32_t(TASK::GET_ITEM_INTERACTION_ITEM_ID(me, TRUE));
        if (item) g_lastItem = item, g_lastItemAt = g_now, food::inHand(item, g_now), shop::taken(item, g_now, atHome());
    }
    const bool comfy = foot && g_move.seated;
    bool isNew = false;
    Feels n;
    n.t = g_now, n.dt = dt, n.part = partOf(s), n.deb = on(MOVE) ? g_run.deb : 0.f;
    n.hour = std::max(0, std::min(23, int(CLOCK::GET_CLOCK_HOURS())));
    n.counts = life::weighs(), n.full = life::fullness(who), n.breath = g_run.breath, n.sore = g_tired[i].sore, n.tight = g_tight = outfitTick(who, k, isNew);
    n.burst = g_burstFits[i].count(outfitNow()) != 0;
    n.runs = runs, n.winded = winded(), n.comfy = comfy && g_comfort > 0, n.foot = foot && !swim, n.special = special;
    n.craveMore = perk::craveBy(i);
    n.home = atHome(), n.sweat = std::max(g_run.sweat, g_soak[i]), k.att = g_att[i];  // (0.72.0: soaked clothes count as sweat)
    auto die = [] { return rnd01() * 0.9999f + rnd01() * 0.0001f; };  // (finer than rand's steps: chances of an update are small)
    const float r[4] = {die(), die(), die(), die()};
    bool jolt = false, fast = false;
    {   // what may burst them: sitting down, a heave, setting off at a sprint, coming down from a jump (0.38.0)
        static bool ran = false;
        static double landed = 0;
        fast = runs && speed > 3.5f;
        if (g_move.sat || g_move.sound || (fast && !ran) || g_run.landedAt > landed) m.popAsk = true, jolt = true;
        ran = fast, landed = std::max(landed, g_run.landedAt);
    }
    m.step(n, k, r);
    seamTick(me, here, who, dt, n, k, jolt, g_move.sat, fast), soakTick(me, who, dt, n, k, swim);  // (0.72.0)
    if (g_thirst > 0) m.breathBack *= 1.f - 0.12f * g_thirst * Mood::by(g_soakBy);  // (a long soak without a drink)
    pleasantTick(m, k, n, dt), usualTick(who, k);  // (0.73.0)
    if (n.comfy) g_tired[i].sore = std::max(std::min(g_tired[i].sore, soreFloor(g_tired[i])), g_tired[i].sore - 0.08f * Mood::by(g_comfort) * (1.f - 0.4f * g_seatTightNow) * dt);  // (0.72.0: tight clothes pinch on a seat)
    if (m.knock > 0) shake(0, 0.2f, -1.f, m.knock);
    if (m.growl) hear(GROWL), logf("mood: the stomach growls (%.0f%% full)", n.full * 100.f);
    if (n.counts) burpTick(who, n.full, !special && !swim);
    if (m.sigh) { m.sigh = false; if (n.part > 0) hear(SIGH); }
    if (m.pop) {
        static int kind = 0;
        hear(++kind % 2 ? POP : RIP), looser(who), gape();
        g_burstFits[i].insert(outfitNow()), saveMood();
        logf("mood: %s: once for this outfit", kind % 2 ? "a button pops off" : "a seam rips"), acted("Seam Strain"), tips::due(tips::RIP);
        snicker(me, here, Ped{}, 0.8f, 1.0);
    }
    // (0.73.52) the seat's creak as they sit down (0.38.0) is Furniture Complains' now, with its slider (world.inc)
    if (m.tripped) acted("Stumbles");
    if (m.dizzy) acted("Health Over Time");
    if (n.comfy && g_comfort > 0) actedFor("Comfort Spots", dt);
    if (g_moodBy > 0 && std::fabs(m.rate - 1.f) > 0.005f) actedFor("Mood Shows", dt);
    if (m.tripped) { if (g_rumble > 0) PAD::SET_CONTROL_SHAKE(0, 220, 170); logf("mood: a stumble (breath %.0f%% used)", n.breath); }
    if (m.dizzy) g_run.strainUntil = std::max(g_run.strainUntil, g_now + 3.0);
    if (m.say) {
        const bool crave = !strcmp(m.say, "@crave"), still = !strcmp(m.say, "@still");
        const std::string want = craving(k);
        if (crave) tips::due(tips::CRAVE);  // (0.73.5)
        if (on(NOTICES)) {
            if (crave) newsf(news::TOAST, "Living Large: a craving for %s", want.c_str());
            else if (still) newsf(news::TOAST, "Living Large: still can't stop thinking about %s", want.c_str());
            else newsf(news::TOAST, "Living Large: %s", m.say);
        }
        if (crave) acted("Cravings");
        logf("mood: %s%s (mood %.0f)", crave ? "a craving for " : still ? "still wants " : m.say, crave || still ? want.c_str() : "", k.mood);
    }
    if (g_move.knockUp > 0) hear(HICCUP), cfit::g_hicAt.store(int64_t((cfit::clockNow() + 0.02) * 1e6), std::memory_order_relaxed);  // (the hiccups are move.inc's; the head and jaw go with it, 0.50.3)
    drawSaid();
    if (looks) {
        if (k.mood < 35.f) tips::due(tips::MOOD);  // (0.73.5)
        const bool calm = foot && !special && !swim && g_now >= g_run.fightUntil && !PLAYER::IS_PLAYER_FREE_AIMING(PLAYER::GET_PLAYER_INDEX()) && wantedNow(me) == 0;
        if (calm) aside(me, s, here, speed);
        if (calm && speed < 6.f) meet(me, s, here, winded() || n.breath > 85.f ? WINDED_ : g_now - g_lastItemAt < 1.0 && eating(me) ? EATING_ : comfy ? SITTING_ : runs ? RUNNING_ : ANYTIME, isNew, k, n.hour, n.counts ? n.full : 0.f, n.home);
        static double nextMsg = 0;  // messages, now and then
        if (nextMsg <= 0) nextMsg = g_now + 500.0 + 700.0 * rnd01();
        if (g_messages > 0 && g_now >= nextMsg && n.part > 0 && calm) {
            nextMsg = g_now + (900.0 + 900.0 * rnd01()) / std::max(0.2f, g_messages / 100.f);
            const bool good = rnd01() < 0.3f + 0.4f * k.mood / 100.f;
            static int lastGood = -1, lastBad = -1;  // (0.72.1) by the hour and a new outfit
            acted("Messages");
            newsf(news::TOAST | news::OWN, "%s", good ? pickMsg(kMessagesGood, n.hour, isNew, lastGood) : pickMsg(kMessagesBad, n.hour, isNew, lastBad)), Mood::add(k, (good ? 3.f * Mood::liftBy(k) : -3.f * Mood::hurtBy(k, g_now)), SRC_PEOPLE);
        }
        static double nextSave = 0;
        if (nextSave <= 0) nextSave = g_now + 60.0;
        if (g_now >= nextSave) nextSave = g_now + 60.0, saveMood();
    }
}

