// Living Large: playthroughs (0.73.55), included into living_large.cpp after lifestyle.inc. The numbers themselves are kept with the
// save slots (saves.ini, beside the stages).
//
//   with each save   the body goes with each save as before (stages: saves.ini; day, weight, fitness, stomach: lifestyle.ini; mood:
//                    mood.ini). Now also the perks and the long run of mood.ini (the weight each outfit was first worn at, the
//                    outfits that lost a button or a seam, the rides, how often each food was had): progress\slot<N>.ini, written
//                    when the game saves there, read when it loads from there. The restaurant visits were already kept by slot
//                    (visits.csv): a save into another slot now takes them along.
//   a save from before 0.73.55 has no such file: what the mod has stays, as before. Once the playthrough changes, what the one left
//                    had is kept in progress\playthrough<N>.ini, and a save of it from before comes back with that.
//   a new game       the game reads no save for it, so the mod would go on with what it had (Lucia would start a new game as heavy
//                    as she was). Seen as the played character changing after a loading screen with no save loaded, or the game's
//                    first character with no save loaded: the mod says so and asks. Tools > Start a New Playthrough (pressed twice)
//                    begins from nothing. Nothing is deleted: loading a save of another playthrough brings that one back.
//   the journal and the measurements carry the playthrough on each line and show the one played.

namespace play {
std::string folder() { return g_dir + "progress\\"; }
std::string slotFile(int slot) { return folder() + "slot" + std::to_string(slot) + ".ini"; }
std::string playFile(int p) { return folder() + "playthrough" + std::to_string(p) + ".ini"; }
void write(const std::string& path, int p, const std::string& what) {
    CreateDirectoryW(wpath(folder()).c_str(), nullptr);
    std::ofstream f(wpath(path), std::ios::trunc);
    if (!f) return;  // (no log: a save made in the pause menu is kept on the game's own thread, where Kerosene isn't called)
    f << "# Living Large 0.73.55: " << what << ": the perks, the weight each outfit was first worn at, the outfits that lost a button or a seam, "
         "the rides and how often each food was had. Written by the mod.\n";
    f << "playthrough=" << p << "\n";
    fx::perk::write(f, "perk.");
    fx::writeRecords(f, "rec.");
}
void read(const std::map<std::string, std::string>& kv) {
    fx::perk::read(kv, "perk.");
    fx::readRecords(kv, "rec.");
    fx::perk::g_dirty = true, fx::perk::save();
    fx::saveMood();
}
void clear() {
    fx::perk::read(std::map<std::string, std::string>{}, "");
    fx::clearRecords();
    fx::perk::g_dirty = true, fx::perk::save();
    fx::saveMood();
}
int fileOf(const std::map<std::string, std::string>& kv) {
    const auto it = kv.find("playthrough");
    return it != kv.end() ? atoi(it->second.c_str()) : 0;
}

// Start a New Playthrough: two presses within 10 s (it changes what is played now; the next save carries it)
std::atomic<bool> g_ask{false};
std::atomic<ULONGLONG> g_firstPress{0};
void onNew(void*) {
    const ULONGLONG now = GetTickCount64(), was = g_firstPress.load();
    if (!was || now - was > 10000) {
        g_firstPress.store(now);
        return notifyf("Living Large: press Start a New Playthrough again within 10 seconds to begin from zero (your saves keep theirs)");
    }
    g_firstPress.store(0), g_ask.store(true);
}
void startNew() {
    const int was = g_play;
    g_keptSaves.clear();  // (0.73.88)
    write(playFile(was), was, "playthrough " + std::to_string(was) + " as it was left");  // its saves from before 0.73.55 come back with this
    int most = std::max(g_playMost, was);
    for (const auto& e : g_slotPlay) most = std::max(most, e.second);
    g_play = g_playMost = most + 1;
    for (int w = 0; w < 2; ++w) g_st[w].extra = 0;  // the game's own level: it is the new game's (the mod keeps reading it)
    g_dirty = true;
    g_shownStage[0] = g_shownStage[1] = -2;
    g_loadedSlot = -g_play;  // no save loaded in it yet: its visits go by -<number> (-1 is a slot not known, as after Insert before 0.73.55)
    fx::shop::forgetVisits(g_loadedSlot);
    fx::shop::saveVisits();
    life::fresh();
    fx::moodFresh();
    clear();
    saveSlots();
    saveState();
    life::saveLife();
    g_suspect = 0, g_newPending = 0;
    logf("playthrough %d begun (was %d): no stages added, day 1, each at their stage's weight, no perks, outfits, rides or foods yet", g_play, was);
    notifyf("Living Large: playthrough %d begun from zero. Loading a save of playthrough %d brings that one back.", g_play, was);
}
}  // namespace play

void progressKeep(int slot) {
    play::write(play::slotFile(slot), g_play, "what save slot " + std::to_string(slot) + " had (playthrough " + std::to_string(g_play) + ")");
    if (g_loadedSlot != -1) fx::shop::keepVisits(g_loadedSlot, slot);  // (-1: which slot was played isn't known: the save's own stay)
}
void progressLoad(int slot, int was) {
    if (was != g_play) play::write(play::playFile(was), was, "playthrough " + std::to_string(was) + " as it was left");
    bool ok = false;
    const auto kv = readIni(play::slotFile(slot), &ok);
    if (ok && play::fileOf(kv) == g_play) {
        play::read(kv);
        return logf("playthrough %d: slot %d's perks, outfits, rides and foods back", g_play, slot);
    }
    if (was == g_play) return;  // a save of this playthrough from before 0.73.55: what the mod has stays, as before
    bool had = false;
    const auto left = readIni(play::playFile(g_play), &had);
    if (had && play::fileOf(left) == g_play) play::read(left), logf("playthrough %d: its perks, outfits, rides and foods back, as it was left", g_play);
    else play::clear(), logf("playthrough %d: nothing kept of it: no perks, outfits, rides or foods", g_play);
}

// The played character changed (pedChanged). loaded: a save was loaded for it.
void newGameMaybe(bool first, bool loaded) {
    const ULONGLONG now = GetTickCount64();
    if (loaded) return (void)(g_newPending = 0);
    if (first) {
        const double since = g_moduleAt ? (now - g_moduleAt) / 1000.0 : 0;
        logf("playthrough: the game's first character came %.0f s after the mod was loaded, with no save loaded%s", since,
             since > 20 ? "" : " (the mod was loaded in play: Insert)");
        if (since > 20) g_newPending = now, g_newWhy = 2;
        return;
    }
    if (g_gapEndAt && now - g_gapEndAt < 20000) {
        logf("playthrough: the played character changed %.1f s after our frames stood %.1f s, with no save loaded", (now - g_gapEndAt) / 1000.0, g_gapLen / 1000.0);
        g_newPending = now, g_newWhy = 1;
    }
}
void playTick() {
    if (play::g_ask.exchange(false)) play::startNew();
    const ULONGLONG now = GetTickCount64();
    static ULONGLONG switchAt = 0;
    if (g_gapEndAt && now - g_gapEndAt < 8000 && !g_gapFaded && (CAM::IS_SCREEN_FADED_OUT() || CAM::IS_SCREEN_FADING_IN())) g_gapFaded = true;
    if (STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS()) switchAt = now;
    if (!g_newPending || now - g_newPending < 3000) return;
    const bool switched = switchAt && now - switchAt < 15000;
    const bool taken = g_newWhy == 2 || (g_gapFaded && !switched);
    logf("playthrough: %s", taken ? "taken for a new game: Tools > Start a New Playthrough begins from zero"
                                   : switched ? "not a new game: a character switch" : "not a new game: no fade-in after the stand (the pause menu)");
    g_newPending = 0;
    if (!taken || g_suspect) return;
    g_suspect = g_newWhy;
    notifyf("Living Large: a new game? No save was loaded. Tools > Start a New Playthrough begins the mod from zero for it; your saves keep theirs.");
}
void txtPlay(void*, char* o, uint32_t n) {
    if (g_suspect) snprintf(o, n, "%d: a new game? No save was loaded. Start a New Playthrough below begins from zero", g_play);
    else if (g_loadedSlot >= 0) snprintf(o, n, "%d (slot %d loaded)", g_play, g_loadedSlot);
    else if (g_loadedSlot < -1) snprintf(o, n, "%d (begun here; no save of it loaded yet)", g_play);
    else snprintf(o, n, "%d (no save loaded yet)", g_play);
}
