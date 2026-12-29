// Living Large: tight squeezes (0.38.0), inside namespace fx. Only arithmetic, as move.inc: body.inc asks the game and carries it out.
//   tightness    from the vehicle's own size (low, narrow, short) and the stage. Bikes, boats and roomy cars: none
//   getting in   slower, then wedged behind the wheel: a push or two, the car rocks, seat and springs creak, a few heavy breaths
//   sitting      hardly any rest for breath and feet while it pinches, the mood wears down, now and then they shift about
//   getting out  slower, and one to four heaves until they are out. The game's own way out always goes on: the button, the door and the
//                animation are never held back, and in danger (a fight, the police, fire, water) there is no struggle at all
//   used to it   after some rides in the same model they know how: up to 45 % less of all of it
//   gaps         between two walls closer than the body is wide: sideways and slower, never stopped
float g_quakeTilt = 0, g_crowdRate = 1;  // (world.inc)
int g_doorBy = 100, g_tightBy = 100, g_gapBy = 100, g_smallCars = 100;
struct Size3 { float w = 0, l = 0, h = 0; bool ok = false; };
// How little room there is inside, 0-1, by the vehicle's outside (metres).
float crampedOf(const Size3& d) {
    if (!d.ok || d.w < 1.45f || d.h < 0.7f || d.h > 2.3f || d.l > 7.f || d.l < 2.f) return 0.f;  // (narrower than 1.45: a bike, a quad, a jet ski)
    const float low = Mood::to01((1.60f - d.h) / 0.45f), narrow = Mood::to01((1.95f - d.w) / 0.40f), tiny = Mood::to01((4.5f - d.l) / 1.2f);
    return std::min(1.f, 0.62f * low + 0.30f * narrow + 0.38f * tiny);
}
// How much a car feels the weight, 0-1: small and light ones.
float lightOf(const Size3& d) { return !d.ok || d.w < 1.45f || d.l > 7.f ? 0.f : Mood::to01((12.f - d.w * d.l * d.h) / 5.f); }
// (0.73.67) Seats, Cars and Gaps > Used to Each Car (the user: "a setting to make it so the character never gets used to a crammed car"). Off: never.
bool g_carsLearned = true;
float usedTo(int rides) { return g_carsLearned ? 0.45f * Mood::to01(float(rides) / 8.f) : 0.f; }
// All of it: 0 nothing, about 1 for Max in the smallest.
float pinch(float cramped, float part, int rides, int pct) { return part > 0 ? std::min(1.2f, cramped * (0.30f + 0.80f * part) * (1.f - usedTo(rides)) * Mood::by(pct)) : 0.f; }
// Percent off the top speed of a small car: the weight in it, more uphill. up: the nose's way up, 0 level - 1 straight up.
float dragOf(float light, float part, float up, int pct) { return -std::min(30.f, light * part * Mood::by(pct) * (9.f + 60.f * std::min(0.35f, std::max(0.f, up)))); }

struct Tight {
    double t = 0;
    float dt = 0, q = 0, deb = 0;   // q: the pinch of the vehicle they get into, sit in or leave
    bool entering = false;          // at the door, the order given
    bool in = false, leaves = false, danger = false;
    float gap = -1, body = 0.6f;    // on foot: metres between the walls beside them (-1: open), and how wide they are
};
struct Squeeze {
    // out: every update
    float rate = 1, restLess = 0, moodLoss = 0, feetBack = 0, lean = 0, narrow = 0;  // rate: of getting in and out, and of walking through a gap; restLess: share of the seat's rest lost; a second
    // out: this update only
    float knock = 0, rock = 0, cost = 0;  // the body shakes; the vehicle rocks (metres a second, to the side); breath
    bool creak = false, grunt = false, scrape = false, seam = false, freed = false;
    const char* say = nullptr;
    // kept
    int left = 0, turn = 1;
    double nextPush = -1, shiftAt = -1, satAt = -1, leavesAt = -1, scrapeAt = -100, gapSaid = -1e9, saidAt = -1e9;
    float was = 0;
    bool wasIn = false;

    void push(double t, float q, float hard) {
        turn = -turn, knock = std::max(knock, 1.3f * hard * q), rock = 0.80f * float(turn) * hard * q, cost += 3.f * q * hard, creak = true, grunt = grunt || q > 0.20f;  // (0.73.1: harder, to be felt)
    }
    void step(const Tight& n, const float* r) {  // r: two dice, 0-1
        knock = rock = cost = 0, creak = grunt = scrape = seam = freed = false, say = nullptr;
        const float dt = std::min(0.1f, n.dt), q = std::isfinite(n.q) ? std::max(0.f, n.q) : 0.f, k = std::min(1.5f, n.deb);
        if (!(dt > 0)) return;
        const bool pinches = q > 0.12f && n.deb > 0;
        float to = 1.f;
        // in: wedged behind the wheel
        if (n.in && !wasIn) {
            satAt = n.t, leavesAt = -1, left = 0, shiftAt = n.t + 40.0 + 50.0 * r[0];
            if (pinches && !n.danger) {
                left = q > 0.75f ? 3 : q > 0.40f ? 2 : 1, nextPush = n.t + 0.5;
                if (q > 0.25f && n.t - saidAt > 90.0) saidAt = n.t, say = q > 0.75f ? "wedged in behind the wheel. Barely fits" : q > 0.45f ? "a squeeze to get in. Wedged against the wheel" : "a snug fit in here";  // (0.73.1: from 25 %, every 1.5 minutes at most)
            }
            was = q;
        }
        if (!n.in && wasIn) {  // out
            if (was > 0.12f && n.deb > 0 && !n.danger) {
                freed = true, knock = 1.1f * was, cost += 5.f * was * k, creak = true, grunt = grunt || was > 0.25f, seam = r[1] < 0.5f * was;
                if (was > 0.35f && n.t - saidAt > 90.0) saidAt = n.t, say = was > 0.6f ? "heaved out at last. Free" : "out, with a heave";
            }
            left = 0, leavesAt = -1, satAt = -1;
        }
        if (n.in && n.leaves && leavesAt < 0) {
            leavesAt = n.t;
            if (pinches && !n.danger) left = std::min(5, 1 + int(std::lround(4.f * q))), nextPush = n.t + 0.15;  // (0.73.67: up to 5 heaves, was 4)
        }
        if (n.in && leavesAt >= 0 && !n.leaves && n.t - leavesAt > 4.0) leavesAt = -1, left = 0;  // (they stayed)
        wasIn = n.in;
        if (n.danger) left = 0;
        if (left > 0 && n.t >= nextPush) --left, push(n.t, q, leavesAt >= 0 ? 1.f : 0.8f), nextPush = n.t + 0.75 + 0.35 * r[0];
        // (0.73.67) slower: in by up to 60 % (was 45), out by up to 75 % (was 60), and while a heave is still to come, slower again
        if (n.entering && pinches && !n.danger) to = 1.f - 0.60f * std::min(1.f, q);
        if (n.in && leavesAt >= 0 && pinches && !n.danger) to = 1.f - std::min(0.85f, (left > 0 ? 0.85f : 0.75f) * std::min(1.f, q));
        // sitting in it
        const bool sits = n.in && pinches && leavesAt < 0;
        restLess = sits ? std::min(0.9f, 1.1f * q) : 0.f, moodLoss = sits && n.t - satAt > 20.0 ? 0.030f * q : 0.f, feetBack = sits ? std::min(1.1f, 1.3f * q) : 0.f;
        if (sits && q > 0.30f && n.t >= shiftAt && left == 0) {
            shiftAt = n.t + 45.0 + 60.0 * r[0], knock = 0.4f * q, rock = 0.2f * q * float(turn), creak = true, turn = -turn;
        }
        // a narrow way on foot
        float part = !n.in && n.gap > 0 && n.deb > 0 && n.body > 0.3f ? Mood::to01((n.body + 0.10f - n.gap) / 0.30f) * std::min(1.f, g_gapBy / 100.f) : 0.f;
        // (0.50.7) a doorway is no squeeze: only the body turns there (body.inc), without sound, rumble, message, breath or a slower walk
        const float before = narrow;
        narrow += (part - narrow) * (1.f - std::exp(-dt / (part > narrow ? 0.15f : 0.35f)));
        if (narrow > 0.35f && before <= 0.35f && n.t - scrapeAt > 3.0) {
            scrapeAt = n.t, scrape = true, knock = std::max(knock, 0.5f * narrow * std::min(1.f, k)), cost += 2.f * std::min(1.f, k), seam = seam || r[1] < 0.2f;
            if (n.t - gapSaid > 300.0) gapSaid = n.t, say = "a tight squeeze: belly in";
        }
        to = std::min(to, 1.f - 0.40f * narrow * std::min(1.f, k)), lean = 0.06f * narrow;
        rate += (to - rate) * (1.f - std::exp(-dt / 0.15f));
        rate = std::min(1.f, std::max(0.4f, rate));
        if (!std::isfinite(rate + narrow + restLess + was)) { const Squeeze fresh; *this = fresh; }
    }
};
