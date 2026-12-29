// Living Large: the weight in every movement (0.36.0), inside namespace fx. Only arithmetic: what is going on goes in (Now), what to do about it
// comes out, so that it can be tried outside the game; effects.inc asks the game and carries it out. Nothing here ever takes walking or running away.
//   momentum     the body stays behind as they set off, goes on as they stop, sways out of a turn
//   steps        each foot that comes down sends a small knock up through the soft body (and the pad, when running or on stairs)
//   stairs       up: slower, more breath, leaning into it; down: careful, leaning back
//   effort       getting up from a seat or the ground, climbing: a heave, a few heavy breaths
//   sore         feet and back, over the distance walked; sitting takes it away, a night's sleep all of it
//   chafe        thighs, by walking hot or sweaty; a wider, slower walk; a swim takes it away quickly
//   hiccups      for a while after eating more than fits
//   a full belly from half full on it is carried: leaning back, a wider and slower walk, shorter breaths; the belly itself firmer (living_large.cpp)
int g_landing = 100, g_softArms = 100;  // 0.51.0
int g_standBy = 100;  // (0.53.0) Tired of Standing
int g_sweatBy = 100;  // (0.53.0) Sweat Buildup: how fast it comes, not how much
int g_byFore = 100;  // (0.73.74) Arms Into the Belly
int g_byBounce = 100, g_byCurve = 100, g_momentum = 100, g_stepKnock = 50, g_rumble = 40, g_stairs = 100, g_settle = 100, g_lap = 100, g_give = 100, g_bySides = 100, g_byChest = 100, g_byArms = 100, g_byLegs = 100, g_byWall = 100, g_byBack = 100, g_byLie = 100, g_byFall = 100, g_byWheel = 100, g_byPeople = 100, g_byFold = 100, g_effort = 100, g_effortSound = 0, g_soreBy = 100, g_chafeBy = 100, g_hiccup = 100, g_dance = 100, g_fullBy = 100;
struct Tired { float sore = 0, chafe = 0, deep = 0; };  // (deep: the worst of it since they slept: a rest takes only the top off)
// (0.73.59) Sore feet builds half as fast as before, from everything that builds it (jogging, running, standing long, a squeeze). A seat
// takes it down to below where it shows in the walk (the hobble starts at 15) in about four minutes; sleep still takes all of it. Before,
// a seat left a third of the day's worst, and one long jog had her hobbling for the rest of the game's day. The user: "Sore builds 1x slower".
constexpr float kSoreBuild = 0.5f, kSoreLeft = 14.f;
inline float soreFloor(const Tired& w) { return std::min(kSoreLeft, 0.35f * w.deep); }
Tired g_tired[2];  // Jason, Lucia (kept in lifestyle.ini)

struct Now {
    double t = 0;
    float dt = 0, part = 0, deb = 0;       // part: the stage's share of Max; deb: the debuffs' strength
    float at[3] = {}, fwd[2] = {0, 1};     // where they are, and which way they face
    bool foot = false, special = false, swim = false, run = false, sprint = false, aims = false, climbs = false, rests = false;  // rests: sitting, lying, in a vehicle
    bool hot = false;                      // the heat, or sweat
    bool gapOk = false; float gap = 0;     // how far the right foot is ahead of the left
    int landed = 0;                        // a foot came down since the last update: 1 the right, -1 the left (0.50.5)
    bool cover = false;                    // crouched in cover (0.50.5)
    bool ride = false;                     // resting in a vehicle: it eases the feet less than a real seat
    float sit = 0;                         // 0 standing, 1 seated: by the body itself
    float full = 0;                        // the stomach, 1: what fits
};
struct Move {
    // out: every update
    float rate = 1, waddle = 1, ahead = 0, side = 0, heave = 0, breathUp = 0;  // times the pace, times the waddle; leans (radians); 0-1; share of a sprint's breath
    // out: this update only
    float rock[2] = {}, rockV[2] = {};  // the weight that comes after (0.38.0): the torso on a soft spring, ahead and to the right (radians)
    // (0.50.8) momentum on its own, slower spring. load: how fast the weight itself goes, always a little behind the legs; catchAt: a hard stop is caught then
    float mass[2] = {}, massV[2] = {}, load[2] = {}, caught[2] = {}; double catchAt = -1; bool fast = false;
    float launch = 0, hitch = 0, hitchTo = 0, pulse[2] = {};        // still getting the weight going, 0-1; the pace taken off by the last step
    float stance = 0, onStairs = 0, hurts = 0;  // legs apart (radians each); going up now, 0-1; how sore it feels, 0-1
    float carry = 0;  // how full the belly feels, 0-1, eased
    float knock = 0, knockUp = 0, cost = 0; int pad = 0; int planted = 0; bool passed = false;  // (planted: 1 the right foot, -1 the left; passed: one leg by the other)
    bool sound = false, sat = false, stood = false; const char* say = nullptr;  // (stood, 0.73.52: up from a seat, for one step)
    // kept
    bool known = false;
    float was[3] = {}, v[3] = {}, a[2] = {}, slope = 0, gapWas = 0, sitWas = 0, fullWas = 0;
    int dir = 0;
    double passAt = -10; int passSide = 0;
    double stepAt = -10, satSince = -1, heavedAt = -100, hicUntil = -1, hicNext = 0;
    bool seated = false, climbed = false, hicDone = false, soreSaid = false, chafeSaid = false;
    // the rocking as it is shown: however hard the stop, it ends softly
    float rockAhead() const { return 0.30f * std::tanh((rock[0] + mass[0]) / 0.30f); }
    float rockSide() const { return 0.21f * std::tanh((rock[1] + mass[1]) / 0.21f); }
    static float to01(float x) { return std::min(1.f, std::max(0.f, x)); }

    void step(const Now& n, Tired& w, float rnd) {
        knock = knockUp = cost = 0, pad = planted = 0, passed = false, sound = sat = stood = false, say = nullptr;
        const float dt = std::min(0.1f, n.dt), size = n.part > 0 ? 0.35f + 0.65f * n.part : 0.f;
        if (dt <= 0) return;
        auto near_ = [&](float tau) { return 1.f - std::exp(-dt / tau); };
        // how they move
        float go[3] = {};
        const float dx = n.at[0] - was[0], dy = n.at[1] - was[1], dz = n.at[2] - was[2];
        const bool jumped = !known || !std::isfinite(dx + dy + dz) || dx * dx + dy * dy + dz * dz > 25.f * dt * dt * 100.f;  // (over 50 m/s: put somewhere else)
        if (!jumped) go[0] = dx / dt, go[1] = dy / dt, go[2] = dz / dt;
        for (int i = 0; i < 3; ++i) was[i] = n.at[i];
        if (jumped) { v[0] = v[1] = v[2] = a[0] = a[1] = 0; known = true; }
        const bool walks = n.foot && !n.special && !n.swim;
        for (int i = 0; i < 3; ++i) {
            const float b = v[i];
            v[i] += (go[i] - v[i]) * near_(0.12f);
            if (i < 2) a[i] += (std::min(8.f, std::max(-8.f, (v[i] - b) / dt)) * (walks && !jumped ? 1.f : 0.f) - a[i]) * near_(0.12f);
        }
        const float flat = std::sqrt(v[0] * v[0] + v[1] * v[1]), fl = std::sqrt(n.fwd[0] * n.fwd[0] + n.fwd[1] * n.fwd[1]);
        const float f[2] = {fl > 0.1f ? n.fwd[0] / fl : 0.f, fl > 0.1f ? n.fwd[1] / fl : 0.f};
        float leanTo = 0, sideTo = 0;
        // Momentum: the torso hangs back as the legs set off, goes on as they stop, swings out of a turn, then rocks until it is at rest. And the weight
        // takes a moment to get going: a slow first second, and again after a hard turn.
        const float mo = size * g_momentum / 100.f, right = a[0] * f[1] - a[1] * f[0];
        const bool rocks = walks && !n.aims;
        // (0.50.8) By how far the weight is behind the legs, not by the push itself: the push is over in a third of a second, inside the game's own start
        // and stop, and nobody saw it. The weight takes about a second to follow, so the lean comes later, stays, and dies away slowly.
        float kick[2] = {}, massTo[2] = {};
        for (int i = 0; i < 2; ++i) load[i] = walks && !jumped ? load[i] + (v[i] - load[i]) * near_(1.00f) : v[i];
        if (rocks) {
            const float bx = load[0] - v[0], by = load[1] - v[1], ahead_ = bx * f[0] + by * f[1], right_ = bx * f[1] - by * f[0];
            massTo[0] = 0.095f * mo * (ahead_ < 0 ? 0.70f * ahead_ : ahead_), massTo[1] = 0.070f * mo * right_;  // (setting off: less, leaning back at a run looks odd)
            for (float& x : massTo) x = 0.27f * std::tanh(x / 0.27f);
            // A hard stop from a run: what comes on is caught a moment later, a second, smaller lurch and a jolt through the soft body.
            const float gone = std::sqrt(bx * bx + by * by);
            if (flat > 2.4f) fast = true;
            if (fast && flat < 0.7f) {
                fast = false;
                if (gone > 1.0f && mo > 0) catchAt = n.t + 0.38, caught[0] = 0.32f * std::min(1.f, mo) * std::min(1.f, gone / 2.5f), caught[1] = (passSide < 0 ? -0.4f : 0.4f) * caught[0];
            }
            if (catchAt >= 0 && n.t >= catchAt) {
                catchAt = -1;
                if (flat < 1.2f) massV[0] += caught[0], massV[1] += caught[1], knock = std::max(knock, 0.9f * caught[0]);
            }
        } else catchAt = -1, fast = false;
        if (walks && flat < 0.35f) launch = 1.f;
        else if (walks) launch = std::max(launch * std::exp(-dt / 0.8f), 0.7f * to01((std::fabs(right) - 4.f) / 4.f));
        else launch = 0;
        // stairs and slopes
        {
            const float g = flat > 0.5f ? v[2] / flat : 0.f, to = !walks || flat <= 0.4f ? 0.f : g > 0 ? to01((g - 0.12f) / 0.25f) : -to01((-g - 0.12f) / 0.25f);
            slope += (to - slope) * near_(0.3f);
        }
        const float st = n.deb > 0 ? g_stairs / 100.f : 0.f, up = std::max(0.f, slope), down = std::max(0.f, -slope);
        breathUp = 0.45f * up * st, rate = 1.f - std::min(0.50f, (0.32f * up + 0.20f * down) * std::min(1.2f, n.deb) * st);
        rate *= 1.f - std::min(0.25f, 0.16f * mo) * launch, onStairs = up * std::min(1.f, st);
        leanTo += std::min(0.28f, 0.17f * up * size * st) - std::min(0.16f, 0.09f * down * size * st);
        // how sore and chafed it feels
        const float deb1 = std::min(1.f, n.deb), mild = n.deb > 0 ? 1.f : 0.f;
        // (0.73.63) Balanced (the user: "Feet soreness is very OP"): it shows from 30 % (was 15 %, so a short jog already hobbled her), reaches
        // its full look at 90 %, and slows her far less: at most 12 % off the pace (was 28 %) and a short catch at each step (was up to a third
        // of the step stopped dead). The look (bent, a hand on the back) keeps its strength.
        const float so = mild * std::min(1.4f, to01((w.sore - 30.f) / 60.f) * (0.4f + 0.6f * std::min(2.f, g_soreBy / 100.f)) * (g_soreBy > 0 ? 1.f : 0.f));
        const float ch = mild * std::min(1.4f, to01((w.chafe - 15.f) / 70.f) * (0.4f + 0.6f * std::min(2.f, g_chafeBy / 100.f)) * (g_chafeBy > 0 ? 1.f : 0.f));
        hurts = std::min(1.f, so);
        hitchTo *= std::exp(-dt / 0.28f), hitch += (hitchTo - hitch) * near_(0.12f);  // (0.40.0: in and out; at once, the leg behind stopped dead at each step)
        // steps
        if (n.gapOk) {
            if (const int by = n.gap > 0.04f ? 1 : n.gap < -0.04f ? -1 : 0; by && by != passSide) {
                passed = passSide != 0 && walks && flat > 0.6f && n.t - passAt > 0.18;
                passSide = by, passAt = n.t;
            }
        }
        // (0.50.5) A foot really down: lifted and landed again (steps.inc), while they go somewhere. Until 0.50.4 the feet changing places counted,
        // so feet sliding about on the spot (in cover, turning, shifting their weight) knocked the body too.
        if (n.landed && walks && !n.cover && flat > 0.6f && n.t - stepAt > 0.2 && n.part > 0) {
            stepAt = n.t;
            const float hard = (n.sprint ? 0.42f : n.run ? 0.30f : 0.13f) * (1.f + 0.8f * up + 1.5f * down);
            knock = hard * size * g_stepKnock / 100.f;
            // Up a stair the body is heaved over the foot that stands; down, it drops onto it. Sore feet: it gives way at once, the left one worse.
            planted = n.landed;
            const float foot = float(planted), climb = size * st, fast = n.run || n.sprint ? 0.5f : 1.f;
            kick[1] += foot * (0.55f * up + 0.35f * down) * climb + foot * 0.20f * so * fast;
            kick[0] += (0.60f * up - 0.40f * down) * climb + 0.16f * so * fast;
            hitchTo = std::min(0.28f, std::min(0.22f, 0.16f * (up + down) * st * deb1) + (foot < 0 ? 0.08f : 0.03f) * so);
            if (n.run || n.sprint || std::fabs(slope) > 0.3f) pad = int(255.f * 0.45f * size * (n.sprint ? 1.f : 0.7f) * std::min(1.f, g_rumble / 100.f));
        }
        // sitting down and getting up
        if (!seated && n.sit > 0.6f) seated = true, satSince = n.t, sat = true;
        bool heaves = false;
        if (seated && n.sit < 0.3f) seated = false, stood = true, heaves = n.t - satSince > 1.0;  // (0.73.68: after a second seated, was 1.5)
        if (climbed && !n.climbs) heaves = true;
        climbed = n.climbs;
        heave *= std::exp(-dt / 2.2f);  // (0.73.68: 2.2 s, was 1.6. The user: "Isn't really apparent in some cases")
        if (heaves && n.deb > 0 && g_effort > 0 && !n.swim && n.t - heavedAt > 4.0) {
            heavedAt = n.t, heave = 1.f, cost = 5.f * n.deb * g_effort / 100.f, sound = true, knock = std::max(knock, 0.35f * size);
        }
        const float hv = heave * std::min(1.f, n.deb) * g_effort / 100.f;
        leanTo += 0.14f * hv, rate *= 1.f - std::min(0.5f, 0.40f * hv);  // (0.73.68: leans 0.14, was 0.08; up to 40 % slower, was 28)
        // Sore feet and back, chafing (0.38.0: much sooner, and they last; 0.73.59: half as fast): about 1.3 km of jogging at Max, five at the first
        // stage. A seat takes four minutes for all of it, down to below the hobble; only a night's sleep takes the rest.
        const float metres = walks ? std::min(1.f, flat * dt) : 0.f;
        const bool still = flat < 0.3f;
        if (n.deb > 0 && g_soreBy > 0) {
            const float by = g_soreBy / 100.f;
            // (0.73.4) walking no longer makes them sore: jogging and running only, as before (standing long: Tired of Standing)
            const bool hurries = n.run || n.sprint;
            if (hurries) w.sore += kSoreBuild * by * metres * (n.sprint ? 1.8f : 1.4f) * (1.f + 1.5f * up + 0.7f * down) * 100.f / (2600.f - 1700.f * deb1);
            if (walks && hurries && !n.rests) w.sore += kSoreBuild * by * deb1 * 100.f / 3000.f * dt;
        }
        w.sore = std::min(100.f, w.sore), w.deep = std::max(w.deep, w.sore);
        if ((n.rests || n.swim) && w.sore > soreFloor(w)) w.sore = std::max(soreFloor(w), w.sore - 100.f / (n.swim ? 300.f : n.ride ? 1200.f : 240.f) * dt);
        if (n.deb > 0 && n.part >= 0.15f && g_chafeBy > 0)
            w.chafe += g_chafeBy / 100.f * metres * (n.hot ? 1.f : 0.35f) * (n.run || n.sprint ? 1.5f : 1.f) * (0.4f + 0.6f * to01((n.part - 0.15f) / 0.35f)) * 100.f / (1500.f - 900.f * deb1);
        if (n.swim) w.chafe -= 100.f / 90.f * dt;
        else if (still || n.rests) w.chafe -= 100.f / 900.f * dt;
        for (float* x : {&w.sore, &w.chafe, &w.deep}) *x = std::isfinite(*x) ? std::min(100.f, std::max(0.f, *x)) : 0.f;
        rate *= (1.f - std::min(0.12f, 0.09f * so)) * (1.f - std::min(0.30f, (n.run || n.sprint ? 0.14f : 0.20f) * ch)) * (1.f - hitch);
        waddle = 1.f + 0.15f * so + 0.30f * ch, leanTo += 0.08f * so * size;
        stance += ((walks && !n.aims ? std::min(0.10f, 0.085f * ch + 0.02f * so) : 0.f) - stance) * near_(0.5f);
        if (so > 0 && w.sore > 65.f && !soreSaid) soreSaid = true, say = "sore feet and back. Sit down for a while; only sleep takes all of it";
        else if (ch > 0 && w.chafe > 60.f && !chafeSaid) chafeSaid = true, say = "chafed thighs. Rest, or go for a swim";
        if (w.sore < 35.f) soreSaid = false;
        if (w.chafe < 15.f) chafeSaid = false;
        // hiccups
        if (n.full < 0.85f) hicDone = false, hicUntil = -1;
        if (n.full >= 0.95f && !hicDone && n.part > 0) hicDone = true, hicUntil = n.t + 75.0, hicNext = n.t + 4.0;
        if (n.full >= 0.95f && n.part > 0 && g_hiccup > 0) rate *= 1.f - 0.08f * deb1;
        if (n.t < hicUntil && n.t >= hicNext) {
            hicNext = n.t + 2.5 + 4.5 * rnd;
            if (!n.special) knockUp = 0.55f * g_hiccup / 100.f;
        }
        carry += ((n.part > 0 ? to01((n.full - 0.4f) / 0.6f) * g_fullBy / 100.f : 0.f) - carry) * near_(3.f);
        rate *= 1.f - std::min(0.2f, 0.08f * carry * deb1), waddle += 0.25f * carry, leanTo -= 0.055f * carry * size;
        waddle = std::min(1.5f, waddle);
        rate = std::min(1.f, std::max(0.45f, rate));  // all of it together: never under 45 %
        ahead += (std::min(0.34f, std::max(-0.22f, walks && !n.aims ? leanTo : 0.f)) - ahead) * near_(0.14f);
        side += ((walks && !n.aims ? sideTo : 0.f) - side) * near_(0.14f);
        {   // the torso's spring: a little under once a second, about three swings until it is at rest; softly held at 17 and 12 degrees
            const float om = 6.0f, z = rocks ? 0.26f : 0.9f;
            const int steps = std::max(1, int(std::ceil(dt * 120.f)));
            for (int i = 0; i < 2; ++i) {  // (a step pushes over a tenth of a second, it doesn't hit)
                pulse[i] = rocks ? pulse[i] + kick[i] : 0.f;
                const float now = pulse[i] * near_(0.10f);
                rockV[i] += now, pulse[i] -= now;
            }
            for (int q = 0; q < steps; ++q)
                for (int i = 0; i < 2; ++i) {
                    rockV[i] += (-om * om * rock[i] - 2.f * z * om * rockV[i]) * dt / steps, rock[i] += rockV[i] * dt / steps;
                    const float so_ = 4.6f, sz = rocks ? 0.20f : 0.9f;  // the weight: three quarters of a swing a second, at rest after about three
                    massV[i] += (so_ * so_ * (massTo[i] - mass[i]) - 2.f * sz * so_ * massV[i]) * dt / steps, mass[i] += massV[i] * dt / steps;
                }
        }
        if (!std::isfinite(stance + launch + hitch + hitchTo + pulse[0] + pulse[1] + rock[0] + rock[1] + rockV[0] + rockV[1] + mass[0] + mass[1] + massV[0] + massV[1] + load[0] + load[1] + ahead + side + rate + waddle + slope + heave + carry + v[0] + v[1] + v[2] + a[0] + a[1])) { const Move fresh; *this = fresh; }
    }
};
Move g_move;
