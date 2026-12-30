// Living Large Lifestyle (namespace life), included into living_large.cpp after effects.inc.
//
//   conditioning  fitness 0-100 per character, kept per save slot: effort (sprinting, running, swimming, climbing, cycling)
//                 builds it, a little less the fitter you are, up to conditioning.most_a_day points a day; a day played with
//                 almost no effort takes conditioning.idle_loss off. It eases the debuffs and adds to the buffs (effects.inc).
//   metabolism    the day's activity burn. When the game's fitness script makes its nightly gain (holdReport in
//                 living_large.cpp), a burn of metabolism.cancel_gain or more cancels it: the level is put back as for High.
//                 At the end of the day, a burn of metabolism.lose_stage or more takes off one added stage (above the game's
//                 High). Eating can't be seen by the mod: the game's own rule decides the gains, the burn only offsets them.
//   journal       one line per in-game day: journal.csv (slot, day, who, stage, distance, sprint, swim, effort, burn,
//                 conditioning); the last days on the Journal page.
//   goals         one at a time: reach a stage, a distance or sprint time today, a conditioning.
//   scooter       Tools > Mobility Scooter: the game's mobilityscooter, spawned through Kerosene (ABI 1.2), you in it.
//
// The day ends when the game's clock goes past midnight (or a sleep jumps it back); a load doesn't count as a day.

namespace life {

struct Today {
    float effort = 0, points = 0, burn = 0, burnYesterday = 0, metres = 0, sprint = 0, swim = 0, eaten = 0, used = 0;  // eaten, used: kilocalories
    float kgStart = -1;  // (0.73.52) the weight as the day began, or as this save was loaded: the day's change is from it
    bool played = false;
};
float g_cond[2] = {-1, -1};  // -1: not known yet: taken from the game's muscle level
Today g_today[2];
struct Work {
    double lastMove = -1e9, afterUntil = -1, hungryUntil = -1;
    float secs = 0, kcal = 0, afterRate = 0;
    int streak = 0, lastDay = -1, today = 0, todayDay = -1;
};
Work g_work[2];
bool g_workOn = true, g_mirrorHome = true;
constexpr float kWorkSecs = 300.f, kBreak = 60.f, kAfter = 1800.f;
int g_mirrorDay[2] = {-1, -1};  // (fitness.inc)
std::atomic<float> g_burnNight[2];  // read by the nightly hook on the script thread
int g_day = 1;
int g_lastHour = -1;
double g_quietUntil = 0;  // after a load the clock jumps: not a day
bool g_track = true, g_metab = true;
bool g_lifeDirty = false;
double g_saveAt = 0;
struct SlotLife { float cond[2] = {-1, -1}, kg[2] = {-1, -1}, stomach[2] = {}; int grown[2] = {}, times[2] = {}, was[2] = {}; int day = 1;
    float energy[2] = {-1, -1}; };  // (0.73.50) the kilocalories in the stomach (-1: a slot from before, energyGuess)
std::map<int, SlotLife> g_slots;
struct Day { int slot = -1, day = 0, who = 0, stage = -1; float metres = 0, sprint = 0, swim = 0, effort = 0, burn = 0, cond = 0, kg = 0, eaten = 0, used = 0, mood = -1; int workouts = 0, play = 1; };  // (kg to workouts: 0.62.0; play: 0.73.55, the playthrough)
std::vector<Day> g_journal;

void measureRows(void* c, KeroMenu page);
float cond(int who);
float workHunger(int w);
float restBy(int w);
#include "weight.inc"

std::string lifePath() { return g_dir + "lifestyle.ini"; }
#include "measure.inc"
std::string journalPath() { return g_dir + "journal.csv"; }

float cond(int who) {
    const int w = who == JASON ? JASON : LUCIA;
    if (g_cond[w] < 0) {  // first time: the game's own muscle level as a start (0, 20, 40, 60)
        g_cond[w] = std::min(4, std::max(0, g_st[w].muscle)) * 20.f;
        g_lifeDirty = true;
    }
    return g_cond[w];
}

void saveLife() {
    std::ofstream f(wpath(lifePath()), std::ios::trunc);
    if (!f) return;
    f << "# Living Large Lifestyle: conditioning (0-100) and the in-game day, now and per save slot (SARC number), and today's tallies.\n";
    f << "current.day=" << g_day << "\n";
    for (int w = 0; w < 2; ++w) {
        const Today& t = g_today[w];
        const std::string p = std::string("current.") + whoKey(w);
        f << p << ".cond=" << g_cond[w] << "\n" << p << ".effort=" << t.effort << "\n" << p << ".points=" << t.points << "\n"
          << p << ".burn=" << t.burn << "\n" << p << ".burn_yesterday=" << t.burnYesterday << "\n" << p << ".metres=" << t.metres << "\n" << p << ".sore=" << fx::g_tired[w].sore << "\n" << p << ".chafe=" << fx::g_tired[w].chafe << "\n" << p << ".deep=" << fx::g_tired[w].deep << "\n"
          << p << ".sprint=" << t.sprint << "\n" << p << ".swim=" << t.swim << "\n" << p << ".eaten=" << t.eaten << "\n" << p << ".used=" << t.used << "\n" << p << ".kg=" << g_bodyOf[w].kg << "\n" << p << ".kg_start=" << t.kgStart << "\n" << p << ".stomach=" << g_bodyOf[w].stomach << "\n" << p << ".energy=" << g_bodyOf[w].energy << "\n"
          << p << ".stretched=" << g_bodyOf[w].grown << "\n" << p << ".stuffed=" << g_bodyOf[w].times << "\n" << p << ".stuffed_now=" << int(g_bodyOf[w].was) << "\n"
          << p << ".played=" << (t.played ? 1 : 0) << "\n" << p << ".streak=" << g_work[w].streak << "\n" << p << ".streak_day=" << g_work[w].lastDay << "\n"
          << p << ".workouts=" << g_work[w].today << "\n" << p << ".workouts_day=" << g_work[w].todayDay << "\n" << p << ".mirror_day=" << g_mirrorDay[w] << "\n";
    }
    for (auto& e : g_slots) {
        f << e.first << ".day=" << e.second.day << "\n";
        for (int w = 0; w < 2; ++w) f << e.first << "." << whoKey(w) << ".cond=" << e.second.cond[w] << "\n" << e.first << "." << whoKey(w) << ".kg=" << e.second.kg[w] << "\n"
                                          << e.first << "." << whoKey(w) << ".stomach=" << e.second.stomach[w] << "\n" << e.first << "." << whoKey(w) << ".energy=" << e.second.energy[w] << "\n"
                                          << e.first << "." << whoKey(w) << ".stretched=" << e.second.grown[w] << "\n" << e.first << "." << whoKey(w) << ".stuffed=" << e.second.times[w] << "\n" << e.first << "." << whoKey(w) << ".stuffed_now=" << e.second.was[w] << "\n";
    }
    g_lifeDirty = false;
}

void loadJournal() {
    loadTapes();
    g_journal.clear();
    std::ifstream f(wpath(journalPath()));
    std::string line;
    while (std::getline(f, line)) {
        Day d;
        char who[16] = "";
        const int got = sscanf(line.c_str(), "%d,%d,%15[^,],%d,%f,%f,%f,%f,%f,%f,%f,%f,%f,%f,%d,%d", &d.slot, &d.day, who, &d.stage, &d.metres, &d.sprint, &d.swim, &d.effort, &d.burn,
                               &d.cond, &d.kg, &d.eaten, &d.used, &d.mood, &d.workouts, &d.play);
        if (got != 10 && got != 15 && got != 16) continue;  // (the header; lines before 0.62.0 have 10, before 0.73.55 15: playthrough 1)
        if (got < 16 || d.play < 1) d.play = 1;
        d.who = strcmp(who, "jason") == 0 ? JASON : LUCIA;
        g_journal.push_back(d);
    }
    if (g_journal.size() > 2000) g_journal.erase(g_journal.begin(), g_journal.end() - 2000);
}
void appendJournal(const Day& d) {
    const bool fresh = GetFileAttributesW(wpath(journalPath()).c_str()) == INVALID_FILE_ATTRIBUTES;
    std::ofstream f(wpath(journalPath()), std::ios::app);
    if (!f) return;
    if (fresh) f << "slot,day,who,stage,distance_m,sprint_s,swim_s,effort_s,burn,conditioning,weight_kg,eaten_kcal,used_kcal,mood,workouts,playthrough\n";
    char b[280];
    snprintf(b, sizeof b, "%d,%d,%s,%d,%.0f,%.0f,%.0f,%.0f,%.0f,%.1f,%.1f,%.0f,%.0f,%.0f,%d,%d\n", d.slot, d.day, whoKey(d.who), d.stage, d.metres, d.sprint, d.swim, d.effort, d.burn, d.cond,
             d.kg, d.eaten, d.used, d.mood, d.workouts, d.play);
    f << b;
    g_journal.push_back(d);
}

void loadLife() {
    auto kv = readIni(lifePath());
    auto num = [&](const std::string& k, float def) { return kv.count(k) ? float(atof(kv[k].c_str())) : def; };
    g_day = std::max(1, int(num("current.day", 1)));
    for (int w = 0; w < 2; ++w) {
        Today& t = g_today[w];
        const std::string p = std::string("current.") + whoKey(w);
        g_cond[w] = std::min(100.f, num(p + ".cond", -1));
        t.effort = num(p + ".effort", 0), t.points = num(p + ".points", 0), t.burn = num(p + ".burn", 0), t.burnYesterday = num(p + ".burn_yesterday", 0);
        t.eaten = num(p + ".eaten", 0), t.used = num(p + ".used", 0), g_bodyOf[w].kg = num(p + ".kg", -1), g_bodyOf[w].stomach = std::max(0.f, num(p + ".stomach", 0)), g_bodyOf[w].energy = num(p + ".energy", -1);
        if (g_bodyOf[w].energy < 0) g_bodyOf[w].energy = energyGuess(g_bodyOf[w].stomach);  // (0.73.50: was the room itself)
        g_bodyOf[w].grown = std::max(0, std::min(10, int(num(p + ".stretched", 0)))), g_bodyOf[w].times = std::max(0, std::min(20, int(num(p + ".stuffed", 0)))), g_bodyOf[w].was = num(p + ".stuffed_now", 0) != 0;
        fx::g_tired[w].sore = std::min(100.f, std::max(0.f, num(p + ".sore", 0))), fx::g_tired[w].chafe = std::min(100.f, std::max(0.f, num(p + ".chafe", 0)));
        fx::g_tired[w].deep = std::min(100.f, std::max(fx::g_tired[w].sore, num(p + ".deep", 0)));
        t.metres = num(p + ".metres", 0), t.sprint = num(p + ".sprint", 0), t.swim = num(p + ".swim", 0), t.played = num(p + ".played", 0) != 0;
        t.kgStart = num(p + ".kg_start", -1);  // (0.73.52)
        g_work[w] = Work{};
        g_work[w].streak = std::max(0, std::min(9999, int(num(p + ".streak", 0)))), g_work[w].lastDay = int(num(p + ".streak_day", -1));
        g_work[w].today = std::max(0, std::min(99, int(num(p + ".workouts", 0)))), g_work[w].todayDay = int(num(p + ".workouts_day", -1)), g_mirrorDay[w] = int(num(p + ".mirror_day", -1));
    }
    g_slots.clear();
    for (auto& e : kv) {
        int slot = -1;
        char rest[32] = "";
        if (sscanf(e.first.c_str(), "%d.%31s", &slot, rest) != 2 || slot < 0) continue;
        SlotLife& s = g_slots[slot];
        if (strcmp(rest, "day") == 0) s.day = std::max(1, atoi(e.second.c_str()));
        else if (strcmp(rest, "lucia.cond") == 0) s.cond[LUCIA] = float(atof(e.second.c_str()));
        else if (strcmp(rest, "jason.cond") == 0) s.cond[JASON] = float(atof(e.second.c_str()));
        else if (strcmp(rest, "lucia.kg") == 0) s.kg[LUCIA] = float(atof(e.second.c_str()));
        else if (strcmp(rest, "jason.kg") == 0) s.kg[JASON] = float(atof(e.second.c_str()));
        else if (strcmp(rest, "lucia.stomach") == 0) s.stomach[LUCIA] = float(atof(e.second.c_str()));
        else if (strcmp(rest, "jason.stomach") == 0) s.stomach[JASON] = float(atof(e.second.c_str()));
        else if (strcmp(rest, "lucia.energy") == 0) s.energy[LUCIA] = float(atof(e.second.c_str()));  // (0.73.50)
        else if (strcmp(rest, "jason.energy") == 0) s.energy[JASON] = float(atof(e.second.c_str()));
        for (int w = 0; w < 2; ++w) {
            const std::string p = std::string(whoKey(w)) + ".";
            const int v = std::max(0, atoi(e.second.c_str()));
            if (p + "stretched" == rest) s.grown[w] = std::min(10, v);
            else if (p + "stuffed" == rest) s.times[w] = std::min(20, v);
            else if (p + "stuffed_now" == rest) s.was[w] = v != 0;
        }
    }
    loadJournal();
}

// A save written: conditioning and the day go with it. A save loaded: they come back (a save from before: from muscle).
void keep(int slot) {
    SlotLife& s = g_slots[slot];
    for (int w = 0; w < 2; ++w) s.cond[w] = g_cond[w], s.kg[w] = g_bodyOf[w].kg, s.stomach[w] = g_bodyOf[w].stomach, s.grown[w] = g_bodyOf[w].grown, s.times[w] = g_bodyOf[w].times, s.was[w] = g_bodyOf[w].was,
        s.energy[w] = g_bodyOf[w].energy >= 0 ? g_bodyOf[w].energy : energyGuess(g_bodyOf[w].stomach);  // (0.73.50)
    s.day = g_day;
    saveLife();
    fx::moodKept(slot);
}
void load(int slot) {
    auto it = g_slots.find(slot);
    for (int w = 0; w < 2; ++w) {
        g_cond[w] = it != g_slots.end() ? it->second.cond[w] : -1.f;
        g_today[w] = Today{}, fx::g_tired[w] = fx::Tired{};
        g_bodyOf[w].kg = it != g_slots.end() ? it->second.kg[w] : -1.f, g_bodyOf[w].stomach = it != g_slots.end() ? std::max(0.f, it->second.stomach[w]) : 0.f;
        // (0.73.50) the slot's own kilocalories; a slot from before: guessed from the room (was -1: the room itself, as kilocalories)
        g_bodyOf[w].energy = it != g_slots.end() && it->second.energy[w] >= 0 ? std::min(it->second.energy[w], 20000.f) : energyGuess(g_bodyOf[w].stomach);
        g_bodyOf[w].carry = 0;
        if (it != g_slots.end()) g_bodyOf[w].grown = it->second.grown[w], g_bodyOf[w].times = it->second.times[w], g_bodyOf[w].was = it->second.was[w] != 0;
        else g_bodyOf[w].grown = g_bodyOf[w].times = 0, g_bodyOf[w].was = false;
        g_kgStage[w] = -1, g_effortKcal[w] = 0;
    }
    fx::moodLoaded(slot);
    g_balance = NAN, g_lastMinute = -1;
    g_day = it != g_slots.end() ? it->second.day : 1;
    g_lastHour = -1;
    g_quietUntil = g_now + 15.0;
    g_lifeDirty = true;
    logf("lifestyle: slot %d: day %d, conditioning Lucia %.0f, Jason %.0f", slot, g_day, cond(LUCIA), cond(JASON));
}
// (0.73.55) a new playthrough: as a save the mod has never seen (day 1, conditioning from the game's muscle level, each at their stage's
// weight, the stomach empty), and the workouts' streak and the mirror start over too
void fresh() {
    load(-1);
    for (int w = 0; w < 2; ++w) g_work[w] = Work{}, g_mirrorDay[w] = -1;
    g_lifeDirty = true;
}

#include "fitness.inc"
void effort(int who, float seconds, float burn, float metres, float sprintS, float swimS) {
    if (who < 0) return;
    workStep(who, seconds, burn);
    Today& t = g_today[who];
    t.played = true;
    g_effortKcal[who] += 3.f * burn;
    t.effort += seconds, t.burn += burn, t.metres += metres, t.sprint += sprintS, t.swim += swimS;
    fx::Mood::moved(fx::g_kept[fx::moodWho(who)], seconds > 0 ? seconds : 0.085f * metres);  // (0.73.62) Out of Shape comes off as it happens; walking about a tenth (0.085 a metre)
    if (g_track && seconds > 0 && t.points < fx::g_cfg.condDayCap * fx::perk::condBy(fx::moodWho(who)) * condStreakBy(who)) {
        const float c = cond(who);
        const float by = fx::perk::condBy(fx::moodWho(who)) * condStreakBy(who) * fx::Mood::trainBy(fx::g_kept[fx::moodWho(who)], g_now);  // (0.61.0) eating light; (0.62.0) a streak of workouts; (0.67.0) mood and sleep
        const float pts = std::min(fx::g_cfg.condDayCap * by - t.points, by * seconds / fx::g_cfg.condPerPoint * (1.f - c / 150.f));
        g_cond[who] = std::min(100.f, c + pts);
        t.points += pts;
        if (pts > 0) actedFor("Build Conditioning", seconds);  // (0.73.0)
        if (t.points >= fx::g_cfg.condDayCap && t.points - pts < fx::g_cfg.condDayCap) logf("lifestyle: %s's conditioning: today's most reached (%.0f)", whoName(who), g_cond[who]);
    }
    if (seconds > 0 || burn > 0) g_lifeDirty = true;
}

// The nightly hook (script thread): does the day's burn cancel tonight's gain? burnUsed: it did (the tick, after).
bool weighs() { return g_kcalOn; }
bool quiet() { return g_now < g_quietUntil; }
bool burnCancels(int w) { return !g_kcalOn && g_metab && w >= 0 && w < 2 && g_burnNight[w].load() >= fx::g_cfg.burnCancel; }
void burnUsed(int w) {
    g_today[w].burn = 0, g_today[w].burnYesterday = 0, g_burnNight[w] = 0.f;
    g_lifeDirty = true;
}

// ---- goals ----------------------------------------------------------------------------------------------------------
enum Goal { G_OFF, G_STAGE, G_DISTANCE, G_SPRINT, G_COND, GOALS };
int g_goal = G_STAGE, g_goalStage = 4, g_goalKm = 3, g_goalSprint = 2, g_goalCond = 50;
bool g_goalMet = false;
std::string goalText(int who, bool* met) {
    char b[128] = "";
    const Today& t = g_today[who < 0 ? LUCIA : who];
    bool m = false;
    switch (g_goal) {
    case G_STAGE: {
        const int s = who >= 0 ? stageOf(who) : -1;
        m = s == g_goalStage;
        snprintf(b, sizeof b, "reach %s: now %s", kStageName[g_goalStage], s < 0 ? "?" : kStageName[s]);
        break;
    }
    case G_DISTANCE:
        m = t.metres >= g_goalKm * 1000.f;
        snprintf(b, sizeof b, "%d km on foot today: %.2f km", g_goalKm, t.metres / 1000.f);
        break;
    case G_SPRINT:
        m = t.sprint >= g_goalSprint * 60.f;
        snprintf(b, sizeof b, "%d min of sprinting today: %d:%02d", g_goalSprint, int(t.sprint) / 60, int(t.sprint) % 60);
        break;
    case G_COND:
        m = who >= 0 && cond(who) >= g_goalCond;
        snprintf(b, sizeof b, "conditioning %d: now %.0f", g_goalCond, who >= 0 ? cond(who) : 0.f);
        break;
    default: snprintf(b, sizeof b, "none");
    }
    if (met) *met = m;
    return b;
}

// ---- the day ----------------------------------------------------------------------------------------------------------
void endOfDay() {
    for (int w = 0; w < 2; ++w) {
        Today& t = g_today[w];
        if (!t.played) continue;
        const float c = cond(w);
        if (g_track && t.effort < fx::g_cfg.condRestMin * 60.f && fx::g_cfg.condDecay > 0) {
            g_cond[w] = std::max(0.f, c - fx::g_cfg.condDecay);
            logf("lifestyle: %s barely moved today (%.0f s of effort): conditioning %.0f -> %.0f", whoName(w), t.effort, c, g_cond[w]);
        }
        Day d;
        d.slot = g_loadedSlot, d.day = g_day, d.who = w, d.stage = stageOf(w), d.play = g_play;
        d.metres = t.metres, d.sprint = t.sprint, d.swim = t.swim, d.effort = t.effort, d.burn = t.burn, d.cond = g_cond[w];
        d.kg = std::max(0.f, kgOf(w)), d.eaten = t.eaten, d.used = t.used, d.mood = fx::g_kept[fx::moodWho(w)].mood, d.workouts = g_work[w].todayDay == g_day ? g_work[w].today : 0;
        appendJournal(d);
        if (g_kcalOn) {  // (0.62.0) the day in numbers
            // (0.73.52) the change is from the weight the day began with, in this save: it was from the journal's last line for them, which may be
            // another save's (the user: "Jason ingested no calories, yet he gained 4kg": slot 14 loaded after days in another save, 88.8 there, 93.5 here)
            const bool known = t.kgStart > 0 && d.kg > 0;
            char was[48] = "";
            if (known) snprintf(was, sizeof was, " (%+.1f)", wtv(d.kg - t.kgStart));
            logf("lifestyle: %s's day %d: ate %.0f, used %.0f (effort %.0f), %.1f kg (shown: %s), %d workout(s)", whoName(w), g_day, t.eaten, t.used, 3.f * t.burn, d.kg, was, d.workouts);
            // (0.67.0) in place of the Fitness app's own gain or loss notice, which the mod now quiets (the game's step is held)
            const float by = known ? d.kg - t.kgStart : 0.f;
            const char* way = by > 0.25f ? "gaining" : by < -0.25f ? "losing" : "holding steady";
            if (std::fabs(by) > 0.25f) {  // (0.67.0) Feelings About Gaining: what the scale does to the mood
                fx::Kept& km = fx::g_kept[fx::moodWho(w)];
                const int att = fx::g_att[fx::moodWho(w)];
                const float lift = std::max(-8.f, std::min(8.f, att == fx::LOVES ? (by > 0 ? 3.f : 2.f) * by : att == fx::SELF_CONSCIOUS ? -3.f * by : (km.mood >= 55.f ? 1.f : -1.f) * std::fabs(by)));
                fx::Mood::add(km, lift, fx::SRC_LOOKS);
                logf("mood: %s on the scale, %+.1f kg: %+.1f (%s)", whoName(w), by, lift, att == fx::LOVES ? "loves it" : att == fx::SELF_CONSCIOUS ? "self-conscious" : "mixed");
            }
            if (fx::on(fx::NOTICES) && w == pageWho()) {  // (0.73.82) the Fitness box: the ring is what was eaten of what was used
                char title[64];
                snprintf(title, sizeof title, "%s's Day", whoName(w));
                fitnessf(title, t.used > 1.f ? t.eaten / t.used : 0.f, fitbox::DAY, "%.0f kcal in, %.0f out (%.0f by effort). %.1f %s%s, %s.", t.eaten, t.used, 3.f * t.burn, wtv(d.kg), wtu(), was, way);
            }
        }
        tapeDay(w);
        fx::dayOver(w, t.eaten, t.used, t.effort, d.stage);
        float burnLeft = t.burn;
        if (!g_kcalOn && g_metab && t.burn >= fx::g_cfg.burnLose && g_st[w].vanilla >= 0 && g_st[w].extra > 0) {
            --g_st[w].extra;
            g_dirty = true;
            burnLeft = 0;
            logf("lifestyle: %s burned %.0f today: one added stage off (extra %d)", whoName(w), t.burn, g_st[w].extra), acted("Metabolism");
            if (fx::on(fx::NOTICES)) newsf(news::TOAST, "Living Large: %s's activity today took off a stage (%s)", whoName(w), kStageName[stageOf(w)]);
        }
        const float y = burnLeft;
        t = Today{};
        t.burnYesterday = y;
    }
    ++g_day;
    if (g_goal == G_DISTANCE || g_goal == G_SPRINT) g_goalMet = false;
    g_lifeDirty = true;
    logf("lifestyle: day %d begins", g_day);
}

void tick(int who) {
    // (0.73.79) the once-a-second work in four pieces on four frames running (all in one frame it was 2-3 ms each second: the user,
    // "refine anything that could create a hitch")
    static double clockAt = 0;
    static int piece = 0;
    if (who < 0) piece = 0;
    else if (piece == 0 && g_now >= clockAt) {
        clockAt = g_now + 1.0, piece = 1;
        const int h = CLOCK::GET_CLOCK_HOURS();
        if (h >= 0 && h < 24) {
            if (g_lastHour >= 0 && h < g_lastHour && g_now >= g_quietUntil) endOfDay();
            g_lastHour = h;
        }
        kcalTick(who);
    } else if (piece == 1) {
        piece = 2;
        for (int w = 0; w < 2; ++w) workTick(w);
    } else if (piece == 2) {
        piece = 3;
        mirrorTick(who);
    } else if (piece == 3) {
        piece = 0;
        fx::figureTick();
        for (int w = 0; w < 2; ++w) g_burnNight[w] = std::max(g_today[w].burn, g_today[w].burnYesterday);
        bool met = false;
        if (g_goal != G_OFF) {
            goalText(who, &met);
            if (met && !g_goalMet) {
                g_goalMet = true;
                fx::Mood::add(fx::g_kept[fx::moodWho(who)], 8.f, fx::SRC_ACTIVE);  // (0.67.0) a goal reached feels good
                newsf(news::MILESTONE, "Goal reached: %s. Nicely done.", goalText(who, nullptr).c_str());
                logf("lifestyle: goal reached: %s", goalText(who, nullptr).c_str());
            } else if (!met && g_goal == G_STAGE) g_goalMet = false;
        }
    }
    swellTick();
    gradualTick();
    if (g_lifeDirty && g_now >= g_saveAt) saveLife(), g_saveAt = g_now + 30.0;
}
// (0.71.4) Enabled off: nothing of the lifestyle goes on, and the clocks start again from now when it's back (no time made up at once).
void pause() {
    g_balance = NAN, g_lastMinute = -1, g_lastHour = -1, g_useSeconds = 0;
    if (g_lifeDirty) saveLife(), g_saveAt = g_now + 30.0;
}

// ---- the mobility scooter (Tools) -------------------------------------------------------------------------------------
uint64_t g_scooter[2] = {};
void KEROSENE_CALL scooterJob(void*) {
    if (g_scooter[0] || g_scooter[1]) g_api->delete_spawned(C(), g_scooter), g_scooter[0] = g_scooter[1] = 0;
    float at[4];
    if (g_api->get_player_position(C(), at) != KEROSENE_OK) return notifyf("Living Large: no player to give the scooter to");
    const uint64_t key = g_api->model_key(C(), "mobilityscooter");
    if (!key || g_api->model_kind(C(), key) != KEROSENE_ENTITY_VEHICLE) return notifyf("Living Large: this game build has no mobility scooter");
    const float h = at[3];
    uint64_t out[2] = {};
    const int32_t rc = g_api->spawn_vehicle(C(), key, at[0] - std::sin(h) * 2.f, at[1] + std::cos(h) * 2.f, at[2], h, out);
    if (rc != KEROSENE_OK) {
        logf("lifestyle: scooter not spawned (%d)", rc);
        return notifyf(rc == KEROSENE_LIMIT ? "Living Large: Kerosene's spawn limit is reached" : "Living Large: the scooter couldn't be made here");
    }
    g_scooter[0] = out[0], g_scooter[1] = out[1];
    Vehicle v;
    v.a = out[0], v.b = out[1];
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (me.valid() && fx::alive(v) && PED::IS_PED_ON_FOOT(me)) PED::SET_PED_INTO_VEHICLE(me, v, -1);
    logf("lifestyle: mobility scooter spawned");
}
void onScooter(void*) {
    if (!KEROSENE_API_HAS(g_api, spawn_vehicle) || !KEROSENE_API_HAS(g_api, get_player_position)) return notifyf("Living Large: needs Kerosene 0.12 or later");
    if (g_api->post_job(C(), "Mobility Scooter", scooterJob, nullptr) != KEROSENE_OK) notifyf("Living Large: busy, try again");
}
int pageWho();
void onBigMeal(void*) {
    const int s = fx::g_run.stage;
    if (g_kcalOn) {
        const int w = pageWho();
        if (stageOf(w) >= 0) ate(w, 0.45f * kcal::room(stageNow(w)), 0.1f, 0.6f * kcal::room(stageNow(w)));
        return;
    }
    if (s <= kVanillaMax) return notifyf("Living Large: no food coma below Chubby 1");
    if (!fx::on(fx::COMA)) return notifyf("Living Large: Food Coma is switched off (Food page)");
    fx::startComa(s, "Tools > Big Meal");
}
void onScooterAway(void*) {
    if (!(g_scooter[0] || g_scooter[1]) || !KEROSENE_API_HAS(g_api, delete_spawned)) return notifyf("Living Large: no scooter out");
    g_api->delete_spawned(C(), g_scooter);
    g_scooter[0] = g_scooter[1] = 0;
}

// ---- the pages --------------------------------------------------------------------------------------------------------
int pageWho() { return fx::g_run.who >= 0 ? fx::g_run.who : (g_pedWho >= 0 ? g_pedWho : LUCIA); }
void txtCond(void*, char* o, uint32_t n) {
    const int w = pageWho();
    const float c = cond(w);
    snprintf(o, n, "%s %.0f / 100: debuffs -%.0f%%, buffs +%.0f%%; today +%.1f of %.0f", whoName(w), c, fx::g_cfg.condEase * c, fx::g_cfg.condBuff * c,
             g_today[w].points, fx::g_cfg.condDayCap);
}
void txtToday(void*, char* o, uint32_t n) {
    const Today& t = g_today[pageWho()];
    snprintf(o, n, "day %d: %.2f km on foot, sprint %d:%02d, swim %d:%02d, effort %d:%02d", g_day, t.metres / 1000.f, int(t.sprint) / 60, int(t.sprint) % 60,
             int(t.swim) / 60, int(t.swim) % 60, int(t.effort) / 60, int(t.effort) % 60);
}
void txtBurn(void*, char* o, uint32_t n) {
    const Today& t = g_today[pageWho()];
    if (g_kcalOn) return (void)snprintf(o, n, "%.0f kcal by effort today, taken off what was eaten", 3.f * t.burn);
    if (!g_metab) return (void)snprintf(o, n, "off");
    snprintf(o, n, "%.0f today%s: %.0f cancels tonight's gain, %.0f takes off a stage", t.burn,
             t.burnYesterday > 0 ? (" (+" + std::to_string(int(t.burnYesterday)) + " from yesterday for tonight)").c_str() : "", fx::g_cfg.burnCancel,
             fx::g_cfg.burnLose);
}
void txtGoal(void*, char* o, uint32_t n) {
    bool met = false;
    const std::string t = goalText(pageWho(), &met);
    snprintf(o, n, "%s%s", t.c_str(), g_goal != G_OFF && met ? " (done)" : "");
}
void txtDay(void* u, char* o, uint32_t n) {
    const int i = int(reinterpret_cast<intptr_t>(u));
    int k = 0;
    for (auto it = g_journal.rbegin(); it != g_journal.rend(); ++it) {
        if (it->who != pageWho() || it->play != g_play) continue;  // (0.67.0) each character's own days, across loads (it was this slot's, often not known); (0.73.55) of this playthrough
        if (k++ != i) continue;
        if (it->kg > 0)
            snprintf(o, n, "day %d, %s: %s, %.1f %s, ate %.0f / used %.0f kcal, %.1f km, %d workout%s, cond. %.0f, mood %.0f", it->day, whoName(it->who), it->stage < 0 ? "?" : kStageName[it->stage],
                     wtv(it->kg), wtu(), it->eaten, it->used, it->metres / 1000.f, it->workouts, it->workouts == 1 ? "" : "s", it->cond, it->mood);
        else
            snprintf(o, n, "day %d, %s: %s, %.1f km, sprint %d:%02d, burn %.0f, cond. %.0f", it->day, whoName(it->who), it->stage < 0 ? "?" : kStageName[it->stage],
                     it->metres / 1000.f, int(it->sprint) / 60, int(it->sprint) % 60, it->burn, it->cond);
        return;
    }
    snprintf(o, n, i == 0 ? "no days yet (one line per in-game day, at midnight)" : "-");
}
void onTrack(void*, int32_t v) { g_track = v != 0; }
void onMetab(void*, int32_t v) { g_metab = v != 0; }
void onGoal(void*, int32_t v) { g_goal = std::max(0, std::min(GOALS - 1, v)), g_goalMet = false; }
void onGoalStage(void*, int32_t v) { g_goalStage = std::max(0, std::min(kStages - 1, v)), g_goalMet = false; }
void onGoalKm(void*, int32_t v) { g_goalKm = v, g_goalMet = false; }
void onGoalSprint(void*, int32_t v) { g_goalSprint = v, g_goalMet = false; }
void onGoalCond(void*, int32_t v) { g_goalCond = v, g_goalMet = false; }
void onConditionReset(void*) {
    const int w = pageWho();
    g_cond[w] = -1.f;
    notifyf("Living Large: %s's conditioning back to %.0f (from the game's muscle level)", whoName(w), cond(w));
}

void makePage(void* c, KeroMenu main) {
    const KeroMenu page = g_api->menu_create(c, "Living Large Lifestyle");
    g_api->add_link(c, main, "Lifestyle", "Conditioning, the day's activity burn, goals and the journal.", page);
    g_api->add_info(c, page, "Conditioning", "Fitness 0-100: sprinting, running, swimming, climbing and cycling build it (up to 6 points a day, a little slower the "
                    "fitter you are); a day with almost no effort takes 3 off. It eases the debuffs and adds to the buffs. Kept per save slot.", txtCond, nullptr);
    g_api->add_info(c, page, "Today", "This in-game day's activity. A new day starts at midnight.", txtToday, nullptr);
    g_api->add_info(c, page, "Activity Burn", "Walking, running, sprinting, swimming, climbing and cycling burn; heavier stages burn more. Enough cancels the "
                    "game's weight gain tonight; much more takes off an added stage at the end of the day. Eating can't be seen: the game decides "
                    "the gains, the burn offsets them. With Calories and Weight on: kilocalories, taken off what was eaten.", txtBurn, nullptr);
    g_api->add_info(c, page, "Calories Today", "What was eaten, what the body used at rest (a fitter body uses up to a tenth more) and by effort, and what that does to the scale "
                    "once it is digested. Only with Calories and Weight on.", txtCalories, nullptr);
    g_api->add_info(c, page, "Workouts Today", "Five minutes of effort with no break longer than a minute make a workout: a little conditioning, a better mood, and "
                    "a sixth more burned over the next half hour; but hungry sooner for that half hour. Workouts on days in a row make a streak; "
                    "from three days on conditioning builds 15% faster.", txtWork, nullptr);
    std::vector<KeroItem> saved;
    saved.push_back(g_api->add_toggle(c, page, "Workouts", "Experimental. Off: effort only burns; no workouts, afterburn, hunger or streaks.", 1, [](void*, int32_t v) { g_workOn = v != 0; }, nullptr));
    g_api->add_action(c, page, "Mirror Check", "A look in the mirror: the stage, the scale and the tape, the hands where the mood puts them, and what they think of it. "
                      "Stand still with empty hands.", [](void*) { g_mirrorAsk = g_now; }, nullptr);
    saved.push_back(g_api->add_toggle(c, page, "Mirror Check at Home", "Once a game day, from Chubby 1: standing still at home facing one of the game's mirrors, or after the game's own mirror interaction, a look at themselves and what they think of it.", 1,
                                      [](void*, int32_t v) { g_mirrorHome = v != 0; }, nullptr));
    saved.push_back(g_api->add_toggle(c, page, "Build Conditioning", "Experimental. Off: conditioning stays where it is.", g_track ? 1 : 0, onTrack, nullptr));
    saved.push_back(g_api->add_toggle(c, page, "Metabolism", "Experimental. Only with Calories and Weight off. Off: the day's burn changes nothing.", g_metab ? 1 : 0, onMetab, nullptr));
    g_api->add_action(c, page, "Reset Conditioning", "Back to where the game's muscle level puts it.", onConditionReset, nullptr);
    g_api->add_header(c, page, "Goal");
    static const char* const kGoals[GOALS] = {"Off", "Reach a Stage", "Distance Today", "Sprint Today", "Conditioning"};
    saved.push_back(g_api->add_list(c, page, "Goal", "One goal at a time; a notice when it is reached. Distance and sprint goals start again each day.", kGoals,
                                    GOALS, g_goal, onGoal, nullptr));
    static const char* names[kStages];
    for (int i = 0; i < kStages; ++i) names[i] = kStageName[i];
    saved.push_back(g_api->add_list(c, page, "Goal Stage", "For Reach a Stage.", names, kStages, g_goalStage, onGoalStage, nullptr));
    saved.push_back(g_api->add_int(c, page, "Goal Distance", "For Distance Today: on foot.", g_goalKm, 1, 42, 1, "%d km", onGoalKm, nullptr));
    saved.push_back(g_api->add_int(c, page, "Goal Sprint", "For Sprint Today.", g_goalSprint, 1, 30, 1, "%d min", onGoalSprint, nullptr));
    saved.push_back(g_api->add_int(c, page, "Goal Conditioning", "For Conditioning.", g_goalCond, 5, 100, 5, "%d", onGoalCond, nullptr));
    g_api->add_info(c, page, "Progress", "How far the goal is.", txtGoal, nullptr);
    const KeroMenu journal = g_api->menu_create(c, "Living Large Journal");
    g_api->add_link(c, page, "Journal", "One line per in-game day for this save slot: stage, distance, sprint, burn, conditioning (all of it: journal.csv).", journal);
    static const char* const kDays[10] = {"Latest Day", "Earlier Day 1", "Earlier Day 2", "Earlier Day 3", "Earlier Day 4",
                                          "Earlier Day 5", "Earlier Day 6", "Earlier Day 7", "Earlier Day 8", "Earlier Day 9"};
    for (int i = 0; i < 10; ++i) g_api->add_info(c, journal, kDays[i], "A day of the journal, the latest first.", txtDay, reinterpret_cast<void*>(intptr_t(i)));
    for (KeroItem i : saved) g_api->item_set_saved(c, i, 1);
}
void makeTools(void* c, KeroMenu tools) {
    g_api->add_header(c, tools, "Mobility");
    g_api->add_action(c, tools, "Mobility Scooter", "The game's mobility scooter, with you in it (another press: a new one in its place).", onScooter, nullptr);
    g_api->add_action(c, tools, "Put Away Scooter", "Removes the scooter.", onScooterAway, nullptr);
    g_api->add_header(c, tools, "Try It");
    g_api->add_action(c, tools, "Lean on Wall", "They lean on a flat wall a step or two away, tired: standing the first time, sitting against it the next, and so on. Close the menu within 15 s and stand still. From Chubby 1; needs Wall Leaning on (Steps, Rest and Aches).",
                      [](void*) { if (fx::tryable()) fx::g_wallAsk = g_now; }, nullptr);
    g_api->add_action(c, tools, "Big Meal", "60 % of the stomach filled at once. With Calories and Weight off: a food coma instead (needs Food Coma on).", onBigMeal, nullptr);
}

}  // namespace life
