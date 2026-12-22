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
enum Src { SRC_FOOD, SRC_PEOPLE, SRC_BODY, SRC_REST, SRC_ACTIVE, SRC_LOOKS, SRC_OTHER, SRCS };
const char* const kSrcName[SRCS] = {"food", "people", "the body", "rest and sleep", "activity", "looks and size", "settling, and the rest"};
enum Attitude { LOVES, MIXED, SELF_CONSCIOUS };
int g_att[2] = {MIXED, MIXED};  // Feelings About Gaining, Jason and Lucia (moodWho order)
struct Kept {  // (kept in mood.ini, per character)
    float mood = 55, day = 0, strain = 0, deficit = 0; uint32_t fav = 0; bool badNight = false;
    float sleep = 65;               // (0.67.0) last night's quality
    double wokeAt = -1e9;           // when (g_now), not kept: after a load the night is half worn off
    float pull[SRCS] = {};          // what moved the mood lately, fading over a quarter of an hour; not kept
    int att = MIXED;                // Feelings About Gaining, filled in by people.inc each update
};

struct Feels {
    double t = 0;
    float dt = 0, part = 0, deb = 0, full = 0.5f, breath = 0, sore = 0, tight = 0;  // breath: used, 0-100; tight: the clothes, 0-1
    bool counts = false;                   // Weight and Calories is on: full is known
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
        h.day = k.day, h.tight = -10.f * tight * (k.att == LOVES ? 0.5f : k.att == SELF_CONSCIOUS ? 1.4f : 1.f), h.strain = -0.10f * k.strain, h.diet = -14.f * diet;
        h.sleep = 5.f * goodSleep(k, now) - 6.f * badSleep(k, now);
        h.size = part > 0 ? (k.att == LOVES ? 4.f : k.att == SELF_CONSCIOUS ? -6.f : 0.f) * part : 0.f;
        h.all = 55.f + h.day + h.tight + h.strain + h.diet + h.sleep + h.size;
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
    static float hurtBy(const Kept& k, double now) { return (k.att == LOVES ? 0.6f : k.att == SELF_CONSCIOUS ? 1.4f : 1.f) * (1.f + 0.3f * badSleep(k, now)); }
    static float liftBy(const Kept& k) { return k.att == LOVES ? 1.3f : k.att == SELF_CONSCIOUS ? 0.85f : 1.f; }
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
            regret = std::min(16.f, regret + 10.f * big), regretAt = t + 240.0;
        } else add(k, (again >= 2 && !isFav ? 0.5f : 2.f) * big, SRC_FOOD);  // (the same thing again and again: little joy in it)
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
    static void dayOver(Kept& k, float eaten, float used, float minutes, float part, float r0, float r1) {
        k.day = (r0 + r1 - 1.f) * 12.f;
        const float over = used > 0 ? (eaten - used) / used : 0.f;
        k.strain = std::min(100.f, std::max(0.f, k.strain + (part > 0 ? 1.f + 4.f * part : -5.f) + 3.f * to01(over) - std::min(9.f, 0.9f * minutes)));
    }
    // Calories used over some time: more used than eaten adds up.
    static void lived(Kept& k, float used) { if (std::isfinite(used)) k.deficit = std::min(6000.f, k.deficit + std::max(0.f, used)); }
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
        add(k, (home - k.mood) * (1.f - std::exp(-dt / 600.f)), SRC_OTHER);  // (the page shows its parts)
        add(k, dt * ((n.winded ? -0.10f : 0.f) + (n.sore > 60.f ? -0.02f : 0.f) - 0.02f * hungry + (n.full > 0.97f && n.counts ? -0.03f : 0.f) + (n.sweat > 60.f ? -0.015f : 0.f)), SRC_BODY);
        add(k, dt * ((n.comfy ? 0.05f : 0.f) + (n.home && n.foot ? 0.01f : 0.f)), SRC_REST);
        if (n.runs && !n.winded) add(k, dt * 0.02f, SRC_ACTIVE);
        if (regretAt >= 0 && n.t >= regretAt) {
            add(k, -regret, SRC_FOOD);
            if (regret > 4.f) say = "the comfort food is wearing off, and it feels worse than before";
            regret = 0, regretAt = -1;
        }
        // cravings
        if (g_crave > 0 && n.counts && n.part > 0) {
            if (craveNext < 0) craveNext = n.t + 400.0 + 900.0 * r[0];
            if (craveUntil >= 0 && n.t >= craveUntil) craveUntil = -1, craveNext = n.t + (700.0 + 900.0 * r[1]) / by(g_crave), add(k, -5.f, SRC_FOOD);
            else if (craveUntil < 0 && n.t >= craveNext && n.full < 0.7f) craveUntil = n.t + 480.0, craveSaid = false, pickCraving(k.fav != 0, n.hour, r[2], r[3]), say = "@crave";
            else if (craveUntil >= 0 && !craveSaid && craveUntil - n.t < 210.0) craveSaid = true, add(k, -2.f, SRC_FOOD), say = "@still";
            else if (craveUntil < 0 && (k.mood < 40.f || diet > 0)) craveNext -= dt;  // (twice as soon)
            if (craveUntil < 0 && n.craveMore > 1.f) craveNext -= dt * std::min(2.f, n.craveMore - 1.f);
            if (craveUntil < 0 && bad > 0) craveNext -= dt * 0.5f * bad;  // (0.67.0) tired: wants something more often
        } else craveUntil = -1;
        // hunger
        if (n.counts && n.full < 0.08f && n.foot && n.part > 0) {
            if (growlNext <= 0 || growlNext > n.t + 400.0) growlNext = n.t + 20.0 + 60.0 * r[1];
            if (n.t >= growlNext) growlNext = n.t + 70.0 + 160.0 * r[1], growl = true, knock = 0.25f * size;
            if (n.full < 0.02f && n.t - saidHungry > 900.0) saidHungry = n.t, say = diet > 0.3f ? "a crash diet: weak and irritable. Eat something" : "an empty stomach";
        } else growlNext = 0;
        // the long run: the heart races after effort
        const float strain = to01((k.strain - 35.f) / 65.f) * by(g_health);
        if (strain > 0.35f && n.breath > 80.f && n.t >= dizzyNext && chance(strain / 45.f, r[2])) dizzyNext = n.t + 300.0, dizzy = true, say = "a racing heart: slow down. More effort and lighter days would help";
        // a stumble: running on with hardly any breath left
        if (g_stumble > 0 && n.runs && n.foot && !n.special && n.deb > 0 && n.breath > 75.f && n.t - tripAt > 12.0 &&
            chance(by(g_stumble) * std::min(1.f, n.deb) * (1.f + n.sore / 100.f) * (1.f + bad + 0.5f * to01(-tone(k))) / 25.f, r[3]))
            tripAt = n.t, tripped = true, knock = 0.6f * size;
        const float ago = float(n.t - tripAt), trip = ago >= 0 && ago < 1.1f ? std::sin(3.14159265f * ago / 1.1f) : 0.f;
        // a button
        if (g_snug > 0 && !n.burst && n.tight > 0.6f && n.t >= popNext && (tripped || popAsk)) {
            popNext = n.t + 30.0;
            if (r[0] < 0.25f * by(g_snug)) pop = true, popNext = n.t + 600.0, add(k, k.att == LOVES ? -3.f : k.att == SELF_CONSCIOUS ? -10.f : -7.f, SRC_LOOKS),
                                           say = k.att == LOVES ? "a button pops off. Well, that happened. Time for something roomier" : "a button pops off: this outfit is too tight now";
        }
        popAsk = false;
        // what it does to them
        const float m = (k.mood - 50.f) / 50.f * by(g_moodBy), low = to01(-m), high = to01(m), content = n.t < contentUntil ? 1.f : 0.f;
        const bool walks = n.foot && !n.special;
        const float leanTo = !walks ? 0.f : n.part > 0 ? (0.075f * low - 0.035f * high) * (0.5f + 0.5f * size) - 0.02f * content * size + 0.20f * trip : 0.f;
        ahead += (leanTo - ahead) * (1.f - std::exp(-dt / (trip > 0 ? 0.10f : 0.9f)));
        const float on = std::min(1.f, n.deb), snug = n.tight * std::min(1.f, g_snug / 100.f);
        const float morning = n.hour >= 5 && n.hour < 12 ? 1.f : 0.f;  // (0.67.0) a bad night shows most before noon
        rate = std::max(0.6f, (1.f - (0.05f * low + 0.05f * diet + 0.03f * hungry + 0.05f * bad * (0.4f + 0.6f * morning)) * on + 0.03f * high * on) * (1.f - 0.35f * trip));
        breathUse = std::max(0.8f, 1.f + (0.25f * strain + 0.25f * diet + 0.12f * snug + 0.08f * bad - 0.08f * high) * on);
        breathBack = std::max(0.6f, 1.f - (0.15f * low + 0.18f * bad + 0.10f * hungry) * on + (0.15f * high + 0.15f * content + 0.12f * good) * on);
        firm = 0.3f * snug;
        if (!std::isfinite(ahead + rate + breathUse + breathBack + k.mood + k.strain + k.deficit + regret)) { const Mood fresh; *this = fresh; k = Kept{}; }
    }
};
// How tight an outfit first worn at `from` kilograms is now.
float tightOf(float kg, float from) { return from > 0 && kg > 0 ? Mood::to01((kg - from - 4.f) / 14.f) : 0.f; }

// ---- what strangers say -------------------------------------------------------------------------------------------------
enum When { ANYTIME, WINDED_, EATING_, SITTING_, RUNNING_ };
struct Line { When when; const char* text; };
const Line kJokes[] = {
    {ANYTIME, "Earthquake? Oh. Never mind."}, {ANYTIME, "Somebody widen the sidewalk."}, {ANYTIME, "Leave some food for the rest of us."},
    {ANYTIME, "I think the sun just went out."}, {ANYTIME, "That shirt is fighting for its life."}, {ANYTIME, "Beep, beep, beep. Wide load."},
    {ANYTIME, "The buffet called. They're closing early."}, {ANYTIME, "You okay there, big stuff?"}, {ANYTIME, "Hey, you dropped your salad. Just kidding."},
    {WINDED_, "It's a walk, not a marathon."}, {WINDED_, "Should I call somebody?"}, {WINDED_, "The stairs won, huh?"}, {WINDED_, "Breathe. In, then out."},
    {EATING_, "Is that a snack or a dare?"}, {EATING_, "Going back for seconds? Thirds?"}, {EATING_, "Slow down, nobody's taking it."},
    {SITTING_, "Pray for that bench."}, {SITTING_, "Good luck getting back up."}, {SITTING_, "That seat never did anything to you."},
    {RUNNING_, "What are you chasing, the ice cream truck?"}, {RUNNING_, "Run! It's coming this way!"}, {RUNNING_, "I felt that from over here."},
};
const Line kKind[] = {
    {ANYTIME, "Love that outfit!"}, {ANYTIME, "You look great today."}, {ANYTIME, "Now that's confidence."}, {ANYTIME, "That color is perfect on you."},
    {ANYTIME, "You've got style."}, {ANYTIME, "Whatever you're doing, keep doing it."}, {ANYTIME, "You just made my day better."}, {ANYTIME, "Great smile."},
    {WINDED_, "Take your time, you've got this."}, {WINDED_, "Need some water?"}, {EATING_, "Ooh, where did you get that?"}, {EATING_, "Good choice. That place is the best."},
    {SITTING_, "Best spot in town, right?"}, {SITTING_, "Comfy? You look it."}, {RUNNING_, "Yes! Keep going!"}, {RUNNING_, "Respect. Seriously."},
};
const char* const kSnickers[] = {"Pfft!", "Ha!", "Oh my god, stop.", "Don't stare!", "You can't say that!", "I can't breathe. Ha!", "Did you see that?", "Be nice."};
const char* const kAside[] = {"Make way!", "Coming through, everybody!", "Whoa, after you.", "Plenty of room. I think.", "Ladies and gentlemen, stand back.", "Excuse ME."};
const char* const kMessagesBad[] = {"Unknown number: \"saw you outside. the street is still shaking\"", "Comment on your photo: \"did the camera need a wider lens?\"",
                                    "Clinic: \"Reminder: your check-up is overdue.\"", "A friend: \"you sounded out of breath on the phone. you ok?\"",
                                    "Comment on your photo: \"somebody hide the fries\""};
const char* const kMessagesGood[] = {"A friend: \"you looked amazing the other day, no joke\"", "Comment on your photo: \"finally somebody who looks like me\"",
                                     "A friend: \"dinner soon? my treat\"", "Comment on your photo: \"need that outfit. where is it from?\""};
// One of those that fit now (else one for any time), never the one before. -1: none.
template <size_t N> int pickLine(const Line (&all)[N], When now, int last, float die) {
    int fit[N], n = 0;
    for (int pass = 0; pass < 2 && !n; ++pass)
        for (int i = 0; i < int(N); ++i)
            if (i != last && all[i].when == (pass == 0 ? now : ANYTIME)) fit[n++] = i;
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
enum Noise { GROWL, HICCUP, SIGH, POP, CREAK, RIP, CRACK, PEEL, BURP, NOISES };
std::vector<uint8_t> wave(Noise what, float loud) {
    constexpr int kRate = 22050;
    static const float kLong[NOISES] = {1.5f, 0.22f, 1.1f, 0.09f, 0.55f, 0.30f, 0.42f, 0.34f, 0.32f};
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
    static const float kPeak[NOISES] = {0.55f, 0.45f, 0.30f, 0.50f, 0.35f, 0.45f, 0.75f, 0.30f, 0.45f};
    std::vector<uint8_t> f(44 + size_t(n) * 2);
    auto put = [&](size_t at, uint32_t v, int bytes) { for (int i = 0; i < bytes; ++i) f[at + size_t(i)] = uint8_t(v >> (8 * i)); };
    memcpy(&f[0], "RIFF", 4), put(4, uint32_t(f.size() - 8), 4), memcpy(&f[8], "WAVEfmt ", 8), put(16, 16, 4), put(20, 1, 2), put(22, 1, 2), put(24, kRate, 4);
    put(28, kRate * 2, 4), put(32, 2, 2), put(34, 16, 2), memcpy(&f[36], "data", 4), put(40, uint32_t(n) * 2, 4);
    const float k = kPeak[what] * std::min(1.f, std::max(0.f, loud)) / top * 32767.f;
    for (int i = 0; i < n; ++i) put(44 + size_t(i) * 2, uint32_t(uint16_t(int16_t(x[size_t(i)] * k))), 2);
    return f;
}
