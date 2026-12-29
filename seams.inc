// Living Large: seam strain, a tight fit, and sweat that soaks in (0.72.0), inside namespace fx, in people.inc before moodTick.
//
// Seam Strain: an outgrown outfit (tight past a quarter) is stretched by what pulls at the cloth: sitting down, getting up with a heave,
// setting off at a sprint, landing, and all the while they sprint, climb, crouch, sit, are stuffed or soaked. Standing, walking and rest ease it.
// Past 60 % a button may go at one of those moments (once an outfit, and it gives some room back); at 100 % a seam rips: the outfit is burst
// until it fits again (it stands open until other clothes go on), and strains no more. Other clothes start from nothing.
// Seam Strain 0: the old way, a button now and then after a stumble (mood.inc).
// Tight Fit Holds Back: climbing, vaulting, jumping, crouching and the first steps of a sprint a little slower (12 % at most). Never stopped.
// A burst outfit lets go of it. Tight Clothes in the Heat: more sweat and heat strain at midday. Tight Clothes on Seats: in and out of a car
// slower, rest on a seat eases the feet less, sitting strains the seams.
// Soaked Through: long sweat soaks the clothes. It shows after the effort is over, makes thighs chafe and seams strain sooner, wears the mood
// down, draws remarks, and long soaked without a drink, breath comes back slower. It dries in the shade of a car or indoors fastest, a swim
// or rain rinses it, a drink cools them.

// (its state is at the top of people.inc, where the saving and the remarks can see it)

const char* const kSelfPopLoves[] = {"a button pops off. More of me to love", "pop! a button's gone. Worth every bite",
                                     "a button flies off. Guess I outgrew it", "there goes a button. A badge of honor"};
const char* const kSelfPopMixed[] = {"a button pops. Okay, maybe that's a sign", "a button gives up. Half proud, half not",
                                     "a button's gone. Well, it was coming", "pop. That was a button, wasn't it"};
const char* const kSelfPopShy[] = {"a button pops. Please, nobody look", "a button's gone. I need to fix this",
                                   "a button flies off. I want to go home", "a button pops. Did everyone hear that?"};
const char* const kSelfRipLoves[] = {"the seam gives out. Time to size up, happily", "riiip. This outfit couldn't keep up",
                                     "a seam splits. Shopping trip, here I come", "the side seam's open. Honestly? Fair"};
const char* const kSelfRipMixed[] = {"a seam rips. Okay, that one I felt", "a seam splits. Funny, and a little not",
                                     "the seam gives. I need new clothes, huh", "a seam rips. Note to self: size up"};
const char* const kSelfRipShy[] = {"a seam rips. Just keep walking", "a seam splits. Everyone saw that",
                                   "the seam's open. I need to change, now", "a seam rips. I wish I could disappear"};
const char* const kSelfTightLoves[] = {"this outfit's snug. I'm filling it out nicely", "these clothes feel tight. Love that for me",
                                       "the buttons are straining. Getting there", "this fit's getting cozy. Shopping soon?"};
const char* const kSelfTightMixed[] = {"this outfit feels tight. Wasn't it new?", "the buttons are straining. Hmm",
                                       "these clothes are getting snug. Again", "tight around the middle. Maybe size up"};
const char* const kSelfTightShy[] = {"this outfit is too tight. Everyone can tell", "the seams are straining. Not here, please",
                                     "these clothes are tight. Should change soon", "it feels tight. Please don't let it go"};
const char* const kSelfSoakLoves[] = {"soaked through. Proof I'm working hard", "drenched. Hot day, still cool",
                                      "soaked. Still looking good, though", "dripping. Vice City suits me anyway"};
const char* const kSelfSoakMixed[] = {"soaked through. This heat is no joke", "drenched again. I need a shower",
                                      "sweat everywhere. Kind of gross, kind of fine", "soaked. Shade, water, now"};
const char* const kSelfSoakShy[] = {"soaked through. Everyone can see it", "drenched. I need to get inside",
                                    "sweat stains. Please don't look", "soaked. Why does this always happen to me"};
const char* selfLine(const char* const (&loves)[4], const char* const (&mixed)[4], const char* const (&shy)[4], int att) {
    const char* const* l = att == LOVES ? loves : att == SELF_CONSCIOUS ? shy : mixed;
    return l[std::min(3, int(rnd01() * 4.f))];
}

// Once an update, after the mood's step. jolt: one of the moments that pull at the cloth happened this update (sitting down, a heave, a
// sprint's start, a landing). sitDown: it was sitting down.
void seamTick(const Ped& me, const Vector3& here, int who, float dt, const Feels& n, Kept& k, bool jolt, bool sitDown, bool sprinting) {
    const int i = moodWho(who);
    Seam& sm = g_seam[i];
    const uint32_t fit = outfitNow();
    if (fit && fit != sm.fit) sm.fit = fit, sm.strain = 0, sm.warned = false;  // other clothes: a fresh start
    const float t = n.tight, over = Mood::to01((t - 0.3f) / 0.7f);
    g_burstNow = n.burst;
    // the fit, eased so nothing changes at once
    const float holdTo = n.burst ? 0.f : Mood::by(g_fitHold) * over, heatTo = Mood::by(g_tightHeat) * t * (n.burst ? 0.5f : 1.f), seatTo = Mood::by(g_tightSeat) * over;
    const float ease = 1.f - std::exp(-dt / 1.5f);
    g_fitHoldNow += (holdTo - g_fitHoldNow) * ease, g_heatTightNow += (heatTo - g_heatTightNow) * ease, g_seatTightNow += (seatTo - g_seatTightNow) * ease;
    const float by = Mood::to01((t - 0.25f) / 0.75f) * Mood::by(g_seamBy) * (g_soak[i] > 60.f ? 1.2f : 1.f) * (n.counts && n.full > 0.85f ? 1.3f : 1.f);
    if (g_seamBy <= 0 || g_snug <= 0 || n.burst || by <= 0 || n.special) { sm.strain = std::max(0.f, sm.strain - 0.05f * dt); return; }
    const bool seated = g_move.seated, sitting = n.foot && seated;
    float up = 0;
    if (n.foot) {
        if (sprinting) up += 0.025f;
        if (g_run.climbing) up += 0.05f;
        if (g_crouched) up += 0.03f;
        if (sitting) up += 0.004f * Mood::by(g_tightSeat);
        if (n.counts && n.full > 0.85f) up += 0.004f;
    }
    const float pull = jolt && n.foot ? (sitDown ? 0.15f * std::max(0.3f, Mood::by(g_tightSeat)) : 0.11f) * by : 0.f;
    const float was = sm.strain;
    sm.strain = up > 0 ? sm.strain + up * by * dt : std::max(0.f, sm.strain - (n.runs || !n.foot ? 0.008f : 0.015f) * dt);
    sm.strain = std::min(1.f, sm.strain + pull);
    static int told = 0;
    if (pull > 0 && told < 80) ++told, logf("seams: %.0f%% -> %.0f%% (tight %.0f%%)", was * 100.f, sm.strain * 100.f, t * 100.f);
    const int att = k.att;
    if (!sm.warned && sm.strain >= 0.75f) {
        sm.warned = true;
        if (on(NOTICES)) newsf(news::TOAST, "Living Large: %s", selfLine(kSelfTightLoves, kSelfTightMixed, kSelfTightShy, att));
    }
    if (pull > 0 && sm.strain >= 0.6f && t > 0.4f && !g_poppedFits[i].count(fit) && rnd01() < 0.35f) {  // a button
        hear(POP), looser(who), g_poppedFits[i].insert(fit), saveMood();
        Mood::add(k, att == LOVES ? -1.f : att == SELF_CONSCIOUS ? -6.f : -3.f, SRC_LOOKS);  // (0.73.1: softer)
        sm.strain = std::max(0.f, sm.strain - 0.25f);
        tips::due(tips::RIP);
        if (on(NOTICES)) newsf(news::TOAST, "Living Large: %s", selfLine(kSelfPopLoves, kSelfPopMixed, kSelfPopShy, att));
        logf("seams: a button pops off (strain now %.0f%%)", sm.strain * 100.f);
        snicker(me, here, Ped{}, 0.9f, 0.8, true);
    } else if (sm.strain >= 1.f && t > 0.5f) {  // the seam
        hear(RIP), gape(), g_burstFits[i].insert(fit), saveMood();
        Mood::add(k, att == LOVES ? -2.f : att == SELF_CONSCIOUS ? -10.f : -5.f, SRC_LOOKS);  // (0.73.1: softer)
        if (g_rumble > 0) PAD::SET_CONTROL_SHAKE(0, 260, 140);
        sm.strain = 0.3f;
        tips::due(tips::RIP);
        if (on(NOTICES)) newsf(news::TOAST, "Living Large: %s. Change clothes to mend it", selfLine(kSelfRipLoves, kSelfRipMixed, kSelfRipShy, att));
        logf("seams: a seam rips: this outfit is burst until other clothes go on (then it is mended) or it fits again");
        snicker(me, here, Ped{}, 1.0f, 0.6, true);
    }
}

// Once an update. inCar: in a vehicle. Returns nothing; fills g_soak, g_soakNow, g_thirst.
void soakTick(const Ped& me, int who, float dt, const Feels& n, Kept& k, bool swim) {
    const int i = moodWho(who);
    float& s = g_soak[i];
    static double lookAt = 0, saidAt = -1e9, drank = -1e9;
    static bool inside = false, inCar = false;
    static float rain = 0;
    if (g_now >= lookAt) {
        lookAt = g_now + 2.0;
        inside = INTERIOR::GET_INTERIOR_FROM_ENTITY(me) != 0, inCar = PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE) != FALSE;
        const float r = MISC::GET_RAIN_LEVEL();
        rain = std::isfinite(r) && r > 0.f && r <= 1.5f ? r : 0.f;
        static bool saidRain = false;
        if (rain > 0.05f && !saidRain) saidRain = true, logf("soak: the game says it rains (%.2f): rain rinses the sweat outdoors", rain);
    }
    g_insideNow = inside, g_rainNow = inCar ? 0.f : rain;
    if (g_soakBy <= 0) { s = 0, g_soakNow = 0, g_thirst = 0; return; }
    const float was = s;
    if ((swim || (!inside && !inCar && rain > 0.3f)) && s > 40.f) {  // (0.73.1) rinsed off: refreshing
        static double at = -1e9;
        if (g_now - at > 300.0) at = g_now, Mood::add(k, 4.f * Mood::liftBy(k), SRC_REST), logf("soak: rinsed off (%s): refreshing", swim ? "a swim" : "the rain");
    }
    if (swim) s = 0;
    else if (n.sweat > 50.f) s = std::min(100.f, s + (n.sweat - 50.f) / 50.f * 1.2f * Mood::by(g_soakBy) * dt);  // soaked through in about 1.5 minutes of hard effort
    else s = std::max(0.f, s - dt * (inside || inCar ? 0.6f : n.comfy ? 0.5f : 0.25f));  // dry: about 7 minutes outdoors, 3 indoors or in a car
    if (!inside && !inCar && rain > 0.3f) s = std::max(0.f, s - 1.5f * dt);
    if (g_drankAt > drank) {
        if (s > 40.f || g_thirst > 0.3f) Mood::add(k, 3.f * Mood::liftBy(k), SRC_FOOD);  // (0.73.1) a cold drink when soaked or thirsty: it hits the spot
        drank = g_drankAt, s = std::max(0.f, s - 25.f), g_thirst = 0;
        logf("soak: a drink: soaked %.0f%% now, thirst gone", s);
    }
    if (s > 60.f) g_thirst = std::min(1.f, g_thirst + dt / 180.f);
    else if (s < 20.f) g_thirst = std::max(0.f, g_thirst - dt / 300.f);
    if (was < 70.f && s >= 70.f && g_now - saidAt > 900.0) {
        saidAt = g_now;
        if (k.att == SELF_CONSCIOUS) Mood::add(k, -3.f, SRC_LOOKS);
        tips::due(tips::SOAK);
        if (on(NOTICES)) newsf(news::TOAST, "Living Large: %s", selfLine(kSelfSoakLoves, kSelfSoakMixed, kSelfSoakShy, k.att));
        logf("soak: soaked through (%.0f%%)", s);
    }
    g_soakNow = s;
}
// The outfit now, for the menu.
void txtOutfit(void*, char* o, uint32_t n) {
    const int i = moodWho(g_run.who >= 0 ? g_run.who : LUCIA);
    if (g_snug <= 0) return (void)snprintf(o, n, "Tight Clothes is off");
    snprintf(o, n, "tight %.0f%%, seams %.0f%%%s%s; sweat soaked in %.0f%%%s", g_tight * 100.f, g_seam[i].strain * 100.f,
             g_poppedFits[i].count(outfitNow()) ? ", a button gone" : "", g_burstNow ? ", a seam open (change clothes to mend it)" : "", g_soak[i], g_thirst > 0.5f ? ", thirsty" : "");
}
