// Living Large: how they feel (0.37.0), inside namespace fx. Only arithmetic, as move.inc: people.inc asks the game and carries it out.
//   mood       0-100. Good clothes, kind words, favourite food, training and rest lift it; jokes, stares, hunger, sore feet, tight clothes and bad nights
//              wear it down; by itself it goes back to the middle, a little higher or lower each day. Low: slumped, slower, worse breath. High: upright.
//   comfort    eating while low helps at once, and takes the same back some minutes later
//   craving    for the favourite food, now and then; more often when low or on a crash diet
//   diet       calories short for long: weak, hungry, low
//   strain     the long run: heavy days, overeating and no effort add up, effort takes it away again
//   snug       an outfit remembers the weight it was first worn at
//   (0.67.0) the hub: sleep has a quality (0-100) from the hours, the weight, a full stomach, the mood and strain at bedtime and where they
//              slept; it lifts or drags the next day (breath, pace in the morning, cravings, stumbles, training, mood) and fades towards
//              evening. Feelings About Gaining (each character) decide what size, a gain or a loss, jokes and kind words do to the mood. The
//              mood in turn reaches pace, breath, stumbles, cravings, training, the night's sleep, what strangers say, the mirror and the
//              messages. Every change is booked under where it came from, so the Mood page shows what moves it.
int g_moodBy = 100, g_crave = 100, g_diet = 100, g_health = 100, g_sleepBy = 100, g_stumble = 100, g_snug = 100;
int g_seamBy = 100, g_fitHold = 100, g_tightHeat = 100, g_tightSeat = 100, g_soakBy = 100;  // (0.72.0) seams.inc
int g_pleasant = 100, g_usedTo = 100;  // (0.73.0) Pleasantly Full, Getting Used to It (percent)
float g_fullNice = 0;                  // (0.73.0) how pleasantly full now, eased (0-2)
enum Src { SRC_FOOD, SRC_PEOPLE, SRC_BODY, SRC_REST, SRC_ACTIVE, SRC_LOOKS, SRC_OTHER, SRCS };
const char* const kSrcName[SRCS] = {"food", "people", "the body", "rest and sleep", "activity", "looks and size", "settling, and the rest"};
enum Attitude { LOVES, MIXED, SELF_CONSCIOUS };
int g_att[2] = {MIXED, SELF_CONSCIOUS};  // Feelings About Gaining, Jason and Lucia (moodWho order)
struct Kept {  // (kept in mood.ini, per character)
    float mood = 55, day = 0, strain = 0, deficit = 0; uint32_t fav = 0; bool badNight = false;  // (strain: shown as Out of Shape since 0.73.50)
    float lastSize = 0, lastFood = 0, lastActive = 0, lastMin = -1;  // (0.73.50) the last day's parts of Out of Shape (lastMin < 0: no day over yet)
    float todayActive = 0, todayRest = 0, todayGood = 0, todayJunk = 0; int todayJunks = 0;  // (0.73.62) what today took off or put on as it happened
    float lastCare = 0;             // (0.73.62) the last day's sleep and food part (healthy off, junk on)
    float sleep = 65;               // (0.67.0) last night's quality
    double wokeAt = -1e9;           // when (g_now), not kept: after a load the night is half worn off
    float pull[SRCS] = {};          // what moved the mood lately, fading over a quarter of an hour; not kept
    int att = MIXED;                // Feelings About Gaining, filled in by people.inc each update
    float usual = -1;               // (0.73.0) the size they are used to (a stage with a fraction); -1: not yet
    int usualSaid = 0;              // (0.73.0) 1: noticed being bigger than that, -1: smaller, 0: neither
};
// (0.73.0) Getting Used to It: one of these when the size is a whole stage or more away from the usual one, by Feelings About Gaining
const char* const kUsualGain[3][3] = {
    {"when did that happen? These clothes used to be looser. Not complaining", "bigger than I remember. I like it", "everything sits a little snugger lately. Good"},
    {"when did that happen? These clothes used to be looser", "bigger than I remember. Huh", "the mirror says I've grown. Okay, then"},
    {"when did that happen? These clothes used to be looser. Ugh", "bigger again. I didn't even see it coming", "nothing fits the way it did. Great"}};
const char* const kUsualLoss[3][3] = {
    {"when did that happen? These clothes hang looser. Shame", "smaller than I remember. Hm", "lost some of it. That can be fixed"},
    {"when did that happen? These clothes hang looser", "smaller than I remember. Huh", "a little lighter on my feet lately"},
    {"when did that happen? These clothes hang looser. Nice", "smaller than I remember. Good", "lighter lately. Keep it up"}};
const float kUsualMood[2][3] = {{4.f, -2.f, -6.f}, {-2.f, 2.f, 5.f}};  // gained, lost: Loves, Mixed, Self-Conscious

struct Feels {
    double t = 0;
    float dt = 0, part = 0, deb = 0, full = 0.5f, breath = 0, sore = 0, tight = 0;  // breath: used, 0-100; tight: the clothes, 0-1
    bool counts = false;                   // Calories and Weight is on: full is known
    bool burst = false;                    // this outfit has already lost a button or a seam (0.50.1): only once
    bool runs = false, winded = false, comfy = false, foot = false, special = false;
    bool home = false;                     // (0.67.0) at a home they slept in
    float sweat = 0;                       // (0.67.0) 0-100
    int hour = 12;
    float craveMore = 1;                   // (0.61.0) perks: cravings this much more often
};
struct Mood {
    // out: every update
    float rate = 1, ahead = 0, breathUse = 1, breathBack = 1, firm = 0;
    // out: this update only
    float knock = 0;
    bool growl = false, sigh = false, pop = false, dizzy = false, tripped = false;
    const char* say = nullptr;
    bool popAsk = false;  // in: they sat down, bent or heaved themselves up just now
    // kept
    double regretAt = -1, craveUntil = -1, craveNext = -1, growlNext = 0, tripAt = -100, dizzyNext = 0, popNext = 0, contentUntil = -1, saidHungry = -1e9;
    float regret = 0;
    int craveFor = 0, craveWas = 0;        // what they want (0.60.0): 0 the favourite, or a taste (foods.inc)
    bool craveSaid = false, hit = false;   // hit: the last meal was what they wanted
    static float to01(float x) { return std::isfinite(x) ? std::min(1.f, std::max(0.f, x)) : 0.f; }
    static float by(int pct) { return std::min(2.f, std::max(0.f, pct / 100.f)); }
    static void add(Kept& k, float x, int src = SRC_OTHER) {
        if (!std::isfinite(x)) return;
        const float was = k.mood;
        k.mood = std::min(100.f, std::max(0.f, k.mood + x));
        k.pull[std::min(SRCS - 1, std::max(0, src))] += k.mood - was;
    }
    // (0.67.0) last night, -1 to 1 (bad to good), wearing off over the day: a third is left by evening
    static float rested(const Kept& k, double now) {
        const float fade = 1.f - 0.65f * to01(float(now - k.wokeAt) / 2880.f), s = std::min(1.f, g_sleepBy / 100.f);
        return (to01((k.sleep - 60.f) / 40.f) - to01((50.f - k.sleep) / 50.f) * by(g_sleepBy) / std::max(0.01f, s)) * fade * s;
    }
    static float goodSleep(const Kept& k, double now) { return std::max(0.f, rested(k, now)); }
    static float badSleep(const Kept& k, double now) { return std::max(0.f, -rested(k, now)); }
    // (0.67.0) where the mood settles by itself, and its parts (for the page)
    struct Home { float day, tight, strain, diet, sleep, size, all; };
    static Home homeOf(const Kept& k, float tight, float diet, float part, double now) {
        Home h;
        h.day = k.day * 0.6f, h.tight = -7.f * tight * (k.att == LOVES ? 0.4f : k.att == SELF_CONSCIOUS ? 1.3f : 1.f), h.strain = -0.06f * k.strain, h.diet = -10.f * diet;  // (0.73.1: all softer, a day's luck ±7)
        h.sleep = 5.f * goodSleep(k, now) - 6.f * badSleep(k, now);
        h.size = part > 0 ? (k.att == LOVES ? 4.f : k.att == SELF_CONSCIOUS ? -6.f : 0.f) * part : 0.f;
        h.all = 60.f + h.day + h.tight + h.strain + h.diet + h.sleep + h.size;  // (0.73.1: 60, was 55)
        return h;
    }
    // (0.67.0) the mood's reach, -1 low to 1 high, with Mood Shows
    static float tone(const Kept& k) { return (k.mood - 50.f) / 50.f * by(g_moodBy); }
    // training counts this much: a good mood and a good night help, a low mood and a bad night hold it back
    static float trainBy(const Kept& k, double now) {
        const float m = tone(k);
        return std::max(0.5f, 1.f + 0.15f * to01(m) - 0.15f * to01(-m) + 0.15f * goodSleep(k, now) - 0.20f * badSleep(k, now));
    }
    // jokes hurt this much, kind words lift this much
    static float hurtBy(const Kept& k, double now) { return (k.att == LOVES ? 0.5f : k.att == SELF_CONSCIOUS ? 1.25f : 0.85f) * (1.f + 0.3f * badSleep(k, now)); }  // (0.73.1: softer)
    static float liftBy(const Kept& k) { return k.att == LOVES ? 1.4f : k.att == SELF_CONSCIOUS ? 1.f : 1.15f; }  // (0.73.1: more)
    bool craves(double t) const { return t < craveUntil; }
    // What to want: the favourite one time in three, else by the time of day, never the same taste twice running. Two dice.
    void pickCraving(bool hasFav, int hour, float a, float b) {
        static const int kDay[4][5] = {{COFFEE, BAKED, SWEET, FRESH, COFFEE}, {SALTY, MEAT, FIZZY, FRIED, FRESH}, {MEAT, FRIED, SWEET, SEAFOOD, SALTY}, {SWEET, SALTY, FRIED, FIZZY, BAKED}};
        if (hasFav && a < 0.34f) { craveFor = 0; return; }
        const int* l = kDay[hour >= 5 && hour < 11 ? 0 : hour >= 11 && hour < 17 ? 1 : hour >= 17 && hour < 22 ? 2 : 3];
        int i = std::min(4, int(to01(b) * 5.f));
        for (int n = 0; n < 5 && l[i] == craveWas; ++n) i = (i + 1) % 5;
        craveFor = craveWas = l[i];
    }

    // Something eaten. isFav: it is the favourite. Returns what it did to the mood.
    float fed(Kept& k, double t, float kc, bool isFav, float full, int taste = 0, int again = 0) {  // again: how often the same thing just before
        const float was = k.mood, big = to01(kc / 500.f);
        if (k.mood < 45.f) {  // comfort eating
            add(k, 10.f * big, SRC_FOOD);
            regret = std::min(10.f, regret + 5.f * big), regretAt = t + 240.0;  // (0.73.1: half of the lift comes back, was all of it)
        } else add(k, (again >= 2 && !isFav ? 1.f : 3.5f) * big, SRC_FOOD);  // (0.73.1: 3.5, was 2)  // (the same thing again and again: little joy in it)
        hit = false;
        if (craves(t)) {
            const bool wanted = craveFor ? (taste & craveFor) != 0 : isFav;
            if (wanted) add(k, 8.f + 6.f * to01(1.f - float(craveUntil - t) / 480.f), SRC_FOOD), hit = true;  // (the longer they waited, the better)
            else if (isFav) add(k, 5.f, SRC_FOOD), hit = true;
            else craveUntil -= std::min(150.0, kc * 0.3);  // something else takes the edge off
            if (hit || craveUntil <= t) craveUntil = -1, craveNext = t + 900.0;
        } else if (isFav) add(k, again >= 2 ? 2.f : 5.f, SRC_FOOD);
        k.deficit = std::max(0.f, k.deficit - kc);
        if (full > 0.45f && full < 0.95f) contentUntil = t + 60.0, sigh = true;
        return k.mood - was;
    }
    // A day over: what was eaten and used (kilocalories), the effort in minutes, the stage's share of Max; two dice, 0-1.
    // (0.73.50) Out of Shape (it was "strain", a word Seams straining uses too; the user: "This strain moodlet is not very informative"): the same
    // sum as before, its parts kept for the Mood page: the size, eating more than was used, the activity.
    // (0.73.62) The activity no longer waits for the day's end: it comes off as it happens (moved), and so do a good night (restedWell) and fresh
    // food or water (ateKind); fried, sweet and fizzy things put a little on, only past the third of a day. The user: "More situations covered to
    // manage this stat" (Activity as it happens, Rest and healthy food). The size and eating more than was used stay the day's end's.
    static void dayOver(Kept& k, float eaten, float used, float minutes, float part, float r0, float r1) {
        k.day = (r0 + r1 - 1.f) * 12.f;
        const float over = used > 0 ? (eaten - used) / used : 0.f;
        k.lastSize = part > 0 ? 1.f + 4.f * part : -5.f, k.lastFood = 3.f * to01(over), k.lastActive = -k.todayActive, k.lastMin = minutes;
        k.lastCare = k.todayJunk - k.todayRest - k.todayGood;
        k.strain = std::min(100.f, std::max(0.f, k.strain + k.lastSize + k.lastFood));
        k.todayActive = k.todayRest = k.todayGood = k.todayJunk = 0, k.todayJunks = 0;
    }
    // Active seconds (a sprint or a climb whole, running half, walking about a tenth): 0.9 a minute, less as the day's 10 fill up
    static void moved(Kept& k, float secs) {
        if (!(secs > 0) || !std::isfinite(secs)) return;
        const float take = std::min(k.strain, 0.015f * secs * std::max(0.f, 1.f - k.todayActive / 10.f));
        k.todayActive += 0.015f * secs * std::max(0.f, 1.f - k.todayActive / 10.f), k.strain -= std::max(0.f, take);
    }
    // A night of 60 or more of 100: up to 3 off at waking (100 of 100)
    static float restedWell(Kept& k, float q) {
        const float take = q >= 60.f ? std::min(3.f, (q - 55.f) / 15.f) : 0.f;
        k.todayRest += take, k.strain = std::max(0.f, k.strain - take);
        return take;
    }
    // Fresh food or water: 0.6 off each, 3 a day at most; fried, sweet or fizzy past the third of the day: 0.4 on each, 2 a day at most
    static float ateKind(Kept& k, bool good, bool junk) {
        float d = 0;
        if (good) d = -std::max(0.f, std::min(0.6f, 3.f - k.todayGood)), k.todayGood -= d;
        else if (junk && ++k.todayJunks > 3) d = std::max(0.f, std::min(0.4f, 2.f - k.todayJunk)), k.todayJunk += d;
        k.strain = std::min(100.f, std::max(0.f, k.strain + d));
        return d;
    }
    // Calories used over some time: more used than eaten adds up.
    // (0.73.1) Only an empty stomach runs a deficit up; with food in it, what is used is paid back twice as fast. Before, only what the mood saw eaten
    // paid it back, so a character gaining weight could read as on a crash diet (14 off where the mood settles, and slower, weaker, hungrier).
    static void lived(Kept& k, float used, float full = 0.f) {
        if (!std::isfinite(used) || !std::isfinite(full) || used <= 0) return;
        k.deficit = full < 0.15f ? std::min(6000.f, k.deficit + used) : std::max(0.f, k.deficit - 2.f * used * to01((full - 0.15f) / 0.25f + 0.2f));
    }
    static float starved(const Kept& k) { return to01((k.deficit - 2200.f) / 2500.f) * std::min(1.f, g_diet / 100.f); }  // (about a day with nothing: it begins)

    void step(const Feels& n, Kept& k, const float* r) {  // r: four dice, 0-1
        knock = 0, growl = pop = dizzy = tripped = false, say = nullptr;  // (sigh: people.inc takes it back)
        const float dt = std::min(0.1f, n.dt);
        if (!(dt > 0)) return;
        const float size = n.part > 0 ? 0.35f + 0.65f * n.part : 0.f, diet = n.counts ? starved(k) : 0.f, hungry = n.counts ? to01((0.06f - n.full) / 0.06f) : 0.f;
        auto chance = [&](float perSecond, float die) { return die < perSecond * dt; };
        // where the mood goes by itself
        for (float& p : k.pull) p *= std::exp(-dt / 900.f);
        const float good = goodSleep(k, n.t), bad = badSleep(k, n.t);
        const float home = homeOf(k, n.tight, diet, n.part, n.t).all;
        add(k, (home - k.mood) * (1.f - std::exp(-dt / (k.mood < home ? 300.f : 600.f))), SRC_OTHER);  // (the page shows its parts; 0.73.1: back up twice as fast as down)
        // (0.73.1) the body's wear, softer: winded -0.04 a second (was -0.10), stuffed only past the stomach's limit (was from 97 %, which
        // Fullness per Bite reaches often) and not at all for one who loves gaining, soaked -0.008 (was -0.015), sore -0.015 (was -0.02)
        const bool stuffed = n.full > 1.05f && n.counts && k.att != LOVES;
        add(k, dt * ((n.winded ? -0.04f : 0.f) + (n.sore > 60.f ? -0.015f : 0.f) - 0.02f * hungry + (stuffed ? -0.02f : 0.f) + (n.sweat > 60.f ? -0.008f : 0.f)), SRC_BODY);
        // (0.73.1) and more that lifts it: sitting comfortably 0.08 a second (was 0.05), at home 0.03 (was 0.01), a calm stroll in the daytime 0.012,
        // full and loving it 0.02
        const bool stroll = n.foot && !n.special && !n.runs && !n.winded && !n.comfy && n.hour >= 7 && n.hour < 21 && n.breath < 50.f;
        add(k, dt * ((n.comfy ? 0.08f : 0.f) + (n.home && n.foot ? 0.03f : 0.f)), SRC_REST);
        if (stroll) add(k, dt * 0.012f, SRC_OTHER);
        if (n.counts && k.att == LOVES && n.full > 0.8f) add(k, dt * 0.02f, SRC_FOOD);
        if (n.runs && !n.winded) add(k, dt * 0.03f, SRC_ACTIVE);
        if (regretAt >= 0 && n.t >= regretAt) {
            add(k, -regret, SRC_FOOD);
            if (regret > 4.f) say = "the comfort food is wearing off, and it feels worse than before";
            regret = 0, regretAt = -1;
        }
        // cravings
        if (g_crave > 0 && n.counts && n.part > 0) {
            if (craveNext < 0) craveNext = n.t + 400.0 + 900.0 * r[0];
            if (craveUntil >= 0 && n.t >= craveUntil) craveUntil = -1, craveNext = n.t + (700.0 + 900.0 * r[1]) / by(g_crave), add(k, -3.f, SRC_FOOD);  // (0.73.1: -3, was -5)
            else if (craveUntil < 0 && n.t >= craveNext && n.full < 0.7f) craveUntil = n.t + 480.0, craveSaid = false, pickCraving(k.fav != 0, n.hour, r[2], r[3]), say = "@crave";
            else if (craveUntil >= 0 && !craveSaid && craveUntil - n.t < 210.0) craveSaid = true, add(k, -1.f, SRC_FOOD), say = "@still";
            else if (craveUntil < 0 && (k.mood < 40.f || diet > 0)) craveNext -= dt;  // (twice as soon)
            if (craveUntil < 0 && n.craveMore > 1.f) craveNext -= dt * std::min(2.f, n.craveMore - 1.f);
            if (craveUntil < 0 && bad > 0) craveNext -= dt * 0.5f * bad;  // (0.67.0) tired: wants something more often
        } else craveUntil = -1;
        // hunger
        if (n.counts && n.full < 0.08f && n.foot && n.part > 0) {
            if (growlNext <= 0 || growlNext > n.t + 400.0) growlNext = n.t + 20.0 + 60.0 * r[1];
            if (n.t >= growlNext) growlNext = n.t + 70.0 + 160.0 * r[1], growl = true, knock = 0.25f * size;
            if (n.full < 0.02f && n.t - saidHungry > 900.0) saidHungry = n.t, say = diet > 0.3f ? "running on empty: grumpy and slow. Time for a proper meal" : "an empty stomach";
        } else growlNext = 0;
        // the long run: the heart races after effort
        const float strain = to01((k.strain - 35.f) / 65.f) * by(g_health);
        if (strain > 0.35f && n.breath > 80.f && n.t >= dizzyNext && chance(strain / 45.f, r[2])) dizzyNext = n.t + 300.0, dizzy = true, say = "out of puff: a few slow steps first. Active days make this rarer";
        // a stumble: running on with hardly any breath left
        if (g_stumble > 0 && n.runs && n.foot && !n.special && n.deb > 0 && n.breath > 75.f && n.t - tripAt > 12.0 &&
            chance(by(g_stumble) * std::min(1.f, n.deb) * (1.f + n.sore / 100.f) * (1.f + bad + 0.5f * to01(-tone(k))) / 25.f, r[3]))
            tripAt = n.t, tripped = true, knock = 0.6f * size;
        const float ago = float(n.t - tripAt), trip = ago >= 0 && ago < 1.1f ? std::sin(3.14159265f * ago / 1.1f) : 0.f;
        // a button
        if (g_snug > 0 && g_seamBy <= 0 && !n.burst && n.tight > 0.6f && n.t >= popNext && (tripped || popAsk)) {  // (0.72.0: with Seam Strain on, seams.inc does it)
            popNext = n.t + 30.0;
            if (r[0] < 0.25f * by(g_snug)) pop = true, popNext = n.t + 600.0, add(k, k.att == LOVES ? -3.f : k.att == SELF_CONSCIOUS ? -10.f : -7.f, SRC_LOOKS),
                                           say = k.att == LOVES ? "a button pops off. Well, that happened. Time for something roomier" : "a button pops off: this outfit is too tight now";
        }
        popAsk = false;
        // what it does to them
        const float m = (k.mood - 50.f) / 50.f * by(g_moodBy), low = to01(-m), high = to01(m), content = n.t < contentUntil ? 1.f : 0.f;
        const bool walks = n.foot && !n.special;
        // (0.73.68) plainer (the user: "it is there, but I don't really see it working"; the log: acting all the time): slumped 0.13 (was 0.075), upright 0.07 (was 0.035)
        const float leanTo = !walks ? 0.f : n.part > 0 ? (0.13f * low - 0.07f * high) * (0.5f + 0.5f * size) - 0.02f * content * size + 0.20f * trip : 0.f;
        ahead += (leanTo - ahead) * (1.f - std::exp(-dt / (trip > 0 ? 0.10f : 0.9f)));
        const float on = std::min(1.f, n.deb), snug = n.tight * std::min(1.f, g_snug / 100.f);
        const float morning = n.hour >= 5 && n.hour < 12 ? 1.f : 0.f;  // (0.67.0) a bad night shows most before noon
        rate = std::max(0.6f, (1.f - (0.09f * low + 0.05f * diet + 0.03f * hungry + 0.05f * bad * (0.4f + 0.6f * morning)) * on + 0.05f * high * on)  /* (0.73.68: low 9 %, was 5; high 5 %, was 3) */ * (1.f - 0.35f * trip));
        breathUse = std::max(0.8f, 1.f + (0.25f * strain + 0.25f * diet + 0.12f * snug + 0.08f * bad - 0.08f * high) * on);
        breathBack = std::max(0.6f, 1.f - (0.15f * low + 0.18f * bad + 0.10f * hungry) * on + (0.15f * high + 0.15f * content + 0.12f * good) * on);
        firm = 0.3f * snug;
        if (!std::isfinite(ahead + rate + breathUse + breathBack + k.mood + k.strain + k.deficit + regret)) { const Mood fresh; *this = fresh; k = Kept{}; }
    }
};
// How tight an outfit first worn at `from` kilograms is now.
float tightOf(float kg, float from) { return from > 0 && kg > 0 ? Mood::to01((kg - from - 4.f) / 14.f) : 0.f; }

// ---- what strangers say -------------------------------------------------------------------------------------------------
enum When { ANYTIME, WINDED_, EATING_, SITTING_, RUNNING_, DAY_ };  // DAY_: any time, but not at night (0.72.1)
struct Line { When when; const char* text; };
// (0.72.1) The script writer's review (ModDev\npc-reactions\CATALOG.md): the health and breathing lines out, "shirt" to "outfit", the near-repeats swapped.
const Line kJokes[] = {
    {ANYTIME, "Earthquake? Oh. Never mind."}, {ANYTIME, "Somebody widen the sidewalk."}, {ANYTIME, "Leave some food for the rest of us."},
    {DAY_, "I think the sun just went out."}, {ANYTIME, "That outfit is fighting for its life."}, {ANYTIME, "Beep, beep, beep. Wide load."},
    {ANYTIME, "The buffet called. They're closing early."}, {ANYTIME, "You okay there, big stuff?"}, {ANYTIME, "Psst. The salad bar is that way."},
    {WINDED_, "It's a walk, not a marathon."}, {WINDED_, "Taking the scenic route, huh?"}, {WINDED_, "Did the block get longer, or...?"},
    {WINDED_, "Take five. The street's not going anywhere."},
    {EATING_, "Is that a snack or a dare?"}, {EATING_, "Going back for seconds? Thirds?"}, {EATING_, "Slow down, nobody's taking it."},
    {SITTING_, "Pray for that bench."}, {SITTING_, "Good luck getting back up."}, {SITTING_, "That seat never did anything to you."},
    {RUNNING_, "What are you chasing, the ice cream truck?"}, {RUNNING_, "Run! It's coming this way!"}, {RUNNING_, "I felt that from over here."},
};
const Line kKind[] = {
    {ANYTIME, "Love that outfit!"}, {ANYTIME, "Somebody's in a good mood. It shows."}, {ANYTIME, "Now that's confidence."}, {ANYTIME, "That color is perfect on you."},
    {ANYTIME, "You walk like you own the street."}, {ANYTIME, "Whatever you're doing, keep doing it."}, {ANYTIME, "You just made my day better."}, {ANYTIME, "Great smile."},
    {WINDED_, "Take your time, you've got this."}, {WINDED_, "No rush. Nice day for a slow stroll."}, {EATING_, "Ooh, where did you get that?"}, {EATING_, "That smells amazing. Enjoy it."},
    {SITTING_, "Best spot in town, right?"}, {SITTING_, "Comfy? You look it."}, {RUNNING_, "Yes! Keep going!"}, {RUNNING_, "Respect. Seriously."},
};
// (0.72.0) About the clothes and the sweat: written by the team's script writer (ModDev\tight-clothes\lines.md), the borderline ones swapped.
const Line kTightMean[] = {
    {ANYTIME, "Those buttons are working overtime."}, {ANYTIME, "Did that outfit shrink, or did you grow?"},
    {ANYTIME, "Is that outfit from high school?"}, {ANYTIME, "Somebody tell that outfit to hang in there."},
    {ANYTIME, "That outfit is two sizes ago."}, {ANYTIME, "Those seams are doing their best."},
    {SITTING_, "Careful, that seam heard you sit down."}, {SITTING_, "Sit down any harder and that seam's done."},
    {SITTING_, "That waistband just made a little noise."},
    {RUNNING_, "Run any faster and that outfit quits."}, {RUNNING_, "Duck, everybody, those buttons might fly!"},
    {RUNNING_, "That outfit was not built for cardio."},
    {EATING_, "One more bite and that button's history."}, {EATING_, "That button just looked at me nervously."},
};
const Line kTightKind[] = {
    {ANYTIME, "That fit is snug and you own it."}, {ANYTIME, "Not everybody can pull off a fitted look."},
    {ANYTIME, "Tailored to the max. I love it."}, {ANYTIME, "Wearing it like it was made for you."},
    {ANYTIME, "Fitted looks good on you, seriously."},
    {SITTING_, "Even sitting down, you look sharp."}, {SITTING_, "Lounging in style, I see."},
    {RUNNING_, "Look at you go, and still dressed sharp."}, {RUNNING_, "Respect for running in that outfit."},
    {EATING_, "Eat up, you're wearing it well."}, {EATING_, "Good food, good fit, good day."},
    {WINDED_, "Breathe easy, you still look great."},
};
const Line kBurstMean[] = {
    {ANYTIME, "Uh, your seam gave up a while ago."}, {ANYTIME, "You're missing a button, champ."},
    {ANYTIME, "That outfit already threw in the towel."}, {ANYTIME, "That seam is not coming back."},
    {ANYTIME, "Did you lose a fight with your outfit?"}, {ANYTIME, "That button's halfway to the next block."},
    {SITTING_, "Sitting won't fix that seam, buddy."}, {RUNNING_, "You can't outrun that ripped seam."},
    {EATING_, "Eat up, the seam's already gone."}, {WINDED_, "Even your seams are out of breath."},
};
const Line kBurstKind[] = {
    {ANYTIME, "Hey, your seam split, happens to everyone."}, {ANYTIME, "I've got a safety pin if you need one."},
    {ANYTIME, "Honestly, you're carrying that off well."}, {ANYTIME, "Ripped seam and still the best dressed here."},
    {ANYTIME, "There's a tailor nearby, want directions?"}, {ANYTIME, "Happened to me last week, don't worry."},
    {SITTING_, "Sit tight, a tailor fixes that in minutes."}, {RUNNING_, "Keep going, nobody's looking at the seam."},
    {ANYTIME, "Wear it proud. Seams are overrated."}, {EATING_, "Enjoy it. Clothes can be replaced."},
};
const Line kSweatMean[] = {
    {ANYTIME, "Did you just walk out of the ocean?"}, {ANYTIME, "It's hot, but not that hot."},
    {ANYTIME, "Somebody get this person a towel."}, {WINDED_, "You're leaking, my friend."},
    {RUNNING_, "Run faster, you're making puddles."}, {RUNNING_, "Careful, it's raining off you."},
    {EATING_, "Are you sweating from chewing?"}, {SITTING_, "That bench is going to need a mop."},
    {ANYTIME, "Are you melting, or is it me?"},
};
const Line kSweatKind[] = {
    {ANYTIME, "This heat gets everybody, don't worry."}, {ANYTIME, "I've got a cold water if you want it."},
    {WINDED_, "Find some shade, take it easy."}, {SITTING_, "Good call, sitting in the shade."},
    {RUNNING_, "Running in this heat takes guts."}, {EATING_, "Grab a cold drink with that."},
    {ANYTIME, "Hot one today, huh? Hang in there."}, {WINDED_, "Slow down, it's way too hot for rushing."},
};
// (0.72.1) For the moment and the place: the script writer's new lists (CATALOG.md, categories 18-27).
const Line kNightMean[] = {{ANYTIME, "Midnight snack run? I can tell."}, {ANYTIME, "Out this late? Kitchen must be closed."}, {EATING_, "Eating at this hour? Bold."}};
const Line kNightKind[] = {{ANYTIME, "Careful out here this late, okay?"}, {ANYTIME, "Night owls have the best taste."}, {SITTING_, "Nice night for sitting out, right?"}};
const Line kMorningMean[] = {{ANYTIME, "Did the scale win again this morning?"}, {EATING_, "Breakfast number two already?"}};
const Line kMorningKind[] = {{ANYTIME, "Morning! You look well rested."}, {EATING_, "Big breakfast. Smart way to start."}};
const Line kRainMean[] = {{ANYTIME, "Rain's not going to shrink you, pal."}, {RUNNING_, "Running from the rain? It's winning."}};
const Line kRainKind[] = {{ANYTIME, "Nasty weather. Stay dry, okay?"}, {SITTING_, "Good idea, wait it out."}};
const Line kStuffedMean[] = {{ANYTIME, "Food coma, party of one?"}, {EATING_, "Still room in there? Impressive."}};
const Line kStuffedKind[] = {{ANYTIME, "Somebody ate well. Good for you."}, {SITTING_, "Nothing beats a sit after a big meal."}};
const Line kNewMean[] = {{ANYTIME, "New clothes already? Growing fast."}, {ANYTIME, "Bought the next size up, huh?"}};
const Line kNewKind[] = {{ANYTIME, "New look? It suits you."}, {ANYTIME, "Is that new? Fresh off the rack."}, {ANYTIME, "Somebody went shopping. Nice."}};
const Line kAdmire[] = {{ANYTIME, "Looking good, and you know it."}, {ANYTIME, "Okay, somebody's turning heads today."}, {ANYTIME, "I'd buy you dinner. Just saying."},
                        {ANYTIME, "Whoever you're dressed for, lucky them."}, {SITTING_, "Mind if I sit by you? Kidding. Unless?"}};
const Line kBigMean[] = {{ANYTIME, "Is that a person or a parade?"}, {ANYTIME, "Doorways must hate you."}};
const Line kBigKind[] = {{ANYTIME, "You carry it all like royalty."}, {ANYTIME, "You fill a room, in the best way."}};
const Line kEarlyMean[] = {{ANYTIME, "Somebody's been enjoying the holidays."}, {EATING_, "Second helpings suit you, huh?"}};
const Line kEarlyKind[] = {{ANYTIME, "Did you change something? You look good."}, {ANYTIME, "Something's different. I like it."}};
const Line kIndoorsMean[] = {{ANYTIME, "Mind the shelves, big shot."}, {ANYTIME, "Careful, the aisles are narrow."}};
const Line kIndoorsKind[] = {{ANYTIME, "Nice to get out of the heat, huh?"}, {ANYTIME, "Good to be inside today, right?"}};
const Line kCarMean[] = {{ANYTIME, "That car's suspension just flinched."}, {ANYTIME, "Hope that's not your ride. Poor tires."}};
const Line kCarKind[] = {{ANYTIME, "Nice ride. Suits you."}, {ANYTIME, "Love a good car. Love that outfit more."}};
const char* const kRipReact[] = {"Ha! There it goes!", "Was that a button?", "Rrrip! Ha!", "Called it!", "Oh no!", "Oof. You okay?", "Aw, that's rough.",
                                 "Did something just tear?", "Whoa! Was that you?", "Oh, that was loud.", "Yikes. Bad luck."};
const char* const kWedged[] = {"Need a shoehorn?", "Push! You've almost got it!", "That car's a size too small.", "Whoa, the whole car moved.",  // (0.73.1) wedged in a car seat
                               "Need a hand out of there?", "Somebody buy this person a bigger car.", "Ha! It's fighting you!", "Easy, easy, nearly there."};
const char* const kSnickers[] = {"Pfft!", "Ha!", "Oh my god, stop.", "Don't stare!", "You can't say that!", "I'm crying. Ha!", "Did you see that?", "Be nice.",
                                 "Ha, not wrong!", "Stop, I'll laugh!", "Oh, you're terrible."};
const char* const kAside[] = {"Make way!", "Coming through, everybody!", "Whoa, after you.", "Plenty of room. I think.", "Ladies and gentlemen, stand back.", "Excuse ME.",
                              "All yours, go ahead.", "Squeeze by? No, you go.", "Room for one. Barely."};
// Messages: for any time, the night (21-4), the morning (5-10) or a new outfit.
enum MsgWhen { M_ANY, M_NIGHT, M_MORNING, M_NEW };
struct Msg { MsgWhen when; const char* text; };
const Msg kMessagesBad[] = {{M_ANY, "Unknown number: \"saw you outside. the street is still shaking\""}, {M_ANY, "Comment on your photo: \"did the camera need a wider lens?\""},
                            {M_ANY, "Unknown number: \"saw you at the food trucks. all of them?\""}, {M_ANY, "A friend: \"you ate my leftovers, didn't you\""},
                            {M_ANY, "Comment on your photo: \"somebody hide the fries\""}, {M_ANY, "Comment on your photo: \"who ate the photographer?\""},
                            {M_NIGHT, "A friend: \"up late snacking again? i can tell\""}};
const Msg kMessagesGood[] = {{M_ANY, "A friend: \"you looked amazing the other day, no joke\""}, {M_ANY, "Comment on your photo: \"finally somebody who looks like me\""},
                             {M_ANY, "A friend: \"dinner soon? my treat\""}, {M_ANY, "Comment on your photo: \"need that outfit. where is it from?\""},
                             {M_ANY, "A friend: \"brunch this weekend? you pick the place\""}, {M_MORNING, "A friend: \"morning! you up? breakfast's on me\""},
                             {M_NEW, "Comment on your photo: \"that new fit though. yes.\""}};
// One that fits the hour and the outfit, never the one before.
template <size_t N> const char* pickMsg(const Msg (&all)[N], int hour, bool newOutfit, int& last) {
    int fit[N], n = 0;
    for (int i = 0; i < int(N); ++i) {
        const MsgWhen w = all[i].when;
        if (i != last && (w == M_ANY || (w == M_NIGHT && (hour >= 21 || hour < 5)) || (w == M_MORNING && hour >= 5 && hour < 11) || (w == M_NEW && newOutfit))) fit[n++] = i;
    }
    if (!n) return all[0].text;
    last = fit[std::min(n - 1, int(rnd01() * float(n)))];
    return all[last].text;
}
// One of those that fit now (else one for any time), never the one before. -1: none.
template <size_t N> int pickLine(const Line (&all)[N], When now, int last, float die, bool night = false) {
    int fit[N], n = 0;
    for (int pass = 0; pass < 2 && !n; ++pass)
        for (int i = 0; i < int(N); ++i)
            if (i != last && (pass == 0 ? all[i].when == now : all[i].when == ANYTIME || (all[i].when == DAY_ && !night))) fit[n++] = i;
    return n ? fit[std::max(0, std::min(n - 1, int(die * float(n))))] : -1;
}
enum Tone { NOTHING, JOKE, KIND, STARE };
// What somebody who sees them does. jokes, kind, stares: the sliders (percent); part: the stage's share of Max.
Tone toneOf(float jokes, float kind, float stares, float part, float mood, bool newOutfit, When when, float die) {
    const float j = std::max(0.f, jokes) / 100.f * (part > 0 ? 0.25f + 0.5f * part : 0.f) * (when == ANYTIME ? 1.f : 1.5f);
    const float g = std::max(0.f, kind) / 100.f * (0.30f + 0.3f * Mood::to01((mood - 50.f) / 50.f) + (newOutfit ? 0.4f : 0.f));
    const float s = std::max(0.f, stares) / 100.f * (part > 0 ? 0.2f + 0.4f * part : 0.f), all = j + g + s;
    if (all <= 0) return NOTHING;
    const float x = die * std::max(1.f, all);
    return x < j ? JOKE : x < j + g ? KIND : x < all ? STARE : NOTHING;
}

// ---- where the weight goes ------------------------------------------------------------------------------------------------
struct Share { const char* key; float by[5]; };  // evenly, belly, hips and thighs, chest, arms and back; 1: 100 % of the slider in Body Shapes
const Share kFigure[] = {
    {"belly_fat", {0, 0.35f, -0.20f, -0.12f, -0.10f}},     {"belly_round", {0, 0.15f, -0.10f, -0.05f, 0}}, {"love_handles", {0, 0.20f, 0, 0, 0}},
    {"hip_fat", {0, -0.20f, 0.35f, -0.12f, -0.12f}},       {"thigh_fat", {0, -0.20f, 0.30f, -0.10f, -0.05f}}, {"butt_fat", {0, -0.10f, 0.25f, 0, 0}},
    {"calf_fat", {0, 0, 0.12f, 0, 0}},                     {"chest_fat", {0, -0.05f, -0.05f, 0.30f, 0}},   {"breast_size", {0, 0, 0, 0.18f, 0}},
    {"upper_arm_fat", {0, 0, 0, 0.08f, 0.30f}},            {"back_fat", {0, 0, -0.05f, 0.05f, 0.30f}},     {"shoulder_fat", {0, 0, 0, 0, 0.15f}},
    {"forearm_fat", {0, 0, 0, 0, 0.15f}},
};
// How much of it shows: from the kilograms gained since it was chosen.
float figureBy(float kg, float from, int pct) { return from > 0 && kg > 0 ? std::min(1.5f, std::max(0.f, (kg - from) / 20.f)) * pct / 100.f : 0.f; }

// ---- sounds of the body's own, made here: 22050 a second, 16 bit, one channel ------------------------------------------------
enum Noise { GROWL, HICCUP, SIGH, POP, CREAK, RIP, CRACK, PEEL, BURP, GROAN, SCRAPE, NOISES };  // (GROAN, SCRAPE: 0.73.52, furniture)
std::vector<uint8_t> wave(Noise what, float loud) {
    constexpr int kRate = 22050;
    static const float kLong[NOISES] = {1.5f, 0.22f, 1.1f, 0.09f, 0.55f, 0.30f, 0.42f, 0.34f, 0.32f, 0.95f, 0.38f};
    const int n = int(kLong[what] * kRate);
    std::vector<float> x(static_cast<size_t>(n));
    uint32_t seed = 12345u + uint32_t(what) * 7919u;
    auto noise = [&] { seed = seed * 1664525u + 1013904223u; return float(int32_t(seed)) / 2147483648.f; };
    float a = 0, b = 0, ph = 0, top = 1e-6f;
    for (int i = 0; i < n; ++i) {
        const float t = float(i) / kRate, u = t / kLong[what];
        float v = 0;
        if (what == GROWL) {  // bubbles: a low tone that wanders, broken up unevenly
            const float hz = 62.f + 26.f * std::sin(5.1f * t) + 14.f * std::sin(13.7f * t + 1.f);
            ph += hz / kRate, a += (noise() - a) * 0.02f, b += (a - b) * 0.05f;
            const float beat = 0.5f + 0.5f * std::sin(6.2832f * (9.f * t + 1.3f * std::sin(3.3f * t)));
            v = (std::sin(6.2832f * ph) + 0.5f * std::sin(12.566f * ph + 0.6f) + 0.25f * std::sin(18.85f * ph) + 5.f * b) * (0.25f + 0.75f * beat * beat) * std::sin(3.14159f * u);
        } else if (what == HICCUP) {
            const float hz = 330.f + 420.f * u;
            ph += hz / kRate, a += (noise() - a) * 0.3f;
            v = (std::sin(6.2832f * ph) + 0.4f * std::sin(12.566f * ph) + 0.35f * a) * (u < 0.08f ? u / 0.08f : std::exp(-6.f * (u - 0.08f)));
        } else if (what == SIGH) {
            a += (noise() - a) * 0.22f, b += (a - b) * 0.05f;
            v = (a - b) * std::pow(std::max(0.f, std::sin(3.14159f * std::pow(u, 0.6f))), 1.5f);
        } else if (what == CREAK) {  // springs and wood: it sticks and slips, quicker and slower, through two notes
            const float hz = 34.f + 30.f * std::sin(3.14159f * u) + 9.f * std::sin(23.f * t);
            ph += hz / kRate;
            const float slip = ph - std::floor(ph);
            v = std::exp(-7.f * slip) * (std::sin(6.2832f * 620.f * slip / hz) + 0.6f * std::sin(6.2832f * 1130.f * slip / hz + 0.7f)) * std::sin(3.14159f * std::pow(u, 0.7f)) * (0.8f + 0.2f * noise());
        } else if (what == GROAN) {  // (0.73.52) wood under a load: a slow, deep stick and slip that swells and dies away, with a rumble under it
            const float hz = 11.f + 9.f * std::sin(3.14159f * u) + 3.f * std::sin(7.f * t);
            ph += hz / kRate, a += (noise() - a) * 0.05f;
            const float slip = ph - std::floor(ph);
            v = (std::exp(-4.f * slip) * (std::sin(6.2832f * 310.f * slip / hz) + 0.7f * std::sin(6.2832f * 540.f * slip / hz + 0.4f) + 0.3f * std::sin(6.2832f * 980.f * slip / hz)) + 0.8f * a)
                * std::pow(std::max(0.f, std::sin(3.14159f * std::pow(u, 0.6f))), 1.2f);
        } else if (what == SCRAPE) {  // (0.73.52) chair legs over a floor: rough noise in quick catches, slower as it stops
            a += (noise() - a) * 0.5f, b += (a - b) * 0.15f, ph += (95.f - 55.f * u) / kRate;
            const float chat = ph - std::floor(ph);
            v = (a - b) * (0.35f + 0.65f * std::exp(-6.f * chat)) * std::min(1.f, 25.f * u) * std::pow(1.f - u, 1.3f);
        } else if (what == BURP) {  // a rough low tone, falling
            ph += (105.f - 40.f * u + 7.f * noise()) / kRate, a += (noise() - a) * 0.12f;
            const float beat = ph - std::floor(ph);
            v = (std::exp(-4.f * beat) * std::sin(6.2832f * 4.f * beat) + 0.5f * a) * std::pow(std::max(0.f, std::sin(3.14159f * std::pow(u, 0.7f))), 0.8f);
        } else if (what == CRACK) {  // a leg of a chair: two snaps close together, and what falls after them
            a += (noise() - a) * 0.7f, b += (noise() - b) * 0.10f;
            auto snap = [&](float at, float fall) { return t < at ? 0.f : std::exp(-fall * (t - at)); };
            v = a * (snap(0.f, 75.f) + 0.8f * snap(0.055f, 60.f) + 0.35f * snap(0.19f, 40.f) + 0.25f * snap(0.27f, 45.f)) + 1.6f * b * snap(0.06f, 14.f) + 0.6f * std::sin(6.2832f * 410.f * t) * snap(0.f, 45.f);
        } else if (what == PEEL) {  // damp skin off plastic: it lets go in small steps, quicker towards the end
            a += (noise() - a) * 0.45f, b += (a - b) * 0.08f, ph += (38.f + 190.f * u * u) / kRate;
            const float step = ph - std::floor(ph);
            v = (a - b) * std::exp(-6.f * step) * std::min(1.f, 8.f * u) * (0.4f + 0.6f * u) * (u > 0.9f ? (1.f - u) / 0.1f : 1.f);
        } else if (what == RIP) {  // cloth: many small tears
            a += (noise() - a) * 0.75f, b += (a - b) * 0.12f, ph += (70.f + 90.f * u) / kRate;
            const float tear = ph - std::floor(ph);
            v = (a - b) * (0.25f + 0.75f * std::exp(-5.f * tear)) * std::min(1.f, 12.f * u) * (1.f - 0.6f * u) * (u > 0.92f ? (1.f - u) / 0.08f : 1.f);
        } else {
            a += (noise() - a) * 0.6f;
            v = (a + std::sin(6.2832f * 900.f * t * (1.f - 2.f * t))) * std::exp(-60.f * t);
        }
        x[size_t(i)] = v, top = std::max(top, std::fabs(v));
    }
    static const float kPeak[NOISES] = {0.55f, 0.45f, 0.30f, 0.50f, 0.35f, 0.45f, 0.75f, 0.30f, 0.45f, 0.42f, 0.32f};
    std::vector<uint8_t> f(44 + size_t(n) * 2);
    auto put = [&](size_t at, uint32_t v, int bytes) { for (int i = 0; i < bytes; ++i) f[at + size_t(i)] = uint8_t(v >> (8 * i)); };
    memcpy(&f[0], "RIFF", 4), put(4, uint32_t(f.size() - 8), 4), memcpy(&f[8], "WAVEfmt ", 8), put(16, 16, 4), put(20, 1, 2), put(22, 1, 2), put(24, kRate, 4);
    put(28, kRate * 2, 4), put(32, 2, 2), put(34, 16, 2), memcpy(&f[36], "data", 4), put(40, uint32_t(n) * 2, 4);
    const float k = kPeak[what] * std::min(1.f, std::max(0.f, loud)) / top * 32767.f;
    for (int i = 0; i < n; ++i) put(44 + size_t(i) * 2, uint32_t(uint16_t(int16_t(x[size_t(i)] * k))), 2);
    return f;
}
