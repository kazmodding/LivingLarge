// Living Large: hands, gaze, tight squeezes and the status icons in the game (0.38.0), inside namespace fx. The sums are in squeeze.inc, gesture.inc, icons.inc.

// ---- gestures and gaze ------------------------------------------------------------------------------------------------------------
namespace arms = cfit::arms;
int g_armCarry = 100;      // percent: how a walking arm is carried
int g_gest = 100, g_gaze = 100;  // percent, percent
double g_pickNow = -1;        // a gesture asked for by the menu
int g_pickWhat = 0;
struct Hands { int what = 0, side = 0, under = 0; double from = 0, until = -1, next = -1, still = -1, sit = -1; int knocks = 0; float ahead = 0, tilt = 0, yaw = 0, down = 0; } g_hands;
void handsOff() {
    g_hands = Hands{};
    for (auto& g : cfit::g_gesture) g.store(0);
    cfit::g_carry.store(0.f);
    cfit::g_gazeYaw.store(0.f), cfit::g_gazeDown.store(0.f);
}
void gestureTick(const Ped& me, int s, float dt, const Vector3& here, const Kept& k, bool may, bool seated, float speed) {
    Hands& h = g_hands;
    const float part = partOf(s), ate = float(g_now - g_mealEnd);
    const int who = moodWho(g_run.who);
    const bool calm = may && speed < 0.15f;
    if (!calm) h.still = -1;
    else if (h.still < 0) h.still = g_now;
    // (0.73.59) Gestures and Arm Carriage are Lucia's alone: neither looked at who was played, and Jason patted his belly and tugged his top
    // down too. Asked from the menu while Jason is played: a notice. Never in a fight or while wanted either: may (the tick) has that.
    const bool lucia = g_run.who == LUCIA;
    if (!lucia && g_pickNow > 0) g_pickNow = -1, notifyf("Living Large: the gestures are Lucia's only");
    const bool asked = lucia && g_pickNow > 0 && g_now - g_pickNow < 6.0;
    // (0.73.5) the phone, a weapon or something in a hand: no gesture starts, and one going stops at once and lets go fast, so the phone
    // or the weapon comes up as the game wants. Looked at four times a second; the pose says when a hand holds something (g_armHolds).
    static double busyLook = 0;
    static bool busy = false;
    if (g_now >= busyLook) {
        busyLook = g_now + 0.25;
        busy = PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(me, FALSE) || PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(me, TRUE) || TASK::IS_PED_RUNNING_TASK_ITEM_INTERACTION(me, FALSE) ||
               WEAPON::IS_PED_ARMED(me, 7) || cfit::g_armHolds.exchange(0, std::memory_order_relaxed) > 0;
        static bool was = false;
        static int told = 0;
        if (busy && h.what && !was && told++ < 20) logf("gesture: stopped: something in the hands, the phone or a weapon");
        was = busy;
    }
    cfit::g_armLetGo.store(busy || g_gunUp || g_handsView, std::memory_order_relaxed);  // (0.73.77: the phone and a first-person view too)  // (0.73.59: the gun up at once, not at the next look)
    if (h.what && (g_now >= h.until || !calm || busy || !lucia)) h.what = 0, h.next = g_now + (busy ? 10.0 : 14.0 + 26.0 * rnd01()) / std::max(0.2f, Mood::by(g_gest));
    if (!h.what && calm && !busy && lucia && (asked || (part > 0 && g_gest > 0 && g_now - h.still > (ate < 60.f ? 1.5 : 4.0) && (g_now >= h.next || (ate < 60.f && ate > 2.f && h.sit < g_mealEnd))))) {
        // hands free: no weapon, phone, or thing in the hand
        static double look = 0;
        if (g_now >= look) {
            look = g_now + 0.5;
            const bool free = !PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(me, FALSE) && !TASK::IS_PED_RUNNING_TASK_ITEM_INTERACTION(me, FALSE) && !WEAPON::IS_PED_ARMED(me, 7);
            if (free || asked) {
                const float full = life::weighs() ? life::fullness(g_run.who) : 0.f, sore = g_tired[who].sore / 100.f;
                // (0.73.59) by how she is: a pat after a meal or when full, the top tugged down in tight clothes, the hands to the back for a
                // stretch when sore or tired of standing, a hand on the belly the rest of the time. Without its reason each is rare.
                const float stand = cfit::g_tiredStand.load(std::memory_order_relaxed);
                float by[arms::WHATS] = {0, 0.35f + 0.5f * part, full > 0.45f || ate < 120.f ? 2.f + 2.f * full : 0.04f,
                                         seated ? 0.f : g_tight > 0.25f ? 0.6f + 3.f * g_tight : 0.05f,
                                         seated ? 0.f : sore > 0.15f || stand > 0.2f ? 0.5f + 2.5f * sore + 3.f * stand : 0.04f};
                if (ate < 60.f && h.sit < g_mealEnd) by[arms::PAT] = 50.f, h.sit = g_now;  // after a meal, first of all
                float sum = 0, x = 0;
                for (float b : by) sum += b;
                x = rnd01() * sum, h.what = arms::REST;
                for (int i = 1; i < arms::WHATS; ++i) { if (x < by[i]) { h.what = i; break; } x -= by[i]; }
                const bool both = asked && g_pickWhat == arms::UNDER;
                if (asked) h.what = both ? int(arms::REST) : g_pickWhat, g_pickNow = -1;
                cfit::g_handsFree.store(free, std::memory_order_relaxed);
                static const double kLong[arms::WHATS] = {0, 11.0, 5.4, 3.3, 7.0};
                h.side = h.what == arms::STRETCH && rnd01() < 0.35f ? 3 : rnd01() < 0.5f ? 1 : 2;
                // both hands on the belly, one under it and one over it: the rounder it is the more often (0.42.0, from footage)
                h.under = 0;
                if (h.what == arms::REST && (both || (!asked && rnd01() < 0.25f + 0.40f * part))) h.side = 3, h.under = rnd01() < 0.5f ? 1 : 2;
                h.from = g_now, h.until = g_now + kLong[h.what] * (h.what == arms::REST ? 0.8 + 0.7 * rnd01() : 1.0), h.knocks = 0;
                cfit::g_gestureAt.store(int64_t((cfit::clockNow() + (h.what == arms::PAT ? 0.80 : 0.55)) * 1e6));
                cfit::g_armBusy.store(0), cfit::g_armDone.store(0);
                static int told = 0;
                static const char* const kName[arms::WHATS] = {"", "a hand on the belly", "a pat on the belly", "tugging the top down", "hands to the back, a stretch"};
                if (told++ < 40) logf("gesture: %s (%.0f%% full, %.0f s after eating)", kName[h.what], full * 100.f, std::min(9999.f, ate));
                if (!asked) acted("Gestures");
            }
        }
    } else if (asked && !calm && g_now - g_pickNow > 5.5) g_pickNow = -1, notifyf("Living Large: stand still with empty hands for this");
    const float t = h.what ? float(g_now - h.from) : 0.f;
    for (int i = 0; i < 2; ++i) {  // (two hands never set off as one: the second a moment later)
        const bool uses = h.what && (h.what == arms::TUG || (h.side & (1 << i))), pair = h.what == arms::TUG || h.side == 3;
        const bool second = h.under ? h.under != i + 1 : (int(h.from * 10.0) + i) % 2 != 0;
        const float late = !pair || !second ? 0.f : h.under ? 0.45f : 0.12f;
        cfit::g_gesture[i].store(uses && t >= late ? (h.under == i + 1 ? int(arms::UNDER) : h.what) : 0, std::memory_order_relaxed);
    }
    if (const int what = cfit::g_fitSays.exchange(0)) {  // for the log: what came of it
        static int said[8] = {}; static int was[8] = {};
        if (what > 0 && what < 8 && said[what] < 6 && std::abs(cfit::g_fitHow[0].load() - was[what]) > 4)
            ++said[what], was[what] = cfit::g_fitHow[0].load(), logf("hands: laid on the body (%d): it stands %d mm out there, %d mm past the old place; palm lifted %d mm, %d deg further round, wrist bent %d deg, fingers bent %d deg", what, was[what], cfit::g_fitHow[1].load(), cfit::g_fitHow[2].load(), cfit::g_fitHow[3].load(), cfit::g_fitHow[4].load(), cfit::g_fitHow[5].load());
    }
    {   // walking (0.38.0): a hand on the sore back; up the stairs, hands on the thighs. No phone, weapon or thing in the hand
        static bool free = false;
        static double look = 0, since = 0;
        static int now = 0, told = 0, hand = 0;  // (hand: the one on the back)
        const bool walks = may && lucia && !h.what && speed > (now ? -1.f : 0.3f) && speed < 2.6f && part > 0 && g_gest > 0;
        // walking arms: nothing in the hands, not running (0.42.0). Asked twice a second, whether they gesture or not
        const bool hangs = may && lucia && !seated && part > 0 && g_armCarry > 0;
        if (hangs && g_now >= look) look = g_now + 0.5, free = !PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(me, FALSE) && !TASK::IS_PED_RUNNING_TASK_ITEM_INTERACTION(me, FALSE) && !WEAPON::IS_PED_ARMED(me, 7);
        if (hangs && free && speed > 0.3f) actedFor("Arm Carriage", dt);  // (0.73.0)
        cfit::g_carry.store(hangs && free ? std::min(1.f, 0.25f + part) * float(g_armCarry) * 0.01f * (speed > 0.3f ? std::min(1.f, std::max(0.f, (3.6f - speed) / 1.2f)) : 0.5f) : 0.f, std::memory_order_relaxed);
        if (walks && g_now >= look) look = g_now + 0.5, free = !PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(me, FALSE) && !TASK::IS_PED_RUNNING_TASK_ITEM_INTERACTION(me, FALSE) && !WEAPON::IS_PED_ARMED(me, 7);
        // sore: now and then for a while, the sorer the longer
        const float hurts = g_move.hurts, share = hurts > 0.3f ? std::min(0.85f, 0.25f + 0.6f * hurts) : 0.f;
        const int to = !walks || !free ? 0 : g_move.onStairs > 0.45f && part > 0.2f ? int(arms::THIGH) : std::fmod(g_now, 14.0) < 14.0 * share ? int(arms::HOLD) : 0;
        // (0.73.59: off the thighs to anything: sore, the hand on the back came next and wasn't let in, so the hands stayed on the thighs
        // for up to 12 s after the stairs, standing still too)
        if (to != now && (to == 0 || now == 0 || to == arms::THIGH || now == arms::THIGH) && g_now - since > 0.5) {
            now = to, since = g_now;
            if (to) hand = rnd01() < 0.5f ? 0 : 1;
            if (to) acted("Gestures");
            if (to && told++ < 20) logf("gesture: %s", to == arms::THIGH ? "hands on the thighs, up the stairs" : "a hand on the sore back");
        }
        if (!walks) now = 0;
        if (now || !h.what) cfit::g_handsFree.store(free, std::memory_order_relaxed);
        if (!h.what && now) {
            // a big belly is carried with the other hand, part of the time
            const bool carries = now == arms::HOLD && part > 0.30f && g_now - since > 1.2 && std::fmod(g_now, 28.0) < 14.0 * (0.6 + part);
            cfit::g_gesture[hand].store(now, std::memory_order_relaxed);
            cfit::g_gesture[1 - hand].store(now == arms::THIGH ? now : carries ? int(arms::UNDER) : 0, std::memory_order_relaxed);
        }
    }
    static bool was = false;
    if (was && !h.what) {
        static int told = 0;
        if (told++ < 20) logf("gesture: over: shown in %d frames, left to the game in %d", cfit::g_armDone.load(), cfit::g_armBusy.load());
    }
    was = h.what != 0;
    float to = 0;
    if (h.what == arms::PAT && h.knocks < 4 && t - 0.80f >= 0.42f * float(h.knocks + 1)) {  // the hand comes down: the belly feels it
        ++h.knocks;
        const Vector3 f = ENTITY::GET_ENTITY_FORWARD_VECTOR(me);
        if (cfit::g_gestureNow.load() > 0.5f) shake(-f.x, -f.y, -0.2f, 0.30f + 0.25f * part);
    }
    float lean = 0;
    if (h.what == arms::STRETCH) {  // once the hand is there: slowly back and over to that side, then bent ahead a little to ease it (0.41.0, from footage)
        auto wave = [&](float a, float b) { const float u = (t - a) / (b - a); return u > 0 && u < 1 ? 0.5f - 0.5f * std::cos(6.2831853f * u) : 0.f; };
        to = -0.19f * wave(1.2f, 4.9f) + 0.10f * wave(4.2f, 7.0f);
        lean = (h.side == 1 ? -0.085f : h.side == 2 ? 0.085f : 0.f) * wave(1.5f, 4.9f);
    } else if (cfit::g_gesture[0].load(std::memory_order_relaxed) == arms::HOLD || cfit::g_gesture[1].load(std::memory_order_relaxed) == arms::HOLD) to = -0.07f;  // the chest lifted against the hand
    else if (h.what == arms::TUG) to = 0.05f;
    else if (seated && ate < 45.f) to = -0.10f;  // leaning back after a meal
    h.ahead += (to - h.ahead) * (1.f - std::exp(-dt / 0.35f)), h.tilt += (lean - h.tilt) * (1.f - std::exp(-dt / 0.35f));
    (void)here, (void)k;
}
// Where they look: down when low; away from somebody who was mean, or right back at them when sure of themselves; at somebody kind.
void gazeTick(const Ped& me, float dt, const Vector3& here, const Kept& k, bool may, float part) {
    Hands& h = g_hands;
    float yaw = 0, down = 0;
    if (may && g_gaze > 0 && part > 0) {
        const float by = Mood::by(g_gaze), low = Mood::to01((42.f - k.mood) / 42.f);
        down = 0.20f * low;
        if (g_now < g_seen.until && alive(g_seen.by)) {
            const Vector3 q = ENTITY::GET_ENTITY_COORDS(g_seen.by, FALSE), f = ENTITY::GET_ENTITY_FORWARD_VECTOR(me);
            const float dx = q.x - here.x, dy = q.y - here.y, a = std::atan2(f.x * dy - f.y * dx, f.x * dx + f.y * dy);  // to the left
            if (std::isfinite(a) && std::fabs(a) < 2.2f) {
                if (g_seen.mean && k.mood < 62.f) yaw = a > 0 ? -0.42f : 0.42f, down = std::max(down, 0.16f);
                else yaw = std::max(-0.60f, std::min(0.60f, a)), down = g_seen.mean ? -0.06f : down * 0.3f;
            }
        }
        // (0.73.68) a glance down at her own body now and then. The user: "I can't be sure if I saw this working"; the log agreed: Gaze
        // never acted in a day of play, as it only answered a low mood (below 42) or a stranger's remark. Every 40-90 s (sooner when full,
        // in tight clothes or sore), for about 2.5 s; never while somebody holds her look.
        static double glanceAt = -1, glanceEnd = -1;
        const float full = life::weighs() ? life::fullness(g_run.who) : 0.f, sore = g_tired[moodWho(g_run.who)].sore / 100.f;
        const float why = std::min(1.f, 0.5f * full + 0.8f * std::max(0.f, g_tight - 0.2f) + 0.5f * sore);
        if (glanceAt < 0) glanceAt = g_now + 30.0 + 40.0 * rnd01();
        if (g_now >= glanceAt && g_now >= g_seen.until) {
            glanceAt = g_now + (40.0 + 50.0 * rnd01()) * (1.0 - 0.5 * why), glanceEnd = g_now + 2.2 + 0.8 * rnd01();
            static int told = 0;
            if (told++ < 10) logf("gaze: a glance down at herself (full %.0f%%, tight %.0f%%, sore %.0f%%)", full * 100.f, g_tight * 100.f, sore * 100.f);
        }
        if (g_now < glanceEnd) down = std::max(down, (0.30f + 0.15f * why) * std::min(1.f, part * 1.5f));
        yaw *= std::min(1.2f, by), down *= std::min(1.5f, by);
    }
    const float g = 1.f - std::exp(-dt / 0.35f);
    h.yaw += (yaw - h.yaw) * g, h.down += (down - h.down) * g;
    if (g_gaze > 0 && std::fabs(h.yaw) + std::fabs(h.down) > 0.01f) actedFor("Gaze", dt);  // (0.73.0)
    if (!std::isfinite(h.yaw + h.down + h.ahead)) h.yaw = h.down = h.ahead = 0;
    cfit::g_gazeYaw.store(std::fabs(h.yaw) < 0.0005f ? 0.f : h.yaw, std::memory_order_relaxed), cfit::g_gazeDown.store(std::fabs(h.down) < 0.0005f ? 0.f : h.down, std::memory_order_relaxed);
}

// ---- tight squeezes ------------------------------------------------------------------------------------------------------------------
Squeeze g_squeeze;
struct Cabin { uint64_t model = 0; Size3 size; float cramped = 0, light = 0; } g_cabin;
float g_pinch = 0;
Cabin cabinOf(const Vehicle& v) {
    static std::vector<Cabin> known;
    const uint64_t m = modelOf(v);
    for (const Cabin& c : known) if (c.model == m) return c;
    Cabin c;
    c.model = m;
    alignas(16) float mn[8] = {}, mx[8] = {};
    if (m) vh::invoke<void>(0x2FAB58182347222Aull, m, reinterpret_cast<Any>(mn), reinterpret_cast<Any>(mx));  // GET_MODEL_DIMENSIONS, as Kerosene asks it
    const float w = mx[0] - mn[0], l = mx[1] - mn[1], h = mx[2] - mn[2];
    c.size = Size3{w, l, h, std::isfinite(w + l + h) && w > 0.3f && w < 15.f && l > 0.5f && l < 40.f && h > 0.3f && h < 25.f && mn[2] < 0.f && mn[2] > -6.f};
    c.cramped = crampedOf(c.size), c.light = lightOf(c.size);
    logf("squeeze: model %016llX is %.2f wide, %.2f long, %.2f high%s: cramped %.0f%%, light %.0f%%", (unsigned long long)m, w, l, h, c.size.ok ? "" : " (not believed)", c.cramped * 100.f, c.light * 100.f);
    if (known.size() > 200) known.erase(known.begin());
    known.push_back(c);
    return c;
}
// Metres between what stands to the left and right of them at the height of the hips; -1: open. Five times a second.
float gapBeside(const Ped& me, const Vector3& here) {
    static double next = 0;
    static float gap = -1;
    if (g_now < next) return gap;
    next = g_now + 0.2, gap = -1;
    const Vector3 f = ENTITY::GET_ENTITY_FORWARD_VECTOR(me);
    const float l = std::sqrt(f.x * f.x + f.y * f.y);
    if (!(l > 0.3f)) return gap;
    const float rx = f.y / l, ry = -f.x / l, fx = f.x / l * 0.15f, fy = f.y / l * 0.15f, reach = 0.95f;
    float p[3], n[3], d[2];
    for (int i = 0; i < 2; ++i) {
        const float s = i ? -reach : reach;
        if (!ray(vec3(here.x + fx, here.y + fy, here.z + 0.05f), vec3(here.x + fx + rx * s, here.y + fy + ry * s, here.z + 0.05f), me, p, n) || std::fabs(n[2]) > 0.5f) return gap;
        d[i] = std::sqrt((p[0] - here.x - fx) * (p[0] - here.x - fx) + (p[1] - here.y - fy) * (p[1] - here.y - fy));
    }
    return gap = d[0] + d[1];
}
// Doorways (0.48.0): seen before they get there, two thirds of a step ahead, as the whole width of a frame is hardly thicker than a step: something close on both sides there and
// not here (a corridor isn't one). Kept by its place, so that the turn begins before it, is whole in it and is over behind it.
struct Door { double at = -1; float x = 0, y = 0, fx = 0, fy = 1, gap = 9, turn = 1; bool said = false; } g_door;
float g_twist[2] = {};  // the torso's turn: on its way, shown (radians, to the left)
bool besides(const Ped& me, float x, float y, float z, float rx, float ry, float* d) {
    for (int i = 0; i < 2; ++i) {
        const float s = i ? -1.f : 1.f;
        float p[3], n[3];
        if (!ray(vec3(x, y, z), vec3(x + rx * s, y + ry * s, z), me, p, n) || std::fabs(n[2]) > 0.4f || (n[0] * rx + n[1] * ry) * s > -0.6f) return false;
        d[i] = std::sqrt((p[0] - x) * (p[0] - x) + (p[1] - y) * (p[1] - y));
    }
    return true;
}
float doorTick(const Ped& me, const Vector3& here, bool walks, float speed, float part) {
    Door& o = g_door;
    static double next = 0;
    const float body = 0.50f + 0.42f * part;
    if (walks && speed > 0.25f && (g_doorBy > 0 || g_gapBy > 0) && part >= 0.2f && g_now >= next) {  // (also with Doorways at 0: a door frame is no narrow gap)
        next = g_now + 0.066;
        const Vector3 f = ENTITY::GET_ENTITY_FORWARD_VECTOR(me);
        const float l = std::sqrt(f.x * f.x + f.y * f.y);
        if (l > 0.3f) {
            const float fx = f.x / l, fy = f.y / l, rx = fy, ry = -fx, go = std::min(1.1f, 0.50f + 0.15f * speed), x = here.x + fx * go, y = here.y + fy * go;
            float d[2], e[2];
            const bool both = besides(me, x, y, here.z + 0.05f, rx, ry, d);
            {   // for the log: what it sees where no doorway is told
                static double say = 0;
                static int lines = 0;
                if (both && d[0] + d[1] < 2.0f && d[0] + d[1] >= body + 0.65f && g_now >= say && lines < 25) ++lines, say = g_now + 3.0, logf("doorway: %.2f m wide ahead: room enough for a body of %.2f", d[0] + d[1], body);
            }
            if (both && d[0] + d[1] < body + 0.65f && d[0] + d[1] > 0.45f) {
                const float gap = d[0] + d[1], mx = x + rx * 0.5f * (d[0] - d[1]), my = y + ry * 0.5f * (d[0] - d[1]);
                const bool same = o.at > 0 && g_now - o.at < 4.0 && (mx - o.x) * (mx - o.x) + (my - o.y) * (my - o.y) < 0.6f * 0.6f;
                if (same ? gap < o.gap - 0.01f : !(besides(me, here.x, here.y, here.z + 0.05f, rx, ry, e) && e[0] + e[1] < gap + 0.15f)) {
                    const float turn = same ? o.turn : d[0] < d[1] ? 1.f : -1.f;  // (the back to the nearer side)
                    o.x = mx, o.y = my, o.fx = fx, o.fy = fy, o.gap = gap, o.turn = turn, o.said = same && o.said;
                }
                if (same || o.x == mx) o.at = g_now;
                static int told = 0;
                if (!o.said && told < 40) o.said = true, ++told, logf("doorway: %.2f m wide ahead, the body %.2f", gap, body);
            }
        }
    }
    if (o.at < 0 || g_now - o.at > 5.0) return 0.f;
    const float along = std::fabs((here.x - o.x) * o.fx + (here.y - o.y) * o.fy), beside = std::fabs((here.x - o.x) * o.fy - (here.y - o.y) * o.fx);
    if (along > 1.6f || beside > 0.8f) return 0.f;
    const float by = Mood::to01((1.20f - along) / 0.60f);  // (0.51.0: fully turned from 0.6 m before it to 0.6 m behind)
    return Mood::to01((body + 0.60f - o.gap) / 0.45f) * by * by * (3.f - 2.f * by);
}
// In or right at the last doorway seen (0.50.7).
bool atDoor(const Vector3& here) {
    const Door& o = g_door;
    return o.at > 0 && g_now - o.at < 60.0 && std::fabs((here.x - o.x) * o.fx + (here.y - o.y) * o.fy) < 1.6f && std::fabs((here.x - o.x) * o.fy - (here.y - o.y) * o.fx) < 0.8f;
}
void turnTick(float to, float dt) {
    g_twist[0] += (to - g_twist[0]) * (1.f - std::exp(-dt / 0.20f)), g_twist[1] += (g_twist[0] - g_twist[1]) * (1.f - std::exp(-dt / 0.12f));
    // (0.51.0) never quicker than 75 degrees a second: turned in a rush it jumped several degrees a frame
    static float shown = 0;
    if (!std::isfinite(g_twist[0] + g_twist[1])) g_twist[0] = g_twist[1] = 0;
    const float most = 1.30f * std::min(dt, 0.06f);
    if (std::fabs(g_twist[1] - shown) > most) g_twist[1] = shown + (g_twist[1] > shown ? most : -most);
    shown = g_twist[1];
    cfit::g_hipTurn.store(std::fabs(shown) < 0.0005f ? 0.f : 0.62f * shown, std::memory_order_relaxed);  // the hips with it
    cfit::g_torsoTurn.store(std::fabs(g_twist[1]) < 0.0005f ? 0.f : g_twist[1], std::memory_order_relaxed);
}
void squeezeTick(const Ped& me, int who, int s, float dt, const Vector3& here, const Vehicle& v, bool entering, bool in, bool walks, float speed) {
    Squeeze& q = g_squeeze;
    const int i = moodWho(who);
    const float part = partOf(s);
    static bool wasIn = false;
    static double leaveAt = -100, ridden = -1e9;
    static uint64_t last = 0;
    Tight n;
    n.t = g_now, n.dt = dt, n.deb = on(MOVE) ? g_run.deb : 0.f, n.entering = entering, n.in = in;
    n.danger = g_now < g_run.fightUntil || wantedNow(me) > 0;
    if (alive(v) && (in || entering)) {
        g_cabin = cabinOf(v);
        const bool bike = in && PED::IS_PED_ON_ANY_BIKE(me);
        auto it = g_rides[i].find(g_cabin.model);
        g_pinch = bike ? 0.f : pinch(g_cabin.cramped, part, it != g_rides[i].end() ? it->second : 0, g_tightBy);
        if (in && !wasIn && !bike && (g_cabin.model != last || g_now - ridden > 120.0)) {  // a ride in this model more
            if (g_rides[i].size() >= 150 && it == g_rides[i].end()) g_rides[i].erase(g_rides[i].begin());
            const int r = ++g_rides[i][g_cabin.model];
            last = g_cabin.model, ridden = g_now;
            logf("squeeze: ride %d in this one, pinch %.0f%%", r, g_pinch * 100.f);
            if (g_pinch > 0.12f && g_tightBy > 0) acted("Tight Seats");
            if (r == 8 && g_cabin.cramped > 0.3f && on(NOTICES) && part > 0) newsf(news::TOAST, "Living Large: used to squeezing into this one by now");
        }
        if (in && (ENTITY::IS_ENTITY_IN_WATER(v) || FIRE::IS_ENTITY_ON_FIRE(v) || ENTITY::GET_ENTITY_UPRIGHT_VALUE(v) < 0.5f)) n.danger = true;
        if (in && ENTITY::GET_ENTITY_SPEED(v) < 3.f) {
            if (AITRANSPORT::IS_PED_EXITING_TRANSPORT(me, v)) leaveAt = g_now;
            else if (pressed("INPUT_VEH_EXIT")) leaveAt = std::max(leaveAt, g_now - 0.3);
        }
        n.leaves = in && g_now - leaveAt < 0.8;
    } else if (!in) g_pinch = 0.f;
    wasIn = in;
    n.q = g_pinch;
    const float door = doorTick(me, here, walks, speed, part);
    if (walks && speed > 0.3f && g_gapBy > 0 && part >= 0.3f && n.deb > 0 && !atDoor(here)) n.gap = gapBeside(me, here), n.body = 0.50f + 0.42f * part;
    const float r[2] = {rnd01(), rnd01()};
    q.step(n, r);
    {   // sideways through it, belly and hips along the frame: a shiver as they come to it, one as they are out
        const float way = n.danger || !walks || g_gunUp ? 0.f : Mood::to01(door) * std::min(1.5f, g_doorBy / 100.f) * (speed > 2.6f ? 0.6f : 1.f);
        turnTick(0.70f * way * g_door.turn, dt);
        cfit::g_doorTuck.store(std::min(1.2f, way), std::memory_order_relaxed);
        static bool in2 = false;
        if (!in2 && way > 0.55f) acted("Doorways");
        if (!in2 && way > 0.55f) in2 = true, shake(g_door.fy * g_door.turn, -g_door.fx * g_door.turn, 0.2f, 0.35f + 0.35f * part);
        else if (in2 && way < 0.30f) in2 = false, shake(-g_door.fy * g_door.turn, g_door.fx * g_door.turn, -0.3f, 0.45f + 0.45f * part);
    }
    if (q.knock > 0) shake(0, 0, -1.f, q.knock);
    if (q.rock != 0 && alive(g_run.ride) && g_run.dipAt > 0.5f) g_run.dip = 9.81f * 1.1f * 0.45f * std::min(1.f, std::fabs(q.rock) * 1.6f), g_run.dipAt = 0, g_run.dipX = q.rock > 0 ? 0.6f : -0.6f;
    if (q.cost > 0 && on(STAMINA) && g_run.breath < 85.f) g_run.breath = std::min(85.f, g_run.breath + q.cost * std::min(1.f, g_run.deb));
    if (q.creak) hear(CREAK);
    if (q.scrape) hear(CREAK), acted("Narrow Gaps");
    if (q.grunt && g_effortSound > 0) AUDIO::PLAY_PAIN(me, g_effortSound, 0.f, FALSE, FALSE);
    if (q.seam) g_mood.popAsk = true;
    if (q.moodLoss > 0) Mood::add(g_kept[i], -q.moodLoss * dt, SRC_BODY);
    if (q.feetBack > 0) g_tired[i].sore = std::min(100.f, g_tired[i].sore + kSoreBuild * q.feetBack * 100.f / 1200.f * dt);
    if ((q.creak || q.scrape) && g_rumble > 0) PAD::SET_CONTROL_SHAKE(0, q.left > 0 || q.freed ? 220 : 120, int(90 + 140 * std::min(1.f, g_pinch)));  // (0.73.1: a heave is felt longer)
    {   // (0.73.1) a wedged heave in a tight seat, or the heave out: somebody nearby may say something
        static double remarkAt = -1e9;
        if ((q.freed || (q.creak && q.left > 0)) && g_pinch > 0.4f && g_now - remarkAt > 120.0 && !n.danger) remarkAt = g_now, snicker(me, here, Ped{}, 0.6f, 0.6, 2), acted("Tight Seats");
    }
    static int told = 0;
    if (q.say && n.in) tips::due(tips::WEDGED);  // (0.73.5) getting in
    if (q.say) { if (on(NOTICES)) newsf(news::TOAST, "Living Large: %s", q.say); if (told++ < 60) logf("squeeze: %s (pinch %.0f%%, between walls %.2f m)", q.say, g_pinch * 100.f, n.gap); }
    if (q.freed && told++ < 60) logf("squeeze: out");
}
// Percent off a small car's top speed, for its driver.
float smallCarDrag(const Ped& me, const Vehicle& v, int s) {
    if (g_smallCars <= 0 || !alive(v) || PED::IS_PED_ON_ANY_BIKE(me) || !(VEHICLE::GET_PED_IN_VEHICLE_SEAT(v, -1) == me)) return 0.f;
    const Cabin c = cabinOf(v);
    return c.light > 0 ? std::round(dragOf(c.light, partOf(s), ENTITY::GET_ENTITY_FORWARD_VECTOR(v).z, g_smallCars)) : 0.f;
}

#include "shelf.inc"
#include "world.inc"
// ---- the status icons ------------------------------------------------------------------------------------------------------------------
int g_show = 2;                // 0 off, 1 when they matter, 2 weight, food and mood always, 3 all of them always
int g_names = 2;               // 0 never, 1 when something changes, 2 always
bool g_numbers = true;
float g_iconX = 0.98f, g_iconY = 0.12f;
int g_iconSize = 90;
enum Stat { S_WEIGHT, S_FOOD, S_MOOD, S_BREATH, S_FEET, S_CHAFE, S_TIGHT, S_SEAT, S_CRAVE, S_HEAT, S_SLEEP, S_STRAIN, S_COMA, S_SOAK, STATS };
struct Tile { bool is = false; int icon = 0, level = 0; bool good = false; float fill = 0; char name[40] = {}, num[24] = {}; };
Tile g_tiles[STATS];
double g_toldAt[STATS] = {};
void statusGather(int who, int s) {  // five times a second
    static double next = 0;
    if (g_now < next) return;
    next = g_now + 0.2;
    using icons::levelOf;
    const Run& r = g_run;
    const Kept& k = g_kept[moodWho(who)];
    const Tired& w = g_tired[moodWho(who)];
    Tile now[STATS];
    auto tile = [&](Stat i, int icon, float fill, int level, const char* name, bool always) -> Tile& {
        Tile& t = now[i];
        t.is = g_show == 3 || level > 0 || (always && g_show == 2), t.icon = icon, t.fill = Mood::to01(fill), t.level = level;
        snprintf(t.name, sizeof t.name, "%s", name);
        return t;
    };
    auto was = [&](Stat i) { return g_tiles[i].level; };
    {
        const float kg = life::kgOf(who);
        Tile& t = tile(S_WEIGHT, icons::WEIGHT, partOf(s), 0, kStageName[std::max(0, std::min(kStages - 1, s))], true);
        if (kg > 0) snprintf(t.num, sizeof t.num, "%.1f %s", wtv(kg), wtu());
    }
    if (life::weighs()) {
        const float f = life::fullness(who), diet = Mood::starved(k);
        const int hungry = levelOf(1.f - f, 0.85f, 0.92f, 0.985f, was(S_FOOD)), over = f > 0.97f ? 2 : f > 0.85f ? 1 : 0, l = std::max(std::max(hungry, over), diet > 0.3f ? 3 : diet > 0 ? 2 : 0);
        Tile& t = tile(S_FOOD, icons::FOOD, f, l, diet > 0 && hungry ? "Running on empty" : over == 2 ? "Stuffed" : over ? "Very full" : hungry == 3 ? "Empty stomach" : hungry == 2 ? "Hungry" : hungry ? "Peckish" : f > 0.45f ? "Well fed" : "Not hungry", true);
        t.good = l == 0 && f > 0.45f, snprintf(t.num, sizeof t.num, "%.0f%%", f * life::fullLimit(who) * 100.f);
    }
    {
        const float m = k.mood;
        const int l = levelOf(100.f - m, 56.f, 68.f, 80.f, was(S_MOOD));
        Tile& t = tile(S_MOOD, l ? icons::MOOD_LOW : m >= 62.f ? icons::MOOD_HIGH : icons::MOOD_MID, m / 100.f, l, l == 3 ? "Miserable" : l == 2 ? "Down" : l ? "A bit low" : m >= 80.f ? "On top of the world" : m >= 62.f ? "Good mood" : "All right", true);
        t.good = m >= 62.f, snprintf(t.num, sizeof t.num, "%.0f", m);
    }
    {  // (0.73.56: always; it was left to the breath bar while that was on)
        Tile& t = tile(S_BREATH, icons::BREATH, 1.f - r.breath / 100.f, winded() ? 3 : levelOf(r.breath, 40.f, 70.f, 92.f, std::min(2, was(S_BREATH))), winded() ? "Out of breath" : r.recovering ? "Catching breath" : "Breath", false);
        snprintf(t.num, sizeof t.num, "%.0f%%", 100.f - r.breath);
    }
    auto simple = [&](Stat i, int icon, float pct100, float a, float b, float c, const char* l0, const char* l1, const char* l2, const char* l3) {
        const int l = levelOf(pct100, a, b, c, was(i));
        Tile& t = tile(i, icon, pct100 / 100.f, l, l == 3 ? l3 : l == 2 ? l2 : l == 1 ? l1 : l0, false);
        snprintf(t.num, sizeof t.num, "%.0f%%", pct100);
    };
    simple(S_FEET, icons::FEET, w.sore, 30.f, 60.f, 85.f, "Feet and back", "Tired feet", "Sore feet and back", "Very sore feet and back");
    simple(S_CHAFE, icons::CHAFE, w.chafe, 25.f, 55.f, 80.f, "Thighs", "Thighs rub", "Chafed thighs", "Badly chafed thighs");
    simple(S_TIGHT, icons::TIGHT, g_tight * 100.f, 10.f, 45.f, 75.f, "Clothes fit", "Snug outfit", "Tight outfit", "Outfit about to burst");
    {   // (0.72.0) the seams
        const float st = g_seam[moodWho(g_run.who >= 0 ? g_run.who : LUCIA)].strain;
        if (g_burstNow && g_tight > 0.1f) snprintf(now[S_TIGHT].name, sizeof now[S_TIGHT].name, "Burst seam: change clothes");
        else if (g_seamBy > 0 && st > 0.6f) snprintf(now[S_TIGHT].name, sizeof now[S_TIGHT].name, "Seams straining (%.0f%%)", st * 100.f);
    }
    if (g_run.seated == 1 || g_squeeze.narrow > 0.3f) {
        const bool gap = g_run.seated != 1;
        simple(S_SEAT, icons::SEAT, std::min(100.f, (gap ? g_squeeze.narrow : g_pinch) * 100.f), 13.f, 40.f, 70.f, "Room enough", "Snug seat", "Tight seat", "Barely fits");
        if (gap) snprintf(now[S_SEAT].name, sizeof now[S_SEAT].name, "Tight squeeze");
        else if (g_squeeze.left > 0) snprintf(now[S_SEAT].name, sizeof now[S_SEAT].name, "Wedged in");  // (0.73.1) heaving in or out
    }
    if (g_sticky.on && g_stickBy > 0) {  // (0.73.1) the seat has hold of them: it shows before they stand
        if (!now[S_SEAT].is || now[S_SEAT].level < 1) tile(S_SEAT, icons::SEAT, 0.5f, 1, "Sweaty skin on the seat", false);
        else snprintf(now[S_SEAT].name, sizeof now[S_SEAT].name, "Sweaty skin on the seat");
    }
    if (g_mood.craves(g_now)) tile(S_CRAVE, icons::CRAVE, float((g_mood.craveUntil - g_now) / 480.0), 1, ("Craving " + craving(k)).c_str(), false);
    if (r.hot || r.shaded || g_now < r.strainUntil || g_show == 3) {
        const float f = r.heatLoad / std::max(1.f, g_cfg.strainAfter);
        tile(S_HEAT, icons::HEAT, std::max(0.15f, f), g_now < r.strainUntil ? 3 : r.hot ? f > 0.5f ? 2 : 1 : 0, g_now < r.strainUntil ? "Too hot" : r.hot ? "Hot" : r.shaded ? "Cooling in the shade" : "Cool", false);
    }
    if (const float bad = Mood::badSleep(k, g_now), good = Mood::goodSleep(k, g_now); bad > 0.05f || good > 0.3f || g_show == 3)  // (0.67.0) last night's quality
        tile(S_SLEEP, icons::SLEEP, k.sleep / 100.f, bad > 0.5f ? 2 : bad > 0.05f ? 1 : 0, k.sleep >= 80 ? "Well rested" : k.sleep >= 60 ? "Rested" : k.sleep >= 40 ? "So-so night" : k.sleep >= 20 ? "Slept badly" : "Barely slept", false);
    simple(S_STRAIN, icons::HEART, k.strain, 40.f, 70.f, 90.f, "In shape", "A bit out of shape", "Out of shape", "Badly out of shape");  // (0.73.50: was Strain, sluggish)
    if (g_soakBy > 0 && (g_soakNow > 30.f || g_show == 3)) {  // (0.73.1) sweat soaked into the clothes, and the thirst of a long soak
        const float wet = g_soakNow;
        const int l = levelOf(wet, 40.f, 70.f, 90.f, was(S_SOAK));
        Tile& t = tile(S_SOAK, icons::SOAK, wet / 100.f, l, g_thirst > 0.5f && wet > 60.f ? "Soaked and thirsty" : l == 3 ? "Drenched" : l == 2 ? "Soaked through" : l == 1 ? "Sweaty clothes" : "Damp clothes", false);
        snprintf(t.num, sizeof t.num, "%.0f%%", wet);
    }
    if (g_now < r.comaUntil) tile(S_COMA, icons::COMA, float((r.comaUntil - g_now) / std::max(1.0, r.comaTotal)), 1, "Food coma", false);
    if (g_show == 1) for (int i : {int(S_WEIGHT)}) now[i].is = g_now - g_toldAt[i] < 8.0;
    for (int i = 0; i < STATS; ++i) {
        const bool other = i == S_WEIGHT ? strcmp(now[i].name, g_tiles[i].name) != 0 : now[i].level != g_tiles[i].level || (now[i].is && !g_tiles[i].is);
        if (other && g_now > 5.0) g_toldAt[i] = g_now;
        g_tiles[i] = now[i];
    }
}
int iconTexture(int i) {
    static int id[icons::ICONS], tries[icons::ICONS];
    static bool asked[icons::ICONS];
    if (i < 0 || i >= icons::ICONS) return -1;
    if (!asked[i]) {
        const std::string path = g_dir + "icon_" + icons::kFile[i] + ".png";
        {
            const std::vector<uint8_t> b = icons::png(icons::Icon(i));
            std::ifstream there(wpath(path), std::ios::binary);
            if (!there) { std::ofstream f(wpath(path), std::ios::binary | std::ios::trunc); if (f) f.write(reinterpret_cast<const char*>(b.data()), std::streamsize(b.size())); }
        }
        id[i] = createTexture(path.c_str()), asked[i] = id[i] >= 0 || ++tries[i] >= 3;
        if (id[i] < 0 && asked[i]) logAlways("status: the picture %s can't be shown: plain tiles instead", icons::kFile[i]);
    }
    return id[i];
}
void drawStatus(int who, int s) {
    if (g_show <= 0) return;
    statusGather(who, s);
    if (g_api && KEROSENE_API_HAS(g_api, get_state) && (g_api->get_state(C()) & KEROSENE_STATE_CLEAN_MODE)) return;
    static float wide = 16.f / 9.f, pxH = 1080.f;  // (pxH: the window's height in pixels, for the round icons)
    static double look = 0;
    if (g_now >= look) {
        look = g_now + 2.0;
        RECT rc;
        const HWND w = GetForegroundWindow();
        DWORD pid = 0;
        if (w && GetWindowThreadProcessId(w, &pid) && pid == GetCurrentProcessId() && GetClientRect(w, &rc) && rc.bottom > 100) wide = std::min(4.f, std::max(1.f, float(rc.right) / float(rc.bottom))), pxH = float(rc.bottom);
    }
    const float h = 0.034f * g_iconSize / 100.f, w = h / wide, gap = h * 0.22f, line = std::max(0.0015f, h * 0.06f);
    float y = g_iconY;
    const bool left = g_iconX > 0.5f;  // the words go to the middle of the screen
    static const uint32_t kRgb[4] = {0x8FA3AD, 0xE6C840, 0xE8872C, 0xD8402E};
    auto rgba = [](uint32_t rgb, float a) { return (rgb << 8) | uint32_t(std::max(1.f, std::min(255.f, a * 255.f))); };
    // (0.68.0) round: the overlay draws only rectangles, so a disc is thin rows, each as wide as the circle there. cy, ry: centre and
    // radius in screen heights; rx the radius in screen widths; from: only the part below this height (the fill, rising)
    // Rows lie on whole pixels, one or two high (no overlap: the colours are see-through and an overlap would show as a line).
    auto disc = [&](float cx, float cy, float rx, float ry, uint32_t c, float from) {
        const float px = 1.f / pxH, dy = px * std::max(1.f, std::round(2.f * ry * pxH / 40.f));
        const float first = std::floor((cy - ry) / px) * px, from_ = from < 0 ? -1.f : std::round(from / px) * px;
        for (float top = first; top < cy + ry; top += dy) {
            const float t0 = std::max(top, from_), bot = top + dy;
            if (bot <= t0) continue;
            const float mid = (t0 + bot) * 0.5f - cy, half = rx * std::sqrt(std::max(0.f, 1.f - (mid / ry) * (mid / ry)));
            if (half > 0.0002f) drawRect(cx - half, t0, 2.f * half, bot - t0, c);
        }
    };
    for (int i = 0; i < STATS; ++i) {
        const Tile& t = g_tiles[i];
        if (!t.is) continue;
        const float ago = float(g_now - g_toldAt[i]), x = g_iconX;
        const uint32_t rgb = i == S_WEIGHT ? 0x5A9FD6 : t.level == 0 && t.good ? 0x58B868 : kRgb[std::max(0, std::min(3, t.level))];
        const float pulse = t.level == 3 ? 0.10f * float(std::sin(g_now * 4.0)) : 0.f, fresh = ago < 1.f ? 0.35f * (1.f - ago) : 0.f;
        const float cx = x + w * 0.5f, cy = y + h * 0.5f, rx = w * 0.5f, ry = h * 0.5f;
        disc(cx, cy, rx + line / wide, ry + line, rgba(t.level || fresh > 0 ? rgb : 0x000000, 0.75f), -1.f);  // the ring
        disc(cx, cy, rx, ry, rgba(0x14181B, 0.80f), -1.f);
        const float f = std::max(0.f, std::min(1.f, t.fill));
        if (f > 0.01f) disc(cx, cy, rx, ry, rgba(rgb, std::min(1.f, 0.70f + pulse + fresh)), y + h * (1.f - f));
        const int tex = iconTexture(t.icon);
        if (tex >= 0) drawImage(tex, x + w * 0.18f, y + h * 0.18f, w * 0.64f, h * 0.64f, 0.95f);  // (0.68.0: smaller, inside the circle)
        else { const char c[2] = {t.name[0], 0}; drawText(c, x + w * 0.5f, y + h * 0.2f, h * 0.6f, rgba(0xFFFFFF, 0.95f), 1); }
        std::string text;
        if (g_names == 2 || (g_names == 1 && ago < 6.f && g_now > 8.0)) text = t.name;
        if (g_numbers && t.num[0]) text += (text.empty() ? "" : "  ") + std::string(t.num);
        if (!text.empty()) {
            const float size = h * 0.50f, tx = left ? x - 0.006f : x + w + 0.006f, ty = y + h * 0.24f;
            drawText(text.c_str(), tx + 0.0008f, ty + 0.0014f, size, rgba(0x000000, 0.8f), left ? 2 : 0);
            drawText(text.c_str(), tx, ty, size, rgba(0xFFFFFF, 0.9f), left ? 2 : 0);
        }
        y += h + gap;
        if (y > 0.97f) break;
    }
}

// ---- its page -------------------------------------------------------------------------------------------------------------------
void txtMood(void*, char* o, uint32_t n) {
    const float m = keptNow().mood;
    snprintf(o, n, "%.0f of 100: %s%s", m, m < 20 ? "miserable" : m < 40 ? "down" : m < 60 ? "all right" : m < 80 ? "good" : "on top of the world", g_mood.craves(g_now) ? ", has a craving" : "");
}
// (0.73.50) Out of Shape (was Long Run, "strain"): where it stands and what the last day did to it
void txtLong(void*, char* o, uint32_t n) {
    const Kept& k = keptNow();
    const char* word = k.strain >= 90.f ? "badly out of shape" : k.strain >= 70.f ? "out of shape" : k.strain >= 40.f ? "a bit out of shape" : "in shape";
    // (0.73.62) today so far: activity, sleep and food as they happened
    const float today = k.todayJunk - k.todayActive - k.todayRest - k.todayGood;
    if (k.lastMin < 0) return (void)snprintf(o, n, "%.0f of 100, %s. Today %+.1f (activity %+.1f, sleep %+.1f, food %+.1f)", k.strain, word, today, -k.todayActive, -k.todayRest, k.todayJunk - k.todayGood);
    snprintf(o, n, "%.0f of 100, %s. Today %+.1f (activity %+.1f, sleep %+.1f, food %+.1f). Last day: size %+.0f, ate more than used %+.0f", k.strain, word,
             today, -k.todayActive, -k.todayRest, k.todayJunk - k.todayGood, k.lastSize, k.lastFood);
}
// What it does now (mood.inc: the breath from 35 with Health Over Time, the out-of-puff spells past 0.35 of it, the mood's settling, the night)
void txtShapeFx(void*, char* o, uint32_t n) {
    const Kept& k = keptNow();
    const float h = Mood::by(g_health), s = Mood::to01((k.strain - 35.f) / 65.f) * h, mood = -0.06f * k.strain, night = -0.15f * k.strain * Mood::by(g_sleepBy);
    char puff[64] = "";
    if (h > 0 && s > 0.35f) snprintf(puff, sizeof puff, ", short out-of-puff spells after hard effort");
    else if (h > 0 && 35.f + 22.75f / h <= 100.f) snprintf(puff, sizeof puff, ", out-of-puff spells from %.0f", std::ceil(35.f + 22.75f / h));
    if (h <= 0) snprintf(o, n, "breath as usual (Health Over Time is off); mood %+.0f, sleep %+.0f", mood, night);
    else snprintf(o, n, "breath runs out up to %.0f%% sooner in effort%s; mood %+.0f, sleep %+.0f", 25.f * s, puff, mood, night);
}
// (0.67.0) the hub, on the page: where the mood settles and why, what moved it lately, what it does now, and last night
void txtSettle(void*, char* o, uint32_t n) {
    const Kept& k = keptNow();
    const float diet = life::weighs() ? Mood::starved(k) : 0.f;
    const Mood::Home h = Mood::homeOf(k, g_tight, diet, partOf(stageOf(g_run.who >= 0 ? g_run.who : LUCIA)), g_now);
    std::string s;
    char b[48];
    auto part = [&](float v, const char* what) { if (std::fabs(v) >= 0.5f) snprintf(b, sizeof b, ", %s %+.0f", what, v), s += b; };
    part(h.day, "the day"), part(h.size, "size"), part(h.tight, "tight clothes"), part(h.strain, "out of shape"), part(h.diet, "running on empty"), part(h.sleep, "last night");
    snprintf(o, n, "about %.0f%s", std::min(100.f, std::max(0.f, h.all)), s.c_str());
}
void txtPulls(void*, char* o, uint32_t n) {
    const Kept& k = keptNow();
    int ix[SRCS];
    for (int i = 0; i < SRCS; ++i) ix[i] = i;
    std::sort(ix, ix + SRCS, [&](int a, int b) { return std::fabs(k.pull[a]) > std::fabs(k.pull[b]); });
    std::string s;
    char b[48];
    for (int i : ix) if (std::fabs(k.pull[i]) >= 0.5f && s.size() < 150) snprintf(b, sizeof b, "%s%s %+.0f", s.empty() ? "" : ", ", kSrcName[i], k.pull[i]), s += b;
    snprintf(o, n, "%s", s.empty() ? "nothing much lately" : s.c_str());
}
void txtMoodFx(void*, char* o, uint32_t n) {
    const Kept& k = keptNow();
    const float m = Mood::tone(k), bad = Mood::badSleep(k, g_now);
    std::string s;
    char b[64];
    auto add = [&](float pct, const char* what) { if (std::fabs(pct) >= 1.f) snprintf(b, sizeof b, "%s%s %+.0f%%", s.empty() ? "" : ", ", what, pct), s += b; };
    add((g_mood.rate - 1.f) * 100.f, "pace"), add((g_mood.breathBack - 1.f) * 100.f, "breath back"), add((1.f - g_mood.breathUse) * 100.f, "breath lasts");
    add((Mood::trainBy(k, g_now) - 1.f) * 100.f, "training"), add((Mood::hurtBy(k, g_now) - 1.f) * 100.f, "jokes sting");
    if (bad > 0.05f) add(50.f * bad, "cravings");
    if (m < -0.1f) add(50.f * Mood::to01(-m), "stumbles");
    snprintf(o, n, "%s", s.empty() ? "nothing to speak of" : s.c_str());
}
void txtNight(void*, char* o, uint32_t n) {
    const Kept& k = keptNow();
    if (g_sleepBy <= 0) return (void)snprintf(o, n, "off");
    const float r = Mood::rested(k, g_now);
    snprintf(o, n, "%.0f of 100 (%s), %s", k.sleep, k.sleep >= 80 ? "wonderful" : k.sleep >= 60 ? "good" : k.sleep >= 40 ? "so-so" : k.sleep >= 20 ? "bad" : "barely slept",
             std::fabs(r) < 0.05f ? "worn off" : r > 0 ? "still rested" : "still tired");
}
std::string foodName(uint32_t item) {
    char b[64];
    const auto it = g_foods.find(item);
    if (it != g_foods.end() && !it->second.name.empty()) return it->second.name;
    if (const FoodRow* r = food::row(item)) return r->name;
    snprintf(b, sizeof b, "food %04X", (item ^ (item >> 16)) & 0xFFFF);
    return b;
}
void txtFood(uint32_t item, char* o, uint32_t n) {
    const auto it = g_foods.find(item);
    if (it == g_foods.end()) {
        const FoodRow* r = food::row(item);
        return (void)snprintf(o, n, r ? "%s (%.0f kcal)" : "%s", foodName(item).c_str(), r ? food::kcal(*r) : 0.f);
    }
    snprintf(o, n, "%s (%.0f kcal, had %d times)", foodName(item).c_str(), it->second.kcal, it->second.times[moodWho(g_run.who)]);
}
void txtFav(void*, char* o, uint32_t n) {
    const Kept& k = keptNow();
    if (!k.fav) return (void)snprintf(o, n, "none yet: eat the same thing three times");
    txtFood(k.fav, o, n);
}
void txtLastFood(void*, char* o, uint32_t n) {
    if (!g_lastItem) return (void)snprintf(o, n, "nothing yet since the mod started");
    txtFood(g_lastItem, o, n);
}
void txtCrave(void*, char* o, uint32_t n) {
    const Mood& m = g_mood;
    if (g_crave <= 0) snprintf(o, n, "off");
    else if (!life::weighs()) snprintf(o, n, "needs Calories and Weight");
    else if (partOf(g_run.stage) <= 0) snprintf(o, n, "from Chubby 1 on");
    else if (m.craves(g_now)) snprintf(o, n, "%s, for %.0f minutes more", craving(keptNow()).c_str(), std::max(1.0, (m.craveUntil - g_now) / 60.0));
    else if (m.craveNext > g_now) snprintf(o, n, "the next in about %.0f minutes", std::max(1.0, std::ceil((m.craveNext - g_now) / 60.0)));
    else snprintf(o, n, "soon");
}
void onFoodName(void*, const char* text) {
    if (!text || !g_lastItem) return notifyf("Living Large: eat something first");
    std::string t;
    for (const char* c = text; *c && t.size() < 40; ++c) if (uint8_t(*c) >= 32 && *c != '=' && *c != '#' && *c != ';') t += *c;
    while (!t.empty() && t.back() == ' ') t.pop_back();
    if (t.empty()) return;
    g_foods[g_lastItem].name = t, saveMood();
    notifyf("Living Large: that is called %s now", t.c_str());
}
void txtSeat(void*, char* o, uint32_t n) {
    if (g_run.seated != 1 || !g_cabin.model) return (void)snprintf(o, n, "not in one");
    const auto& r = g_rides[moodWho(g_run.who)];
    const auto it = r.find(g_cabin.model);
    if (g_cabin.cramped <= 0) return (void)snprintf(o, n, "room enough");
    snprintf(o, n, "cramped %.0f%%, felt %.0f%%, ride %d", g_cabin.cramped * 100.f, g_pinch * 100.f, it != r.end() ? it->second : 0);
}
void makeMood(void* c, KeroMenu main) {
    const KeroMenu page = g_api->menu_create(c, "Living Large Mood");
    g_api->add_link(c, main, "Mood and People", "How they feel, what strangers say, food, sleep and clothes, and where the weight goes.", page);
    g_api->add_info(c, page, "Mood", "Kind words, new outfits, favourite food, training and rest lift it; jokes, stares, hunger, sore feet, tight clothes and bad nights wear it down.", txtMood, nullptr);
    g_api->add_info(c, page, "Out of Shape", "The heart icon. It changes when a game day ends: a day past the game's Max adds 1 to 5 (more the larger), eating more than "
                    "they burned up to 3; activity takes up to 9 away, 0.9 an active minute (sprinting and climbing count whole, swimming 0.8, running half, cycling 0.4, "
                    "walking not). A day at or below the game's Max takes 5 away. 40: a bit out of shape, 70: out of shape, 90: badly.", txtLong, nullptr);
    g_api->add_info(c, page, "Out of Shape Now", "What it does now. From 35 the breath runs out sooner in effort, and further on come short out-of-puff spells after hard "
                    "effort (both with Health Over Time). It also lowers where the mood settles, and the night's sleep.", txtShapeFx, nullptr);
    g_api->add_info(c, page, "Settles Toward", "Where the mood drifts by itself over some minutes, and what puts it there: the day's luck, how they feel about their size, "
                    "tight clothes, being out of shape, running on empty, last night.", txtSettle, nullptr);
    g_api->add_info(c, page, "What Moves It", "What raised or lowered the mood in the last quarter of an hour or so: food, people, the body (hunger, sore feet, "
                    "out of breath, sweat, too full), rest and sleep, activity, looks and size.", txtPulls, nullptr);
    g_api->add_info(c, page, "Mood Effects Now", "What the mood and last night do now. Good: faster, breath back sooner and lasting longer, more from training. "
                    "Low or tired: slower (most in the morning after a bad night), short of breath, more cravings and stumbles, jokes sting more.", txtMoodFx, nullptr);
    g_api->add_info(c, page, "Last Night", "How well they slept: the hours (7 to 10 is best), snoring (the heavier, the likelier), a heavy meal or hunger at bedtime, "
                    "the mood and how out of shape they are then, sore feet, their own bed or not. It wears off over the day.", txtNight, nullptr);
    g_api->add_header(c, page, "Food");
    g_api->add_info(c, page, "Favourite Food", "Found by itself when they have had the same thing three times, or chosen with the button below. It lifts the mood, most of all during a craving.", txtFav, nullptr);
    g_api->add_info(c, page, "Craving", "Now and then they want something: the favourite, or something sweet, salty, fried, fresh and so on, by the time of day. Eating it lifts the mood, more the longer they waited; other food only takes the edge off. Holding out costs a little.", txtCrave, nullptr);
    g_api->add_info(c, page, "Last Food", "What was eaten or drunk last, and what it gave. The same thing again and again lifts the mood less.", txtLastFood, nullptr);
    if (KEROSENE_API_HAS(g_api, add_text_input)) g_api->add_text_input(c, page, "Name the Last Food", "Type what it was, for example Empanada.", "What was it?", "", onFoodName, nullptr);
    g_api->add_action(c, page, "Last Food Is the Favourite", "What was eaten or drunk last becomes the favourite.", [](void*) {
        if (!g_lastItem) return notifyf("Living Large: nothing eaten yet since the mod started");
        keptNow().fav = g_lastItem, notifyf("Living Large: that is the favourite now"), saveMood();
    }, nullptr);
    std::vector<KeroItem> saved;
    {
        static const char* const kAtt[] = {"Loves It", "Mixed", "Self-Conscious"};
        for (int w : {LUCIA, JASON}) {
            char label[48];
            snprintf(label, sizeof label, "%s: Feelings About Gaining", whoName(w));
            saved.push_back(g_api->add_list(c, page, label, "Experimental. Loves It: a gain on the scale and a bigger size lift the mood, jokes sting less, kind words more, tight clothes "
                            "bother less, the mirror is kinder. Self-Conscious: the other way round. Mixed: a gain feels good on a good day, bad on a bad one.",
                            kAtt, 3, w == LUCIA ? SELF_CONSCIOUS : MIXED, [](void* u, int32_t v) { g_att[moodWho(int(reinterpret_cast<intptr_t>(u)))] = std::max(0, std::min(2, int(v))); },
                            reinterpret_cast<void*>(intptr_t(w))));
        }
    }
    saved.push_back(g_api->add_int(c, page, "Food Prices", "All food and drink, in shops, at counters, machines and tables. 100%: the game's own prices, untouched.", food::g_price, 50, 1000, 25, "%d%%", [](void*, int32_t v) { food::g_price = std::max(50, std::min(1000, v)); }, nullptr));
    g_api->add_info(c, page, "Prices Now", "What stands in the game's price list at this moment.", food::txtPrices, nullptr);
    saved.push_back(g_api->add_toggle(c, page, "Calories by Item", "Every food and drink has its own calories (foods.ini in the mod's folder: change them there). Off: by the game's own points, as before. Needs Calories and Weight.", 1, [](void*, int32_t v) { food::g_byItem = v != 0; }, nullptr));
    struct Dial { const char *label, *desc; int* v; int most; };
    auto dial = [&](const Dial& d) {
        saved.push_back(g_api->add_int(c, page, d.label, d.desc, *d.v, 0, d.most, 10, "%d%%", [](void* u, int32_t v) { *static_cast<int*>(u) = std::max(0, std::min(300, v)); }, d.v));
    };
    static const Dial kShop[] = {
        {"Regulars", "Five visits to one place or chain: 5% off there. Fifteen: 10%. Thirty: 15%. A week of game days without a visit loses a step. One visit counts in three hours. 0: off.", &shop::g_regular, 200},
        {"Appetite Tax", "The first four things bought in a day are free of it; from then on each makes all food 5% dearer, up to 50%, until midnight. Water never counts. 0: off.", &shop::g_appetite, 200},
        {"Dear Districts", "Ocean Beach and Capri 30% dearer, the airport 40%, the better parts of the city 15%; small towns 10% cheaper, the country 20%. 0: the same everywhere.", &shop::g_district, 200},
        {"Special of the Day", "One taste is this much cheaper each day, told in the morning. 0: off.", &shop::g_special, 80},
        {"Healthy Costs More", "Fresh food and juice 30% dearer, fried, sweet and fizzy 10% cheaper. 0: off.", &shop::g_healthy, 200},
    };
    for (const Dial& d : kShop) dial(d);
    g_api->add_info(c, page, "Price Here", "The district, today's appetite, and how well they are known here.", shop::txtHere, nullptr);
    g_api->add_info(c, page, "Today's Special", "What is cheaper today.", shop::txtSpecial, nullptr);
    g_api->add_info(c, page, "Best Known At", "Where they have been most often, in this save.", shop::txtRegular, nullptr);
    saved.push_back(g_api->add_toggle(c, page, "Perks", "Good and bad sides earned by how they eat and live; each says how to get it and how it goes. Off: none of them.", 1, [](void*, int32_t v) { perk::g_on = v != 0; }, nullptr));
    static const char* const kPerk[][2] = {
        {"On the House", "Known at a place for 30 visits: every 5th visit brings a second portion for nothing, and its calories, wanted or not. Never over 85% full. Gone below 30 visits there."},
        {"Big Eater", "90% full on 5 of the last 7 days: a fifth more room before stuffed, a shorter food coma; but hungry a quarter sooner, more cravings. Gone after 3 days in a row under 60% full."},
        {"Comfort Food", "The favourite food while the mood is under 40 lifts it twice as much; again the same day half of that, then half again; 3 times a day. A new favourite counts after eating it 3 times."},
        {"Sugar Rush", "Something sweet or fizzy of 150 kcal or more: breath back 50% faster for a minute, then 90 s of a slump, 25% slower. Another during the slump ends it, but the next is twice as long."},
        {"Hearty Meal", "A meat meal of 600 kcal or more that leaves them 60 to 95% full: 10% less damage for two game hours, 5% slower. Gone at once past 95% full or out of breath. Again after six game hours."},
        {"Light Eater", "A whole day with 3 fresh things (fruit and juice count), nothing fried, sweet or fizzy, and 1200 kcal at least: conditioning grows 25% faster from midnight; cravings more often. Gone with the first fried, sweet or fizzy thing."},
        {"Known Around Here", "High 1 or heavier, mood 60 or more, and 15 visits at 3 places: near those places twice the kind words and no jokes; elsewhere a quarter more jokes. Gone after a whole day under mood 45."},
    };
    for (int p = 0; p < 7; ++p) g_api->add_info(c, page, kPerk[p][0], kPerk[p][1], [](void* u, char* o, uint32_t n) { perk::txt(int(reinterpret_cast<intptr_t>(u)), o, n); }, reinterpret_cast<void*>(intptr_t(p + 1)));
    static const Dial kFeel[] = {
        {"Mood Shows", "Low: slumped, a little slower, breath comes back slower. High: upright, breath comes back faster. 0: off.", &g_moodBy, 200},
        {"Cravings", "How often they want something; sooner when low or dieting hard. Giving in lifts the mood. Needs Calories and Weight. 0: off.", &g_crave, 200},
        {"Crash Diet", "Far too little food for a day or more: running on empty, grumpy, slower and hungrier; weight comes off slower and comes back faster. Needs Calories and Weight. 0: off.", &g_diet, 100},
        {"Health Over Time", "Being out of shape (the heart icon; the Mood page says how much) makes breath run out sooner and, after hard effort, brings a short "
                             "puffed-out spell. 0: off.", &g_health, 200},
        {"Bad Nights", "How much sleep matters: each night gets a quality (see Last Night). A good one helps the next day, a bad one drags it; both fade by evening. 0: off.", &g_sleepBy, 200},
        {"Stumbles", "Running on with hardly any breath left, they may miss a step. They never fall. 0: off.", &g_stumble, 200},
        {"Tight Clothes", "Each outfit remembers the weight it was new at. Outgrown: less breath and a lower mood; the rows below make it felt in play. Needs Calories and Weight. 0: off (and all of those).", &g_snug, 200},
        {"Seam Strain", "A tight outfit strains with what pulls at it: sitting down, getting up, sprinting, climbing, crouching, landing, a full stomach, soaked cloth. Rest and walking ease it. "
                        "Past 60 % a button may go, at 100 % a seam rips and the outfit stays open until it fits again. Other clothes start fresh. 0: a button now and then after a stumble, as before.", &g_seamBy, 300},
        {"Tight Fit Holds Back", "In a tight outfit, climbing, vaulting, jumping, crouching and the first steps of a sprint are a little slower (12 % at most at 100). Never stopped. A burst outfit lets go. 0: off.", &g_fitHold, 200},
        {"Tight Clothes in the Heat", "At midday a tight outfit brings more sweat and heat strain. A burst one half as much. Needs Midday Heat. 0: off.", &g_tightHeat, 200},
        {"Tight Clothes on Seats", "In a tight outfit, getting in and out of a car is slower, a seat eases sore feet less, and sitting strains the seams. 0: off.", &g_tightSeat, 200},
        {"Soaked Through", "Long sweat soaks the clothes: it stays after the effort, chafes and strains seams sooner, wears the mood, draws remarks, and long soaked without a drink, breath comes back slower. "
                           "Dries indoors or in a car fastest; a swim or rain rinses it, a drink cools. Needs Sweat. 0: off.", &g_soakBy, 200},
        {"Comfort Spots", "Sitting down on foot (benches, sofas, chairs) eases sore feet faster and lifts the mood. 0: off.", &g_comfort, 200},
        {"Body Sounds", "How loud: a growling stomach, hiccups, a burp, a sigh after a good meal, a button. 0: none.", &g_sounds, 100},
        {"Tight Seats", "Small, low cars pinch: a slower way in and out with a few heaves, creaking seats, hardly any rest while sitting in one. They get used to a model after some rides. Never in a fight or a chase. 0: off.", &g_tightBy, 200},
        {"Narrow Gaps", "Between two walls closer than the body is wide they squeeze through slowly; they never get stuck. 0: off.", &g_gapBy, 200},
        {"Doorways", "Wide hips and a narrow frame: they turn sideways before it, hips and all, belly and hips brush along it, and turn back behind it. Hardly slower, never in a fight or a chase. 0: off.", &g_doorBy, 200},
        {"Floating in Water", "Belly, chest and hips rise and drift slowly in the water, and jumping in makes a bigger splash. 0: off.", &g_waterBy, 200},
        {"Laughs and Coughs", "Experimental. The belly shakes with a laugh, a cough or a fright (a car just missing them), and a little as they speak. 0: off.", &g_laughBy, 250},
        {"Furniture Complains", "Experimental. Seats creak as they sit down, more often the heavier they are, and again as they get up; a loose chair is pushed back and scrapes over the floor. "
                                "A seat about to give way groans first, for about five seconds, with a line on the screen: get up in time and it holds. Flimsy ones give way most, benches least. "
                                "At home seats make no sound and never break. 0: off.", &g_furnBy, 300},
        {"Pushing Through Crowds", "Whoever stands or walks in the way is pushed aside, and says so; a little slower for a moment. Never in a fight. 0: off.", &g_crowdBy, 200},
        {"Sticky Seats", "Hot or sweaty, after a while on a seat (sooner when soaked through): sweaty skin clings to it as they get up and peels off with a sound, and the first steps are a little slower. Not about fitting: see Tight Seats. 0: off.", &g_stickBy, 200},
        {"Small Cars Under Weight", "Small cars lose some speed under a heavy driver, more uphill. Needs Movement on. 0: off.", &g_smallCars, 200},
        {"Gestures", "Lucia only. Standing still with empty hands, by how she is: a pat after a meal, tugging the top down in tight clothes, a stretch when sore, a hand on the belly. Never with a weapon, in a fight or while wanted. 100: about every half minute. 0: off.", &g_gest, 300},
        {"Arm Carriage", "Lucia only. Walking with wide hips: elbows a little bent, wrists lifted, the backs of the hands to the front. 0: the game's own arms.", &g_armCarry, 200},
        {"Gaze", "They look down when low, away from mean people, and at kind ones. 0: off.", &g_gaze, 200},
        {"Motorcycles Under Weight", "Motorcycles and scooters reach less speed under a heavy rider: 15 % less at Max. Needs Bicycles on. 0: off.", &g_weak, 200},
        {"Pleasantly Full", "Comfortably full (about a third to three quarters): the mood lifts slowly and breath comes back a little faster (8 % at 100). It comes and goes over half a minute or so. "
                            "Nearly empty or stuffed: nothing. Needs Calories and Weight. 0: off.", &g_pleasant, 200},  // (0.73.0)
        {"Getting Used to It", "They remember the size they are used to, and it slowly follows the real one: about three game days (sooner above 100). A whole size or more away from it, "
                               "they notice once and feel about it as Feelings About Gaining say; while a gain is new, jokes sting a self-conscious one a little more. 0: off.", &g_usedTo, 300},  // (0.73.0)
    };
    static const Dial kPeople[] = {
        {"How Often", "Experimental. 100: about once a minute or two in a busy street. 0: never.", &g_often, 300},
        {"Jokes", "Experimental. Strangers make fun of their size; also when out of breath, eating or sitting. 0: none.", &g_jokes, 300},
        {"Kind Words", "Experimental. Strangers say something nice; more in a new outfit and a good mood. 0: none.", &g_kind, 300},
        {"Stares", "Experimental. People who stand about turn to look. 0: none.", &g_stares, 300},
        {"Step Aside", "Experimental. People who stand in the way make a show of stepping aside. 0: none.", &g_aside, 300},
        {"Messages", "Experimental. A message now and then, mean or kind, as a notice. 0: none.", &g_messages, 300},
    };
    g_api->add_header(c, page, "How They Feel");
    for (const Dial& d : kFeel) dial(d);
    saved.push_back(g_api->add_toggle(c, page, "Shade Cools", "In the shade or indoors the midday heat doesn't count. Needs Midday Heat on.", 1, [](void*, int32_t v) { g_shadeOn = v != 0; }, nullptr));
    saved.push_back(g_api->add_toggle(c, page, "Hands Follow the Body", "Hands find the belly, hips, butt and back as they are now, whatever the size: palm, fingers and arm are laid on them.", 1, [](void*, int32_t v) { cfit::g_handsFit = v != 0; }, nullptr));
    g_api->add_info(c, page, "This Outfit", "How tight the clothes worn now are, how far the seams are strained, a button gone or a seam open, and how soaked they are.", txtOutfit, nullptr);  // (0.72.0)
    g_api->add_info(c, page, "This Vehicle", "How little room it has, and how much of that they feel now.", txtSeat, nullptr);
    saved.push_back(g_api->add_toggle(c, page, "Used to Each Car", "After some rides in the same model they know how to get in and out: up to 45 % less of Tight Seats. Off: every ride is as hard as the first.", 1,
                                      [](void*, int32_t v) { g_carsLearned = v != 0; }, nullptr));  // (0.73.67)
    g_api->add_info(c, page, "Usual Size", "The size the one played now is used to, and the size now (Getting Used to It).", [](void*, char* o, uint32_t n) {  // (0.73.0)
        const Kept& k = keptNow();
        const float now = life::stageNow(g_run.who);
        auto name = [](float s) { return kStageName[std::max(0, std::min(kStages - 1, int(std::lround(s))))]; };
        if (g_usedTo <= 0) snprintf(o, n, "off");
        else if (k.usual < 0 || now < 0) snprintf(o, n, "not known yet");
        else snprintf(o, n, "used to %s (%.1f), now %s (%.1f)", name(k.usual), k.usual + 1.f, name(now), now + 1.f);
    }, nullptr);
    g_api->add_header(c, page, "Strangers");
    for (const Dial& d : kPeople) dial(d);
    saved.push_back(g_api->add_toggle(c, page, "Lines as Game Subtitles", "What strangers say shows in the game's own subtitles, the speaker first (Stranger, Passer-by). Off: drawn over the speaker's head, as before. "
                                      "Also off when this ViceHook has no subtitle function.", 1, [](void*, int32_t v) { g_gameSubs = v != 0; }, nullptr));  // (0.73.1)
    g_api->add_header(c, page, "Figure");
    static const char* const kWhere[] = {"Evenly", "Belly", "Hips and Thighs", "Chest", "Arms and Back"};
    for (int w : {LUCIA, JASON}) {
        char label[48];
        snprintf(label, sizeof label, "%s: Where Weight Goes", whoName(w));
        g_api->add_list(c, page, label, "From now on, what they gain shows there most: all of it after 20 kg, on top of Body Shapes. Evenly: as Body Shapes has it. Needs Calories and Weight.",
                        kWhere, 5, g_fig[moodWho(w)], onFigure, reinterpret_cast<void*>(intptr_t(w)));
    }
    dial({"Figure Strength", "How much of it. 0: off.", &g_figPct, 200});
    saved.push_back(g_api->add_toggle(c, page, "Gradual Change", "From Chubby 1 on the body grows and shrinks with the scale a little at a time, also between two sizes. Off: in steps, one size to the next. "
                                      "Needs Calories and Weight.", 1, [](void*, int32_t v) { g_gradual = v != 0; }, nullptr));
    saved.push_back(g_api->add_toggle(c, page, "Burps", "One after eating a lot; the next only after the stomach has emptied a good part and they eat a lot again. How loud: Body Sounds. Needs Calories and Weight.", 1, [](void*, int32_t v) { g_burps = v != 0; }, nullptr));
    saved.push_back(g_api->add_list(c, page, "Seats That Break", "Experimental. Which seats Furniture Complains may break, outside the home. Never anything else.", kBreakable, 3, g_breaks, [](void*, int32_t v) { g_breaks = std::max(0, std::min(2, v)); }, nullptr));
    g_api->add_info(c, page, "Home", "Seats at home make no sound and never break. A home is learnt when they sleep there. Until one is known, that goes for every seat indoors.", txtHome, nullptr);
    g_api->add_action(c, page, "This Is Home", "Stand in their home: from now on no seat within 25 metres breaks.", [](void*) { g_homeAsk = true; }, nullptr);
    g_api->add_action(c, page, "Forget Homes", "All of them.", [](void*) { g_homes.clear(), saveHomes(), notifyf("Living Large: no home known now"); }, nullptr);
    g_api->add_header(c, page, "Try It");
    g_api->add_action(c, page, "Burp Now", "The sound and the mouth.", [](void*) { burpNow(); }, nullptr);
    g_api->add_action(c, page, "Good News", "Mood up by 20.", [](void*) { Mood::add(keptNow(), 20.f); }, nullptr);
    g_api->add_action(c, page, "Bad News", "Mood down by 20.", [](void*) { Mood::add(keptNow(), -20.f); }, nullptr);
    g_api->add_action(c, page, "Hear the Sounds", "One of the mod's body sounds each press, in turn. How loud: Body Sounds (0: none).", [](void*) { static int i = 0; hear(Noise(i++ % NOISES)); }, nullptr);
    g_api->add_action(c, page, "Somebody Speaks Now", "The nearest person within 15 metres says something: a joke, the next time something kind.", [](void*) { if (tryable()) g_speakNow = g_now; }, nullptr);
    static const char* const kTry[5] = {"Hand on the Belly", "Pat the Belly", "Tug the Top Down", "Stretch", "Both Hands on the Belly"};
    static const char* const kTryHelp[5] = {  // (0.71.13) what each one does
        "A hand comes to rest on the belly. Close the menu and stand still with empty hands.",
        "A pat on the belly, as after a meal. Close the menu and stand still with empty hands.",
        "Both hands tug the top down. Close the menu and stand still with empty hands.",
        "Hands to the back and a stretch. Close the menu and stand still with empty hands.",
        "One hand under the belly and one over it. Close the menu and stand still with empty hands."};
    for (int i = 0; i < 5; ++i)
        g_api->add_action(c, page, kTry[i], kTryHelp[i], [](void* u) { if (tryable()) g_pickWhat = int(reinterpret_cast<intptr_t>(u)), g_pickNow = g_now; }, reinterpret_cast<void*>(intptr_t(i < 4 ? i + 1 : int(arms::UNDER))));
    static const char* const kQuakes[3] = {"Laugh", "Cough", "A Fright"};
    for (int i = 0; i < 3; ++i) g_api->add_action(c, page, kQuakes[i], "The belly shakes as it does with one; no sound. From Chubby 1, not in the water. How much: Laughs and Coughs (0: nothing).", [](void* u) { if (tryable()) g_quakeWhat = int(reinterpret_cast<intptr_t>(u)), g_quakeAsk = g_now; }, reinterpret_cast<void*>(intptr_t(i + 1)));
    g_api->add_action(c, page, "The Chair Gives Way", "Sit down first (on foot: a bench, a chair). They end up on the ground; a step and they get up.", [](void*) { if (tryable()) g_chairAsk = g_now; }, nullptr);
    g_api->add_action(c, page, "Crave Now", "A craving starts at once. Needs Cravings above 0 and Calories and Weight on, from Chubby 1, with the stomach under 70 % full.", [](void*) { if (tryable()) g_mood.craveUntil = -1, g_mood.craveNext = g_now; }, nullptr);
    g_api->add_action(c, page, "Hiccup Now", "One hiccup: the sound, the head and the jaw. How loud: Body Sounds (0: no sound).", [](void*) { hear(HICCUP), cfit::g_hicAt.store(int64_t((cfit::clockNow() + 0.02) * 1e6)); }, nullptr);
    g_api->add_action(c, page, "Pop a Button", "What a burst seam or button does to the clothes worn now; other clothes are whole again.", [](void*) { hear(RIP), gape(); }, nullptr);
    g_api->add_action(c, page, "Limp Now", "Six seconds of the limp a hard landing gives, and the few seconds of walking after it; no fall, no health lost. Needs Heavy Gait on; how strong: Limp Strength. Close the menu and walk.", [](void*) { if (tryable()) g_limpAsk = g_now; }, nullptr);
    g_api->add_action(c, page, "Stumble Now", "A missed step: the body pitches forward for a moment; they never fall. On foot, from Chubby 1. Close the menu and walk.", [](void*) { if (tryable()) g_mood.tripAt = g_now; }, nullptr);
    for (KeroItem i : saved) g_api->item_set_saved(c, i, 1);
}

// ---- the status icons' page
void makeStatus(void* c, KeroMenu main) {
    const KeroMenu page = g_api->menu_create(c, "Living Large Status Icons");
    g_api->add_link(c, main, "Status Icons", "Small pictures on the screen for weight, food, mood, sore feet, chafing, tight clothes and the rest: what shows, where, how large.", page);
    static const char* const kShow[] = {"Off", "When They Matter", "Main Ones Always", "All Always"};
    static const char* const kNames[] = {"Never", "On a Change", "Always"};
    std::vector<KeroItem> saved;
    saved.push_back(g_api->add_list(c, page, "Show", "Main ones: weight, food and mood. The others come up when they matter: yellow, orange, then red.", kShow, 4, g_show, [](void*, int32_t v) { g_show = std::max(0, std::min(3, int(v))); }, nullptr));
    saved.push_back(g_api->add_list(c, page, "Names", "The words beside the pictures. On a change: for some seconds.", kNames, 3, g_names, [](void*, int32_t v) { g_names = std::max(0, std::min(2, int(v))); }, nullptr));
    saved.push_back(g_api->add_toggle(c, page, "Numbers", "Kilograms and percent beside the pictures.", 1, [](void*, int32_t v) { g_numbers = v != 0; }, nullptr));
    // (0.73.67)
    saved.push_back(g_api->add_toggle(c, page, "Weight in Pounds", "Weights the mod shows (these icons, the menu's readings, its notices and the mirror) in pounds instead of kilograms. Sizes stay in centimetres.", 0,
                                      [](void*, int32_t v) { g_lbs.store(v != 0); }, nullptr));
    saved.push_back(g_api->add_float(c, page, "Across", "Where they start, from the left edge (share of the screen). Right of the middle the words go to the left.", g_iconX, 0.f, 0.98f, 0.002f, "%.3f", [](void*, float v) { if (std::isfinite(v)) g_iconX = std::max(0.f, std::min(0.98f, v)); }, nullptr));
    saved.push_back(g_api->add_float(c, page, "Down", "How far down the first one is (share of the screen).", g_iconY, 0.f, 0.95f, 0.005f, "%.3f", [](void*, float v) { if (std::isfinite(v)) g_iconY = std::max(0.f, std::min(0.95f, v)); }, nullptr));
    saved.push_back(g_api->add_int(c, page, "Size", "How large.", g_iconSize, 50, 250, 10, "%d%%", [](void*, int32_t v) { g_iconSize = std::max(50, std::min(250, v)); }, nullptr));
    // (0.73.5) the game's notices at the side, and the tips (news.inc)
    saved.push_back(g_api->add_toggle(c, page, "On-Screen Tips", "Short tips, once each, the first time something happens: what helps and where its setting is. Off: none.", 1,
                                      [](void*, int32_t v) { tips::g_on = v != 0; }, nullptr));
    saved.push_back(g_api->add_int(c, page, "Minutes Between Tips", "The least time between two tips.", 4, 2, 30, 1, "%d min",
                                   [](void*, int32_t v) { tips::g_gapMin = std::max(2, std::min(30, int(v))); }, nullptr));
    saved.push_back(g_api->add_toggle(c, page, "Notices in the Game's Feed", "The mod's lines show in the game's notices at the side. Off: in Kerosene's box. Menu answers always use Kerosene.", 1,
                                      [](void*, int32_t v) { news::g_feed = v != 0; }, nullptr));
    saved.push_back(g_api->add_toggle(c, page, "Fitness as Phone Cards", "The Fitness app's lines (a new tier, the day's report, a new stage) come in a box like the game's Fitness notification: a title, the text, a ring and the app's icon. Off: notices.", 1,
                                      [](void*, int32_t v) { news::g_cards = v != 0; }, nullptr));  // (0.73.67; 0.73.82: our drawn box)
    // (0.73.82) the box's place and size (fitbox.inc)
    saved.push_back(g_api->add_float(c, page, "Fitness Box Across", "Where its right edge is, from the left edge (share of the screen).", fitbox::g_x, 0.3f, 1.f, 0.005f, "%.3f", [](void*, float v) { if (std::isfinite(v)) fitbox::g_x = std::max(0.3f, std::min(1.f, v)); }, nullptr));
    saved.push_back(g_api->add_float(c, page, "Fitness Box Down", "Where its bottom is, from the top (share of the screen).", fitbox::g_y, 0.2f, 1.f, 0.005f, "%.3f", [](void*, float v) { if (std::isfinite(v)) fitbox::g_y = std::max(0.2f, std::min(1.f, v)); }, nullptr));
    saved.push_back(g_api->add_int(c, page, "Fitness Box Size", "How large.", fitbox::g_size, 50, 200, 10, "%d%%", [](void*, int32_t v) { fitbox::g_size = std::max(50, std::min(200, int(v))); }, nullptr));
    g_api->add_action(c, page, "Show a Fitness Box", "One with sample words, to see where it sits and how large it is.", [](void*) { fitbox::g_testAsk.store(true); }, nullptr);
    saved.push_back(g_api->add_int(c, page, "Notice Seconds", "How long a notice stays up. Tips stay 9 s.", 5, 3, 15, 1, "%d s",
                                   [](void*, int32_t v) { news::g_secs = std::max(3, std::min(15, int(v))); }, nullptr));
    saved.push_back(g_api->add_toggle(c, page, "Name in Colour", "\"Living Large\" in yellow at the start of each notice. Off: plain.", 1,
                                      [](void*, int32_t v) { news::g_colour = v != 0; }, nullptr));
    for (KeroItem i : saved) g_api->item_set_saved(c, i, 1);
    g_api->add_header(c, page, "What They Mean");
    static const char* const kMeans[][2] = {{"Scale", "weight"}, {"Fork and Knife", "how full they are"}, {"Face", "mood"}, {"Footprint", "sore feet and back"}, {"Two Legs", "chafed thighs"}, {"Shirt", "tight clothes"},
        {"Steering Wheel", "a tight seat or gap"}, {"Burger", "a craving"}, {"Sun", "heat"}, {"Moon", "slept badly"}, {"Heart", "out of shape (Mood page: what adds to it)"}, {"Lungs", "breath, if the bar is off"}, {"Spiral", "food coma"}};
    for (const auto& m : kMeans) g_api->add_info(c, page, m[0], "The tile fills from below. Grey: fine, green: good, yellow, orange, red: worse.", [](void* u, char* o, uint32_t n) { snprintf(o, n, "%s", static_cast<const char*>(u)); }, const_cast<char*>(m[1]));
}
