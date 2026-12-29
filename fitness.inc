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
double g_stillSince = -1, g_mirrorSeen = -1e9;
bool g_mirrorScene = false;
// (0.73.75) The game's mirrors: their model names from the game's file list (vehicle mirrors, mirror balls, signs and props left out)
const char* const kMirrors[] = {
    "bk04_apt1b_bathroom_mirror_glass", "bk04_apt1b_player_bath_mirror", "bk04_apt1b_player_mirror", "bk04_apt1b_staff_mirror", "bk04_apt1b_toilet_mirror",
    "bk04_apt1b_vanity_mirror", "bk04_apt1b_vanity_mirror_glass", "bk04_aptf1b_staff_mirror", "bk04_aptf1b_toilet_mirror", "bk04_aptf1b_vanity_mirror",
    "bk04_aptf1b_vanity_mirror_glass", "dn25_rfa_1_bathroom_mirror", "ds09_apt1b_gym_mirror", "id23d_gun_1_gf_shop_floor_mirror", "int_dn02b_clb_1_mirror_01",
    "int_hsb1b_bedroom_mirror", "int_hse_10_gfa_bth2_mirror_1", "int_hse_10_gfa_bth_mirror_1", "int_yht_2_bath_mirror", "lo_int101_mot_1_gfc_mirror",
    "lo_int101_mot_1_gfc_mirrorframe", "mint_am_mirror_deco_01a", "mint_am_mirror_framed_01a", "mint_am_mirror_framed_03a", "mint_am_mirror_wall_01a", "mint_am_mirror_wall_01b",
    "mint_am_mirror_wall_01c", "mint_am_mirror_wall_01d", "mint_am_mirror_wall_03a", "mint_am_mirror_wall_03b", "mint_am_mirror_wall_04a", "mint_am_mirror_wall_05a",
    "mint_am_mirror_wall_06a", "mint_dn02b_clb1b_mirror_toilet_01a", "mint_dn20_jwl_1_mirror_01a", "mint_dn28_off1b_mirror_01a", "mint_ds23_whs_1_mirror_01a",
    "mint_int_del_14_mirror_01a", "mint_ky40_sho_2_mirror_01a", "mint_lo_pen01_abd1b_mirror_01a", "mint_mirror_fur_01a", "mint_mirror_long_01a", "mint_mirror_shoe_01a",
    "mint_mirror_stand_01a", "mint_mirror_stand_l_01a", "mint_mirror_stand_m_01a", "mint_mirror_stand_s_01a", "mint_mirror_vanity_01a", "mint_mirror_vanity_01b",
    "mint_mirror_wall_02a", "mint_mirror_wall_clean_01a", "mint_mirror_wall_crack_01a", "mint_mirror_wall_cracked_m_01a", "mint_mirror_wall_l_01a", "mint_mirror_wall_l_02a",
    "mint_mirror_wall_l_03a", "mint_mirror_wall_l_04a", "mint_mirror_wall_l_05a", "mint_mirror_wall_l_06a", "mint_mirror_wall_l_07a", "mint_mirror_wall_l_08a",
    "mint_mirror_wall_l_09a", "mint_mirror_wall_l_10a", "mint_mirror_wall_l_11a", "mint_mirror_wall_l_12a", "mint_mirror_wall_l_13a", "mint_mirror_wall_l_14a",
    "mint_mirror_wall_l_15a", "mint_mirror_wall_m_01a", "mint_mirror_wall_m_02a", "mint_mirror_wall_m_03a", "mint_mirror_wall_m_03b", "mint_mirror_wall_m_04a",
    "mint_mirror_wall_m_04b", "mint_mirror_wall_m_05a", "mint_mirror_wall_m_06a", "mint_mirror_wall_m_07a", "mint_mirror_wall_m_08a", "mint_mirror_wall_m_09a",
    "mint_mirror_wall_m_10a", "mint_mirror_wall_m_11a", "mint_mirror_wall_m_12a", "mint_mirror_wall_m_13a", "mint_mirror_wall_m_14a", "mint_mirror_wall_m_15a",
    "mint_mirror_wall_m_16a", "mint_mirror_wall_m_16b", "mint_mirror_wall_s_01a", "mint_mirror_wall_s_02a", "mint_mirror_wall_s_03a", "mint_mirror_wall_s_04a",
    "mint_mirror_wall_s_05a", "mint_mirror_wall_s_06a", "mint_mirror_wall_s_07a", "mint_nb15b_hot1b_mirror_gym_01a", "mint_nb24_gym2b_mirror_toilet_01a",
    "mint_nm05_har_1_mirror_01a", "mint_nm05_har_1_mirror_02a", "mint_nm19_clb1b_mirror_backstage_01a", "mint_sn11_jwl_mirror_entrance_01a",
    "mint_tw10_04_stp1b_dressing_mirror_01a", "mint_vi08_man1b_mirror_gym_01a", "mint_worktop_barber_mirror_03a", "nb15b_hot1b_gym_changing_f_mirror",
    "nb15b_hot1b_gym_changing_m_mirror", "nb15b_hot1b_mirror05", "nb15b_hot1b_mirror_01c", "nm16_apt1b_bathroom_mirror", "prop_am_bedroom_mirror_01a",
    "prop_am_table_makeup_01a_mirror", "sb05_apt1b_foyer_mirror", "sb27_mal1b_toilet_1_mirror_01", "sb27_mal1b_toilet_2_mirror_01", "sb44b_apt1b_mirrorframe",
    "ss07_stp1_gfa_mirrors",
};
bool isMirror(uint64_t key) {
    static std::set<uint64_t> all;
    if (all.empty()) {
        for (const char* n : kMirrors) all.insert(g_api->model_key(C(), n));
        all.erase(0);
    }
    return key && all.count(key);
}
// What is straight ahead of the face, up to 1.6 m (a probe once a second): a mirror? Logs what it finds, mirror or not, a few times
bool atMirror(const Ped& me) {
    static double last = -1;
    static bool was = false;
    if (g_now - last < 1.0) return was;
    last = g_now;
    const Vector3 p = ENTITY::GET_ENTITY_COORDS(me, FALSE), f = ENTITY::GET_ENTITY_FORWARD_VECTOR(me), h = fx::vec3(p.x, p.y, p.z + 0.62f);  // (about the eyes: the entity is at the hips)
    const Vector3 to = fx::vec3(h.x + f.x * 1.6f, h.y + f.y * 1.6f, h.z - 0.10f);
    const int t = SHAPETEST::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(h, to, 1 | 16, me, 7);
    alignas(16) uint64_t hit[2] = {}, end[2] = {}, n[2] = {}, ent[2] = {};
    const uint32_t st = vh::invoke<uint32_t>(0xAEF704E212175383ull, t, hit, end, n, ent, FALSE);
    Entity e;
    e.a = ent[0], e.b = ent[1];
    const uint64_t key = st == 2 && (hit[0] & 0xFF) ? fx::modelOf(e) : 0;
    const bool now = isMirror(key);
    static int told = 0;
    static uint64_t lastKey = 0;
    if (key != lastKey && told < 30) {
        ++told;
        if (now) logf("mirror: in front of a mirror (model %016llX)", (unsigned long long)key);
        else if (key) logf("mirror: in front of something not on the mirror list (model %016llX)", (unsigned long long)key);
    }
    lastKey = key;
    return was = now;
}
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
void mirrorCheck(int w, bool asked, bool hands = true) {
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
        if (then) snprintf(kg, sizeof kg, ", %.1f %s (%+.1f in %d day%s)", wtv(now), wtu(), wtv(now - then->v[0]), then->ago, then->ago == 1 ? "" : "s");
        else snprintf(kg, sizeof kg, ", %.1f %s", wtv(now), wtu());
    }
    if (const float cm = sizeNow(w, 2); cm > 0) snprintf(waist, sizeof waist, ", waist about %.0f cm", cm);
    fx::Mood::add(k, felt >= 55 ? 3.f : felt < 40 ? -2.f : 0.5f, fx::SRC_LOOKS);
    if (w == LUCIA && hands) fx::g_pickWhat = felt >= 55 ? int(cfit::arms::UNDER) : felt < 40 ? int(cfit::arms::TUG) : int(cfit::arms::REST), fx::g_pickNow = g_now;  // (the hands: body.inc; 0.73.59: Lucia's only)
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
    // (0.73.75) At a mirror, not anywhere at home (the user: "Needs in-game interaction with mirror objects"). A look straight ahead from the
    // face finds what is in front of them; the game's mirrors by their model names (its file list). Also after the game's own mirror
    // interaction at a safehouse (scripted@safehouse@sfh_mirror_interaction@lucia): an anim scene that plays while they face a mirror
    const bool facing = g_mirrorHome && fx::atHome() && me.valid() && !PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE) && atMirror(me);
    if (facing) g_mirrorSeen = g_now;
    const bool scene = me.valid() && fx::sceneMayBe() && ANIMSCENE::IS_ENTITY_PLAYING_ANIM_SCENE(me, 0, Entity{});
    if (scene && g_now - g_mirrorSeen < 4.0) g_mirrorScene = true;
    if (!scene && g_mirrorScene) {  // the game's own look in the mirror is over: ours follows it, in words only (the game moved the hands)
        g_mirrorScene = false;
        static int said = 0;
        if (said++ < 20) logf("mirror: the game's mirror interaction ended at a mirror");
        if (g_mirrorDay[w] != g_day && g_now - g_mirrorAt > 120.0 && stageOf(w) > kVanillaMax) mirrorCheck(w, false, false);
    }
    const bool still = me.valid() && ENTITY::GET_ENTITY_SPEED(me) < 0.1f && !PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE) && !WEAPON::IS_PED_ARMED(me, 7) &&
                       !PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(me, FALSE) && !g_scene;
    if (!still || !facing) { g_stillSince = -1; return; }
    if (g_stillSince < 0) g_stillSince = g_now;
    if (g_mirrorDay[w] != g_day && g_now - g_stillSince > 4.0 && g_now - g_mirrorAt > 600.0 && stageOf(w) > kVanillaMax) mirrorCheck(w, false);
}
