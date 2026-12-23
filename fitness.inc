// Living Large: the exercise loop and the mirror (0.62.0), inside namespace life, in lifestyle.inc before effort().
//   calories   made plain: today in, used by the body at rest and by effort, and what that does to the scale
//   resting    a fitter body uses more at rest: up to a tenth more at conditioning 100
//   workouts   5 minutes of effort with no break over a minute: conditioning, mood, an afterburn for half an hour;
//              but hungry sooner for that half hour. Days in a row make a streak, and a streak builds conditioning faster
//   mirror     Mirror Check: a look from the side, hands where the mood puts them, the scale and the tape, and what they think of it.
//              At home it happens by itself once a game day, when they stand still for a while

float workHunger(int w) { return w >= 0 && w < 2 && g_workOn && g_now < g_work[w].hungryUntil ? 1.2f : 1.f; }
float restBy(int w) { return 1.f + 0.10f * std::min(100.f, std::max(0.f, cond(w))) / 100.f; }
float condStreakBy(int w) { return g_workOn && g_work[w].streak >= 3 && g_work[w].lastDay >= g_day - 1 ? 1.15f : 1.f; }

void workDone(int w) {
    Work& k = g_work[w];
    const float secs = k.secs, kc = k.kcal;
    k.secs = 0, k.kcal = 0;
    if (!g_workOn || secs < kWorkSecs) return;
    if (k.todayDay != g_day) k.todayDay = g_day, k.today = 0;
    ++k.today;
    if (k.lastDay == g_day - 1) ++k.streak;
    else if (k.lastDay != g_day) k.streak = 1;
    k.lastDay = g_day;
    k.afterRate = 0.15f * kc / kAfter, k.afterUntil = g_now + kAfter, k.hungryUntil = g_now + kAfter;
    fx::Mood::add(fx::g_kept[fx::moodWho(w)], 3.f + std::min(5.f, secs / 300.f), fx::SRC_ACTIVE);
    if (g_track) {  // a little conditioning for the whole of it, more with a streak; still within the day's most
        Today& t = g_today[w];
        const float cap = fx::g_cfg.condDayCap * fx::perk::condBy(fx::moodWho(w)) * condStreakBy(w),
                    pts = std::max(0.f, std::min(cap - t.points, (k.streak >= 3 ? 1.f : 0.5f) * fx::Mood::trainBy(fx::g_kept[fx::moodWho(w)], g_now)));
        g_cond[w] = std::min(100.f, cond(w) + pts), t.points += pts;
    }
    g_lifeDirty = true;
    char streak[48] = "";
    if (k.streak >= 2) snprintf(streak, sizeof streak, " %d days in a row.", k.streak);
    acted("Workouts");
    logf("lifestyle: %s's workout: %.0f s, %.0f kcal, %.0f more over half an hour, streak %d", whoName(w), secs, kc, 0.15f * kc, k.streak);
    if (fx::on(fx::NOTICES)) newsf(news::TOAST | news::LONG, "Living Large: a workout, %d min and %.0f kcal (%.0f more over the next half hour). Hungry sooner for a while.%s", int(secs / 60.f), kc, 0.15f * kc, streak);
}
// From effort(): seconds of effort and the burn (points) just now
void workStep(int w, float seconds, float burn) {
    Work& k = g_work[w];
    if (seconds <= 0 && burn <= 0) return;
    if (g_now - k.lastMove > kBreak) workDone(w);
    if (seconds > 0) k.lastMove = g_now, k.secs += seconds;
    k.kcal += 3.f * burn;
}
void workTick(int w) {  // once a second
    Work& k = g_work[w];
    if (k.secs > 0 && g_now - k.lastMove > kBreak) workDone(w);
    if (g_workOn && g_now < k.afterUntil) g_effortKcal[w] += k.afterRate;
    if (k.lastDay >= 0 && k.lastDay < g_day - 1 && k.streak) logf("lifestyle: %s's streak of %d days is over", whoName(w), k.streak), k.streak = 0, g_lifeDirty = true;
}

// ---- the rows
void txtCalories(void*, char* o, uint32_t n) {
    const int w = pageWho();
    if (!g_kcalOn) return (void)snprintf(o, n, "Calories and Weight is off (Weight and Measurements)");
    const Today& t = g_today[w];
    const float active = 3.f * t.burn, body = std::max(0.f, t.used - active), over = t.eaten - t.used;
    const float kg = over > 0 ? over * kcal::kGain * g_gainPct / 100.f : over * kcal::kLose * g_losePct / 100.f;
    snprintf(o, n, "in %.0f, used %.0f (body %.0f, effort %.0f): %+.0f kcal, about %+.2f kg once digested", t.eaten, t.used, body, active, over, kg);
}
void txtWork(void*, char* o, uint32_t n) {
    const int w = pageWho();
    const Work& k = g_work[w];
    if (!g_workOn) return (void)snprintf(o, n, "off");
    char b[200];
    int len = snprintf(b, sizeof b, "today %d", k.todayDay == g_day ? k.today : 0);
    if (k.streak >= 2 && k.lastDay >= g_day - 1) len += snprintf(b + len, sizeof b - len, ", %d days in a row%s", k.streak, k.streak >= 3 ? " (conditioning +15%)" : "");
    if (k.secs > 0 && g_now - k.lastMove <= kBreak) len += snprintf(b + len, sizeof b - len, ", now %d:%02d of 5:00", int(k.secs) / 60, int(k.secs) % 60);
    if (g_now < k.afterUntil) snprintf(b + len, sizeof b - len, ", afterburn and hunger %d min", int((k.afterUntil - g_now) / 60.0) + 1);
    snprintf(o, n, "%s; resting burn +%.0f%% from conditioning", b, (restBy(w) - 1.f) * 100.f);
}

// ---- the mirror
double g_mirrorAt = -1e9, g_mirrorAsk = -1;
double g_stillSince = -1;
const char* const kMirrorGood[] = {
    "%s turns to the side and smiles: soft, round, and it suits them.", "%s gives the belly a pat in the mirror. More to love, and they know it.",
    "The new curves are growing on %s. In every sense.", "%s takes a long, pleased look from the side and stands a little taller."};
const char* const kMirrorSo[] = {
    "%s takes a long look from the side. Bigger again, no doubt about it.", "%s smooths the top over the belly. It doesn't stay smooth.",
    "%s checks the front, then the side, then the front again. Hard to say what to think."};
const char* const kMirrorLow[] = {
    "%s tugs at the top. It used to fit.", "A sigh at the mirror: the waistband doesn't lie, and %s knows it.",
    "From the side it's hard to ignore. %s thinks maybe tomorrow should be a lighter day.", "%s turns away from the mirror a little sooner than meant to."};
// (0.67.0) What the mirror says, in a box of its own in the top left corner: the game's notices cut it off after a line or two.
std::string g_mirrorText;
double g_mirrorShown = -1e9;
constexpr double kMirrorSecs = 16.0;
void drawMirror() {
    const double age = g_now - g_mirrorShown;
    if (g_mirrorText.empty() || age < 0 || age > kMirrorSecs) return;
    const float fade = float(std::min(1.0, std::min(age / 0.4, (kMirrorSecs - age) / 1.2)));
    constexpr float x = 0.014f, y = 0.035f, w = 0.30f, size = 0.0185f, gap = 0.0215f, pad = 0.008f;
    constexpr size_t kWide = 58;  // letters to a line at that size (16:9)
    std::vector<std::string> lines;
    for (size_t a = 0; a < g_mirrorText.size();) {  // by paragraph, then by word
        size_t e = g_mirrorText.find('\n', a);
        if (e == std::string::npos) e = g_mirrorText.size();
        std::string line, para = g_mirrorText.substr(a, e - a);
        for (size_t p = 0; p <= para.size();) {
            size_t q = para.find(' ', p);
            if (q == std::string::npos) q = para.size();
            const std::string word = para.substr(p, q - p);
            if (!line.empty() && line.size() + 1 + word.size() > kWide) lines.push_back(line), line.clear();
            line += (line.empty() ? "" : " ") + word;
            p = q + 1;
        }
        lines.push_back(line);
        a = e + 1;
    }
    auto rgba = [](uint32_t rgb, float o) { return (rgb << 8) | uint32_t(std::max(1.f, std::min(255.f, o * 255.f))); };
    const float h = pad * 2.f + gap * float(lines.size());
    drawRect(x, y, w, h, rgba(0x101418, 0.72f * fade));
    drawRect(x, y, 0.0025f, h, rgba(0xF2C33D, 0.9f * fade));
    for (size_t i = 0; i < lines.size(); ++i)
        drawText(lines[i].c_str(), x + pad + 0.003f, y + pad + gap * float(i), size, rgba(i == 0 ? 0xF2C33D : 0xF3ECEE, 0.95f * fade), 0);
}
void mirrorCheck(int w, bool asked) {
    fx::Kept& k = fx::g_kept[fx::moodWho(w)];
    const int mood = int(k.mood), s = stageOf(w);
    const int felt = mood + (k.att == fx::LOVES ? 10 : k.att == fx::SELF_CONSCIOUS ? -10 : 0);  // (0.67.0) Feelings About Gaining
    const int idx = int(fx::rnd01() * 97.f);
    const char* line = felt >= 55 ? kMirrorGood[idx % std::size(kMirrorGood)] : felt < 40 ? kMirrorLow[idx % std::size(kMirrorLow)] : kMirrorSo[idx % std::size(kMirrorSo)];
    char said[400], kg[96] = "", waist[64] = "";
    snprintf(said, sizeof said, line, whoName(w));
    if (const float now = sizeNow(w, 0); now > 0) {
        const std::vector<Tape> had = tapesOf(w, 40);
        const Tape* then = nullptr;
        for (const Tape& t : had) { if (t.v[0] > 0) then = &t; if (then && t.ago >= 7) break; }
        if (then) snprintf(kg, sizeof kg, ", %.1f kg (%+.1f in %d day%s)", now, now - then->v[0], then->ago, then->ago == 1 ? "" : "s");
        else snprintf(kg, sizeof kg, ", %.1f kg", now);
    }
    if (const float cm = sizeNow(w, 2); cm > 0) snprintf(waist, sizeof waist, ", waist about %.0f cm", cm);
    fx::Mood::add(k, felt >= 55 ? 3.f : felt < 40 ? -2.f : 0.5f, fx::SRC_LOOKS);
    fx::g_pickWhat = felt >= 55 ? int(cfit::arms::UNDER) : felt < 40 ? int(cfit::arms::TUG) : int(cfit::arms::REST), fx::g_pickNow = g_now;  // (the hands: body.inc)
    g_mirrorAt = g_now, g_mirrorDay[w] = g_day;
    acted(asked ? "Mirror Check" : "Mirror Check at Home");
    logf("mirror: %s, %s%s%s, mood %d%s", whoName(w), s < 0 ? "?" : kStageName[s], kg, waist, mood, asked ? " (asked)" : " (at home)");
    char head[256];
    snprintf(head, sizeof head, "Mirror Check: %s, %s%s%s", whoName(w), s < 0 ? "?" : kStageName[s], kg, waist);
    g_mirrorText = std::string(head) + "\n" + said + "\nMood " + std::to_string(mood) + (felt >= 55 ? ": feeling good about it." : felt < 40 ? ": a low day." : ": somewhere in between.") +
                   (k.sleep < 40.f && g_now - k.wokeAt < 2880.0 ? " Tired eyes from last night." : ""),
    g_mirrorShown = g_now;
}
void mirrorTick(int w) {  // once a second
    if (g_mirrorAsk > 0) {
        if (g_now - g_mirrorAt < 20.0) notifyf("Living Large: a moment, the last look was just now");
        else mirrorCheck(w, true);
        g_mirrorAsk = -1;
        return;
    }
    const auto me = fx::g_run.ped;
    const bool still = me.valid() && ENTITY::GET_ENTITY_SPEED(me) < 0.1f && !PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE) && !WEAPON::IS_PED_ARMED(me, 7) &&
                       !PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(me, FALSE) && !g_scene;
    if (!still) { g_stillSince = -1; return; }
    if (g_stillSince < 0) g_stillSince = g_now;
    if (g_mirrorHome && fx::atHome() && g_mirrorDay[w] != g_day && g_now - g_stillSince > 8.0 && g_now - g_mirrorAt > 600.0 && stageOf(w) > kVanillaMax) mirrorCheck(w, false);
}
