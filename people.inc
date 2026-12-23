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
void saveMood() {
    std::ofstream f(wpath(moodPath()), std::ios::trunc);
    if (!f) return;
    f << "# Living Large: how each character feels, the weight each outfit was first worn at, favourite foods. Written by the mod.\n";
    auto put = [&](const std::string& p, const Kept& k) {
        f << p << "mood=" << k.mood << "\n" << p << "day=" << k.day << "\n" << p << "strain=" << k.strain << "\n" << p << "deficit=" << k.deficit << "\n" << p << "favourite=" << k.fav << "\n"
          << p << "bad_night=" << int(k.badNight) << "\n" << p << "sleep=" << k.sleep << "\n";
    };
    for (int w = 0; w < 2; ++w) {
        const std::string key = whoKey(w == 0 ? JASON : LUCIA);
        put("current." + key + ".", g_kept[w]);
        f << key << ".figure=" << g_fig[w] << "\n" << key << ".figure_from=" << g_figFrom[w] << "\n";
        for (const auto& o : g_outfits[w]) f << key << ".outfit." << o.first << "=" << o.second << "\n";
        for (const uint32_t b : g_burstFits[w]) f << key << ".burst." << b << "=1\n";
        for (const auto& r : g_rides[w]) f << key << ".ride." << r.first << "=" << r.second << "\n";
        for (const auto& d : g_foods) if (d.second.times[w]) f << key << ".ate." << d.first << "=" << d.second.times[w] << "\n";
        for (const auto& s : g_keptSlots) put("slot" + std::to_string(s.first) + "." + key + ".", s.second[size_t(w)]);
    }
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
        if (auto it = kv.find(p + "favourite"); it != kv.end()) k.fav = uint32_t(strtoul(it->second.c_str(), nullptr, 10));
        return k;
    };
    g_keptSlots.clear();
    for (const auto& e : kv)
        if (e.first.compare(0, 4, "slot") == 0) g_keptSlots[atoi(e.first.c_str() + 4)];
    for (int w = 0; w < 2; ++w) {
        const std::string key = whoKey(w == 0 ? JASON : LUCIA), outfit = key + ".outfit.";
        g_kept[w] = get("current." + key + ".");
        for (auto& s : g_keptSlots) s.second[size_t(w)] = get("slot" + std::to_string(s.first) + "." + key + ".");
        g_fig[w] = int(num(key + ".figure", 0, 0, 4)), g_figFrom[w] = num(key + ".figure_from", -1, -1, 1000);
        g_outfits[w].clear(), g_rides[w].clear(), g_burstFits[w].clear();
        const std::string ride = key + ".ride.", ate = key + ".ate.", burst = key + ".burst.";
        if (w == 0) g_foods.clear();
        for (const auto& e : kv) {
            const int n = std::max(0, std::min(100000, atoi(e.second.c_str())));
            if (e.first.compare(0, burst.size(), burst) == 0 && g_burstFits[w].size() < 200) g_burstFits[w].insert(uint32_t(strtoul(e.first.c_str() + burst.size(), nullptr, 10)));
            else if (e.first.compare(0, ride.size(), ride) == 0 && g_rides[w].size() < 150) g_rides[w][strtoull(e.first.c_str() + ride.size(), nullptr, 10)] = n;
            else if (e.first.compare(0, ate.size(), ate) == 0) g_foods[uint32_t(strtoul(e.first.c_str() + ate.size(), nullptr, 10))].times[w] = n;
            else if (w == 0 && e.first.compare(0, 5, "food.") == 0) { const float v = strtof(e.second.c_str(), nullptr); g_foods[uint32_t(strtoul(e.first.c_str() + 5, nullptr, 10))].kcal = std::isfinite(v) ? v : 0.f; }
            else if (w == 0 && e.first.compare(0, 5, "name.") == 0) g_foods[uint32_t(strtoul(e.first.c_str() + 5, nullptr, 10))].name = e.second.substr(0, 40);
        }
        for (const auto& e : kv)
            if (e.first.compare(0, outfit.size(), outfit) == 0 && g_outfits[w].size() < 200) {
                const float v = strtof(e.second.c_str(), nullptr);
                if (std::isfinite(v) && v > 0) g_outfits[w][uint32_t(strtoul(e.first.c_str() + outfit.size(), nullptr, 10))] = v;
            }
    }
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
    static const char* const kName[NOISES] = {"sound_growl.wav", "sound_hiccup.wav", "sound_sigh.wav", "sound_button.wav", "sound_creak.wav", "sound_rip.wav", "sound_crack.wav", "sound_peel.wav", "sound_burp.wav"};
    static int made[NOISES] = {-1, -1, -1, -1, -1, -1, -1, -1, -1};
    std::wstring path = wpath(g_dir + kName[what]);
    static const char* const kReal[NOISES] = {"growl", "hiccup", "sigh", "button", "creak", "rip", "crack", "peel", "burp"};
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
    if (g_burps) burpNow(), logf("mood: a burp (%.0f%% full)", full * 100.f);
}

// ---- a line somebody says: over their head while they are in view, else low in the middle -------------------------------------
struct Said { const char* text = nullptr; Ped by; double from = 0, until = -1; uint32_t colour = 0xFFFFFF; };
Said g_line[2];  // the second: whoever laughs along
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
void drawSaid() { drawSaid(g_line[0], 0.86f), drawSaid(g_line[1], 0.825f); }
void sayOver(int i, const Ped& by, const char* text, uint32_t colour, double wait, double secs) {
    Said& l = g_line[i & 1];
    l.text = text, l.by = by, l.from = g_now + wait, l.until = g_now + wait + secs, l.colour = colour;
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
void snicker(const Ped& me, const Vector3& here, const Ped& not_, float chance, double wait) {
    static int last = -1;
    if (g_jokes <= 0 || rnd01() > chance * Mood::by(g_jokes)) return;
    if (g_now < g_run.fightUntil || PLAYER::GET_PLAYER_WANTED_LEVEL(me) > 0) return;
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
    int i = int(rnd01() * 0.999f * float(std::size(kSnickers)));
    if (i == last) i = (i + 1) % int(std::size(kSnickers));
    last = i;
    sayOver(1, who, kSnickers[i], 0xFFD0A0, wait, 2.6);
    if (idles(who)) TASK::TASK_TURN_PED_TO_FACE_ENTITY(who, me, 3000, -1.f, -1.f, -1.f);
    Mood::add(keptNow(), -1.5f * Mood::hurtBy(keptNow(), g_now), SRC_PEOPLE);
    static int told = 0;
    if (told++ < 20) logf("people: somebody at %.1f m laughs along", best);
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
        Mood::add(keptNow(), -1.f * Mood::hurtBy(keptNow(), g_now), SRC_PEOPLE);
        next = g_now + 45.0 / std::max(0.2f, Mood::by(g_aside));
        static int told = 0;
        if (told++ < 20) logf("people: one at %.1f m steps aside", best);
        return;
    }
}
double g_speakNow = -1;  // Try It: the next one who can, says something
void meet(const Ped& me, int s, const Vector3& here, When when, bool newOutfit, Kept& k) {  // twice a second, when all is calm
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
    const float shrug = (1.f - 0.6f * Mood::to01((k.mood - 60.f) / 40.f)) * Mood::hurtBy(k, g_now);  // confident: it hardly matters (0.67.0: and how they feel about their size, and the night)
    auto say = [&](const char* text, uint32_t colour) { sayOver(0, who, text, colour, 0.0, 4.0); };
    if (tone == JOKE) {
        const int i = pickLine(kJokes, when, lastJoke, rnd01());
        if (i < 0) return;
        lastJoke = i, say(kJokes[i].text, 0xFFB080), Mood::add(k, -5.f * shrug, SRC_PEOPLE);
        snicker(me, here, who, 0.5f, 1.4);
    } else if (tone == KIND) {
        const int i = pickLine(kKind, when, lastKind, rnd01());
        if (i < 0) return;
        lastKind = i, say(kKind[i].text, 0xB0E8FF), Mood::add(k, 6.f * Mood::liftBy(k), SRC_PEOPLE);
    } else Mood::add(k, -1.5f * shrug, SRC_PEOPLE);
    g_seen.by = who, g_seen.until = g_now + (tone == STARE ? 3.0 : 4.0), g_seen.mean = tone != KIND;
    const bool idle = idles(who);
    if (idle && g_stares > 0) TASK::TASK_TURN_PED_TO_FACE_ENTITY(who, me, 3000, -1.f, -1.f, -1.f);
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
            notifyf("Living Large: %s has had this three times now: the new favourite food (Food page)", whoName(w));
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
    if (comfortBy != 1.f && by > 0) Mood::add(k, by * (comfortBy - 1.f), SRC_FOOD), by *= comfortBy, logf("perks: comfort food, the lift times %.1f", comfortBy);
    if (const char* p = perk::ate(i, what ? what->taste : 0, kc, life::fullness(w), winded(), g_now)) { logf("perks: %s", p); if (on(NOTICES)) notifyf("Living Large: %s", p); }
    if (craved && g_mood.hit && on(NOTICES)) notifyf("Living Large: exactly what %s wanted", whoName(w));
    static int told = 0;
    if (told++ < 60) logf("mood: ate %.0f kcal of %s%s%s: %+.0f, now %.0f", kc, seen ? foodName(g_lastItem).c_str() : "something", fav ? ", the favourite" : "", craved && g_mood.hit ? ", what they craved" : "", by, k.mood);
}
void dayOver(int w, float eaten, float used, float effort, int stage) {
    Kept& k = g_kept[moodWho(w)];
    const float was = k.strain;
    Mood::dayOver(k, eaten, used, effort / 60.f, partOf(stage), rnd01(), rnd01());
    if (g_health > 0 && on(NOTICES) && ((was < 40.f && k.strain >= 40.f) || (was < 70.f && k.strain >= 70.f)))
        notifyf("Living Large: %s: the heavy days add up (strain %.0f of 100). Effort brings it down", whoName(w), k.strain);
    logf("mood: %s's day over: strain %.0f -> %.0f, the next day %+.0f", whoName(w), was, k.strain, k.day);
}
double g_sleptAt = -1e9;
// (0.67.0) How well: 0-100 from the hours, snoring (the heavier, the likelier), a full stomach, the mood and strain at bedtime, sore
// feet, and home or not. Good: breath back faster, a little more from training, a better mood. Bad: slower before noon, breath
// short, cravings more often, stumbles, jokes sting more. Both wear off over the day (Mood::rested).
void slept(int w, int hours) {  // the clock went on by some hours at once
    Kept& k = g_kept[moodWho(w)];
    const float part = partOf(stageOf(w)), by = Mood::by(g_sleepBy), full = life::weighs() ? life::fullness(w) : 0.f;
    struct Why { float v; const char* text; } why[7] = {
        {hours < 6 ? -8.f * float(6 - hours) : hours >= 7 && hours <= 10 ? 6.f : hours > 11 ? -6.f : 0.f, hours < 6 ? "too few hours" : hours > 11 ? "slept too long, groggy" : "a full night"},
        {-(rnd01() < 0.25f + 0.65f * part ? 12.f + 18.f * part : 0.f) * by, "snoring, awake every hour"},
        {full > 0.85f ? -14.f * by : full > 0.7f ? -7.f * by : full < 0.05f && life::weighs() ? -6.f * by : 0.f, full > 0.7f ? "a heavy meal before bed" : "went to bed hungry"},
        {k.mood < 40.f ? -(40.f - k.mood) * 0.45f * by : k.mood > 65.f ? 5.f : 0.f, k.mood < 40.f ? "a low mood kept them up" : "went to bed content"},
        {-0.15f * k.strain * by, "strain: the heart and the back"},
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
    Mood::add(k, (k.sleep - 55.f) / 4.f * std::min(1.f, by), SRC_REST);
    const char* word = k.sleep >= 80 ? "slept wonderfully" : k.sleep >= 60 ? "slept well" : k.sleep >= 40 ? "slept so-so" : k.sleep >= 20 ? "slept badly" : "barely slept";
    if (on(NOTICES) && g_sleepBy > 0)
        notifyf("Living Large: %s %s (%.0f of 100): %s", whoName(w), word, k.sleep, k.sleep >= 60 ? best->text : worst->v < 0 ? worst->text : "a restless night");
    logf("mood: %s slept %d hours: %.0f of 100 (hours %+.0f, snoring %+.0f, stomach %+.0f, mood %+.0f, strain %+.0f, sore %+.0f, bed %+.0f)", whoName(w), hours, k.sleep,
         why[0].v, why[1].v, why[2].v, why[3].v, why[4].v, why[5].v, why[6].v);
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
        seen[i] = h;
        if (g_snug > 0 && tightOf(kg, it->second) > 0.4f && on(NOTICES)) notifyf("Living Large: this outfit has become tight: %.0f kg more than when it was new", kg - it->second);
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
    n.home = atHome(), n.sweat = g_run.sweat, k.att = g_att[i];
    auto die = [] { return rnd01() * 0.9999f + rnd01() * 0.0001f; };  // (finer than rand's steps: chances of an update are small)
    const float r[4] = {die(), die(), die(), die()};
    {   // what may burst them: sitting down, a heave, setting off at a sprint, coming down from a jump (0.38.0)
        static bool ran = false;
        static double landed = 0;
        const bool fast = runs && speed > 3.5f;
        if (g_move.sat || g_move.sound || (fast && !ran) || g_run.landedAt > landed) m.popAsk = true;
        ran = fast, landed = std::max(landed, g_run.landedAt);
    }
    m.step(n, k, r);
    if (n.comfy) g_tired[i].sore = std::max(std::min(g_tired[i].sore, 0.35f * g_tired[i].deep), g_tired[i].sore - 0.08f * Mood::by(g_comfort) * dt);
    if (m.knock > 0) shake(0, 0.2f, -1.f, m.knock);
    if (m.growl) hear(GROWL), logf("mood: the stomach growls (%.0f%% full)", n.full * 100.f);
    if (n.counts) burpTick(who, n.full, !special && !swim);
    if (m.sigh) { m.sigh = false; if (n.part > 0) hear(SIGH); }
    if (m.pop) {
        static int kind = 0;
        hear(++kind % 2 ? POP : RIP), looser(who), gape();
        g_burstFits[i].insert(outfitNow()), saveMood();
        logf("mood: %s: once for this outfit", kind % 2 ? "a button pops off" : "a seam rips");
        snicker(me, here, Ped{}, 0.8f, 1.0);
    }
    if (g_move.sat && foot && n.part >= 0.3f && !quietSeat()) {  // the seat complains (0.38.0)
        hear(CREAK);
        if (rnd01() < 0.3f * n.part) snicker(me, here, Ped{}, 0.6f, 1.2);
    }
    if (m.tripped) { if (g_rumble > 0) PAD::SET_CONTROL_SHAKE(0, 220, 170); logf("mood: a stumble (breath %.0f%% used)", n.breath); }
    if (m.dizzy) g_run.strainUntil = std::max(g_run.strainUntil, g_now + 3.0);
    if (m.say) {
        const bool crave = !strcmp(m.say, "@crave"), still = !strcmp(m.say, "@still");
        const std::string want = craving(k);
        if (on(NOTICES)) {
            if (crave) notifyf("Living Large: a craving for %s", want.c_str());
            else if (still) notifyf("Living Large: still can't stop thinking about %s", want.c_str());
            else notifyf("Living Large: %s", m.say);
        }
        logf("mood: %s%s (mood %.0f)", crave ? "a craving for " : still ? "still wants " : m.say, crave || still ? want.c_str() : "", k.mood);
    }
    if (g_move.knockUp > 0) hear(HICCUP), cfit::g_hicAt.store(int64_t((cfit::clockNow() + 0.02) * 1e6), std::memory_order_relaxed);  // (the hiccups are move.inc's; the head and jaw go with it, 0.50.3)
    drawSaid();
    if (looks) {
        const bool calm = foot && !special && !swim && g_now >= g_run.fightUntil && !PLAYER::IS_PLAYER_FREE_AIMING(PLAYER::GET_PLAYER_INDEX()) && PLAYER::GET_PLAYER_WANTED_LEVEL(me) == 0;
        if (calm) aside(me, s, here, speed);
        if (calm && speed < 6.f) meet(me, s, here, winded() || n.breath > 85.f ? WINDED_ : g_now - g_lastItemAt < 1.0 && eating(me) ? EATING_ : comfy ? SITTING_ : runs ? RUNNING_ : ANYTIME, isNew, k);
        static double nextMsg = 0;  // messages, now and then
        if (nextMsg <= 0) nextMsg = g_now + 500.0 + 700.0 * rnd01();
        if (g_messages > 0 && g_now >= nextMsg && n.part > 0 && calm) {
            nextMsg = g_now + (900.0 + 900.0 * rnd01()) / std::max(0.2f, g_messages / 100.f);
            const bool good = rnd01() < 0.3f + 0.4f * k.mood / 100.f;
            notifyf("%s", good ? kMessagesGood[rand() % std::size(kMessagesGood)] : kMessagesBad[rand() % std::size(kMessagesBad)]), Mood::add(k, (good ? 3.f * Mood::liftBy(k) : -3.f * Mood::hurtBy(k, g_now)), SRC_PEOPLE);
        }
        static double nextSave = 0;
        if (nextSave <= 0) nextSave = g_now + 60.0;
        if (g_now >= nextSave) nextSave = g_now + 60.0, saveMood();
    }
}

