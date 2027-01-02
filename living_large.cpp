// Living Large: a Kerosene addon (GTA VI, Xbox Series build 1.0.2.1 under larp / Vodka) that extends the game's four
// body-fat levels to fourteen stages for Lucia and Jason.
//
//   0 Low        vanilla Low
//   1 Medium 1   vanilla Medium
//   2 Medium 2   vanilla High
//   3 Medium 3   vanilla Max
//   4..12 Chubby 1-4, High 1-5   blended from vanilla Max to the body at Max, 1/10 per stage
//   13    Max                    the body at Max: the player's own (Body Shapes), else the default one
//
// The shape files are Kerosene Body Shape files (bodyshape.ini format): "<who>.body.<slider>=<percent>" and
// "<who>.base.<id>=<value>". A control's value there is clamp(base + percent / 100), as Kerosene writes it.
//
// Stages are kept per save slot (the layer's save files are watched), twins of the body (the wardrobe's preview ped)
// are shaped too, and the Fitness app shows the stage.
//
// How the stage moves: stage = vanilla level + extra. The vanilla level is the fitness script's own record (script
// 000069: the character object's field 72 holds it; +8 the fat level, +12 the change pending for the night), found in
// memory in the background. At night the script adds the pending step to the level and reports it with
// STATS::_STAT_HUMAN_ATTRIBUTE_CHANGED before it sets the body from the level; that report is hooked, so:
//   High -> Max      the level is put back to High, extra + 1 (the game's gain notification still shows)
//   any loss         with extra > 0: the level is put back, extra - 1; with extra 0 the game's own loss
//   Max -> High      (saves from before 0.5) let through; one the mod staged itself adds the level to extra
// So below High the game is in charge; from High on the game stays at High and the stages go on above it.
//
// Body controls (game build 1.0.2.1): the method and addresses are those of Kerosene's Body Shape (src/bodyshape.cpp),
// which credits the Modmee Character Editor and the research of KLVS and Z-ROX (GPL-3.0-or-later).
#define NOMINMAX
#ifndef WS_ID
#define WS_ID "living-large"  // the addon's id and its data folder's name (0.66.0; until then "heavy-weight": bringOver() copies it once)
#endif
#include "kerosene_addon.h"
// (0.70.0) Every call into the game goes through nativeInit: counted here, all of them and each native by itself, for the
// performance report (perfReport below). Nothing else about the calls changes.
#include <atomic>
#include <cstring>
#include "main.h"
namespace callcount {
constexpr uint32_t kSlots = 2048;
std::atomic<uint64_t> g_total{0};
std::atomic<uint64_t> g_id[kSlots];
std::atomic<uint32_t> g_n[kSlots];
inline void note(uint64_t id) {
    g_total.fetch_add(1, std::memory_order_relaxed);
    const uint32_t h = uint32_t((id * 0x9E3779B97F4A7C15ull) >> 53);
    for (uint32_t k = 0; k < 32; ++k) {
        const uint32_t i = (h + k) & (kSlots - 1);
        uint64_t cur = g_id[i].load(std::memory_order_relaxed);
        if (cur == 0 && g_id[i].compare_exchange_strong(cur, id)) cur = id;
        if (cur == id) { g_n[i].fetch_add(1, std::memory_order_relaxed); return; }
    }
}
}  // namespace callcount
#include "ask_once.inc"  // (0.73.87)
inline uint64_t* gameCall(const once::Call& c) {  // the call itself, as the SDK makes it
    callcount::note(c.id);
    nativeInit(c.id);
    for (uint32_t i = 0; i < c.n; ++i) nativePush64(c.a[i]);
    return nativeCall();
}
inline void llNativeInit(uint64_t id) { once::Call& c = once::now(); c.id = id, c.n = 0; }
inline void llNativePush(uint64_t v) { once::Call& c = once::now(); if (c.n < 64) c.a[c.n++] = v; }
inline uint64_t* llNativeCall() {
    const once::Call& c = once::now();
    if (!once::g_open || GetCurrentThreadId() != once::g_thread) return gameCall(c);
    const int k = once::kindOf(c.id);
    if (k == 0) ++once::g_at;  // it may change something: every answer kept is dropped
    if (k != 1) return gameCall(c);
    bool had = false;
    once::Kept* e = once::place(c, had);
    if (had) { once::g_saved.fetch_add(1, std::memory_order_relaxed); return e->r; }
    once::Kept k0;  // (what was asked, by itself: the call could make another one inside)
    k0.id = c.id, k0.n = c.n, memcpy(k0.a, c.a, sizeof k0.a);
    const uint32_t at = once::g_at;
    uint64_t* r = gameCall(c);
    if (e && at == once::g_at) memcpy(k0.r, r, sizeof k0.r), k0.at = at, *e = k0;
    return r;
}
#define nativeInit(id) llNativeInit(id)
#define nativePush64(v) llNativePush(v)
#define nativeCall() llNativeCall()
#include "natives.h"

#include <windows.h>
#include <intrin.h>
#include <tlhelp32.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <unordered_map>  // (0.73.47: tight.inc's places)
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include <array>
#include <atomic>

namespace {

const KeroseneApiV1* g_api = nullptr;
void* C() { return g_api->context; }
// (0.73.66, for 1.0) Two kinds of lines. logf: what the features did and found, for finding what went wrong (most of the log); Tools >
// Detailed Log turns them off (on while in development, the user's wish). logAlways: the start, and what failed: these stay.
// Every line goes out with the user's own folder (USERPROFILE, which holds the Windows user name) as %USERPROFILE%, so a log can be shared.
std::atomic<bool> g_detailLog{false};  // (0.73.90) as the menu row's default: Kerosene calls back only with a saved value
void hideUser(char* b, size_t cap) {
    static std::vector<std::string> homes;
    static bool made = false;
    if (!made) {
        made = true;
        wchar_t w[MAX_PATH] = {}, sh[MAX_PATH] = {};
        const DWORD n = GetEnvironmentVariableW(L"USERPROFILE", w, MAX_PATH);
        const DWORD ns = n && n < MAX_PATH ? GetShortPathNameW(w, sh, MAX_PATH) : 0;  // (its short form, C:\Users\ABCDEF~1, shows the name too)
        if (n && n < MAX_PATH)
            for (const wchar_t* from : {static_cast<const wchar_t*>(w), ns && ns < MAX_PATH ? static_cast<const wchar_t*>(sh) : L""})
            for (const UINT cp : {UINT(CP_UTF8), UINT(CP_ACP)}) {
                char u[MAX_PATH * 4] = {};
                if (!*from || WideCharToMultiByte(cp, 0, from, -1, u, sizeof u, nullptr, nullptr) <= 1) continue;
                std::string h = u, f = h;
                for (char& ch : f) if (ch == '\\') ch = '/';
                for (const std::string& x : {h, f}) if (x.size() > 3 && std::find(homes.begin(), homes.end(), x) == homes.end()) homes.push_back(x);
            }
    }
    for (const std::string& h : homes) {
        std::string s = b;
        bool hit = false;
        for (size_t at = s.find(h); at != std::string::npos; at = s.find(h, at + 13)) s.replace(at, h.size(), "%USERPROFILE%"), hit = true;
        if (hit) snprintf(b, cap, "%s", s.c_str());
    }
}
void logv(bool always, const char* fmt, va_list a) {
    if (!g_api || (!always && !g_detailLog.load(std::memory_order_relaxed))) return;
    char b[512];
    vsnprintf(b, sizeof b, fmt, a);
    hideUser(b, sizeof b);
    g_api->log(C(), KEROSENE_LOG_INFO, b);
}
void logf(const char* fmt, ...) {
    va_list a;
    va_start(a, fmt);
    logv(false, fmt, a);
    va_end(a);
}
void logAlways(const char* fmt, ...) {
    va_list a;
    va_start(a, fmt);
    logv(true, fmt, a);
    va_end(a);
}
// (0.73.67) On the Screen > Weight in Pounds (the user: "an option to activate weight in lbs throughout the mod"): what is shown to the
// player in pounds; the files and the log stay in kilograms.
std::atomic<bool> g_lbs{false};
float wtv(float kg) { return g_lbs.load(std::memory_order_relaxed) ? kg * 2.20462f : kg; }
const char* wtu() { return g_lbs.load(std::memory_order_relaxed) ? "lb" : "kg"; }
void notifyf(const char* fmt, ...) {
    char b[256];
    va_list a;
    va_start(a, fmt);
    vsnprintf(b, sizeof b, fmt, a);
    va_end(a);
    if (g_api) g_api->notify(C(), b);
}

// (0.73.0) What each feature did, for the log, by the label of its menu row: a feature that happens counts its events, one that goes on
// counts the seconds it was doing something. Every 10 minutes of play one line with what acted since the last one; every hour, and as the
// plugin unloads, the totals of the session. A fixed table, no allocation; the place of each label is kept by its pointer.
namespace act {
constexpr int kRows = 192;
struct Row { std::atomic<const char*> label{nullptr}; std::atomic<bool> secs{false}; std::atomic<int64_t> n{0}, all{0}; };  // (seconds: in microseconds)
Row g_row[kRows];
std::atomic<int> g_used{0};
std::atomic<int> g_adding{0};
std::atomic<const char*> g_hint[256];  // the pointer last seen in a slot, and where it is
std::atomic<int> g_hintAt[256];
Row* find(const char* label, bool secs) {
    if (!label || !*label) return nullptr;
    const uint32_t h = uint32_t((uintptr_t(label) >> 3) * 2654435761u) >> 24;
    if (g_hint[h].load(std::memory_order_relaxed) == label) return &g_row[g_hintAt[h].load(std::memory_order_relaxed)];
    const int used = g_used.load(std::memory_order_acquire);
    for (int i = 0; i < used; ++i) {
        const char* l = g_row[i].label.load(std::memory_order_relaxed);
        if (l == label || (l && !strcmp(l, label))) { g_hintAt[h].store(i, std::memory_order_relaxed), g_hint[h].store(label, std::memory_order_relaxed); return &g_row[i]; }
    }
    int expect = 0;
    while (!g_adding.compare_exchange_weak(expect, 1, std::memory_order_acquire)) expect = 0;  // (only the first time a label is seen)
    Row* r = nullptr;
    const int now = g_used.load(std::memory_order_relaxed);
    for (int i = used; i < now && !r; ++i) if (!strcmp(g_row[i].label.load(std::memory_order_relaxed), label)) r = &g_row[i];
    if (!r && now < kRows) r = &g_row[now], r->secs.store(secs, std::memory_order_relaxed), r->label.store(label, std::memory_order_relaxed), g_used.store(now + 1, std::memory_order_release);
    g_adding.store(0, std::memory_order_release);
    return r;
}
// A line: what is above zero; since: what since the last line (and starts afresh), or else all of the session. Split where the log's lines end.
void report(const char* head, bool since) {
    char b[440];
    size_t k = 0;
    int lines = 0, parts = 0;
    const int used = g_used.load(std::memory_order_acquire);
    auto out = [&] { if (k) logf("%s%s: %s", head, lines++ ? " (more)" : "", b); k = 0, b[0] = 0; };
    for (int i = 0; i < used; ++i) {
        Row& r = g_row[i];
        const int64_t v = since ? r.n.exchange(0, std::memory_order_relaxed) : r.all.load(std::memory_order_relaxed);
        if (v <= 0) continue;
        char one[96];
        const int m = r.secs.load(std::memory_order_relaxed) ? snprintf(one, sizeof one, "%s %lld s", r.label.load(), (long long)((v + 500000) / 1000000)) : snprintf(one, sizeof one, "%s %lld", r.label.load(), (long long)v);
        if (m <= 0) continue;
        if (k && k + size_t(m) + 2 >= sizeof b) out();
        k += snprintf(b + k, sizeof b - k, "%s%s", k ? ", " : "", one), ++parts;
    }
    if (k) out();
    else if (!parts) logf("%s: nothing", head);
}
}  // namespace act
// A feature acted: n events.
void acted(const char* row, int n = 1) {
    if (n <= 0) return;
    if (act::Row* r = act::find(row, false)) r->n.fetch_add(n, std::memory_order_relaxed), r->all.fetch_add(n, std::memory_order_relaxed);
}
// A feature was doing something for this long (seconds).
void actedFor(const char* row, float seconds) {
    if (!(seconds > 0) || seconds > 10.f) return;
    const int64_t us = int64_t(double(seconds) * 1e6 + 0.5);
    if (act::Row* r = act::find(row, true)) r->n.fetch_add(us, std::memory_order_relaxed), r->all.fetch_add(us, std::memory_order_relaxed);
}


// ============================================================================================
//  Stages
// ============================================================================================
constexpr int kStages = 14, kVanillaMax = 3;
const char* const kStageName[kStages] = {"Low",      "Medium 1", "Medium 2", "Medium 3", "Chubby 1", "Chubby 2", "Chubby 3",
                                         "Chubby 4", "High 1",   "High 2",   "High 3",   "High 4",   "High 5",   "Max"};
const char* const kVanillaName[4] = {"Low", "Medium", "High", "Max"};

// ============================================================================================
//  Body controls (same table as Kerosene's Body Shape)
// ============================================================================================
enum Kind { K_SHAPE = 0, K_FAT = 1, K_MUSCLE = 2 };
struct Control { const char* key; uint32_t more, less; int kind; };
const Control kControls[] = {
    {"chest_fat", 0xFBC18785u, 0x47164EB7u, K_FAT},       {"chest_muscle", 0xF8CA1901u, 0, K_MUSCLE},
    {"breast_size", 0x377B0101u, 0x48F90678u, K_SHAPE},   {"breast_height", 0xF9BC636Eu, 0x12B6DD5Fu, K_SHAPE},
    {"breast_spacing", 0xB3E7142Fu, 0x36C800C8u, K_SHAPE}, {"breast_round", 0x8A7D0C78u, 0xB2EFCB7Fu, K_SHAPE},
    {"cleavage", 0xF9DC7B4Cu, 0xC7717EDFu, K_SHAPE},      {"chest_height", 0xA064C82Bu, 0x9B89A2B0u, K_SHAPE},
    {"belly_fat", 0xEFC858C0u, 0x74A5940Eu, K_FAT},       {"belly_muscle", 0x860A629Au, 0, K_MUSCLE},
    {"belly_round", 0xA1AEDE2Au, 0, K_SHAPE},             {"love_handles", 0xB0C81E7Fu, 0x9FFEC641u, K_FAT},
    {"love_handles_muscle", 0x3F088CD7u, 0, K_MUSCLE},    {"hip_fat", 0x0978BF99u, 0x596B89F1u, K_FAT},
    {"hip_muscle", 0xFC1AAED3u, 0, K_MUSCLE},             {"hip_width", 0x6C83D62Bu, 0, K_SHAPE},
    {"hip_height", 0xA64A2B22u, 0xEE16A69Cu, K_SHAPE},    {"butt_fat", 0xB65F7951u, 0x1D70BFC2u, K_FAT},
    {"butt_muscle", 0x2267FEEBu, 0, K_MUSCLE},            {"butt_size", 0x5A502AE2u, 0, K_SHAPE},
    {"thigh_fat", 0x525A6395u, 0x7636CA63u, K_FAT},       {"thigh_muscle", 0x9E37DC2Eu, 0, K_MUSCLE},
    {"calf_fat", 0x4C92B04Au, 0xB3925C52u, K_FAT},        {"calf_muscle", 0x798AA11Fu, 0, K_MUSCLE},
    {"shoulder_fat", 0x6D8264CAu, 0xFB039566u, K_FAT},    {"shoulder_muscle", 0xAB82DA7Bu, 0, K_MUSCLE},
    {"upper_arm_fat", 0xC8A41369u, 0x5A7029E5u, K_FAT},   {"upper_arm_muscle", 0x37657A6Bu, 0, K_MUSCLE},
    {"biceps", 0xC0FD5915u, 0, K_MUSCLE},                 {"triceps", 0xA981E727u, 0, K_MUSCLE},
    {"forearm_fat", 0x7E5F130Bu, 0x49C5AC98u, K_FAT},     {"forearm_muscle", 0x33C4E1EAu, 0, K_MUSCLE},
    {"back_fat", 0x722B3991u, 0xE79422CFu, K_FAT},        {"back_muscle", 0x083E8443u, 0, K_MUSCLE},
    {"neck_fat", 0x334633C1u, 0xEFC4DBFFu, K_FAT},        {"neck_muscle", 0x97D111CFu, 0, K_MUSCLE},
};
constexpr int NC = int(sizeof kControls / sizeof kControls[0]);
constexpr float kCtlMin = -0.5f, kCtlMax = 3.f;  // the game takes any number; room for 200 % on top of the largest own value

int kindOf(uint32_t id) {
    for (const Control& c : kControls)
        if (c.more == id || (c.less && c.less == id)) return c.kind;
    return -1;
}
bool isOurs(uint32_t id) { return kindOf(id) >= 0; }
float clampCtl(float v) { return std::min(kCtlMax, std::max(kCtlMin, v)); }
float lerp(float a, float b, float t) { return a + (b - a) * t; }

using Vec = std::map<uint32_t, float>;

// How fat a body is: the mean of (more - less) over the fat controls present.
float fatIndex(const Vec& v) {
    float sum = 0;
    int n = 0;
    for (const Control& c : kControls) {
        if (c.kind != K_FAT) continue;
        auto m = v.find(c.more);
        if (m == v.end()) continue;
        float x = m->second;
        auto l = v.find(c.less);
        if (l != v.end()) x -= l->second;
        sum += x, ++n;
    }
    return n ? sum / n : 0.f;
}
Vec fatOnly(const Vec& v) {
    Vec o;
    for (auto& kv : v)
        if (kindOf(kv.first) == K_FAT) o[kv.first] = kv.second;
    return o;
}

// ============================================================================================
//  Files
// ============================================================================================
std::string g_dir;  // our data folder, with a closing backslash

// Paths are UTF-8 (Kerosene's get_data_dir gives UTF-8), and Windows' narrow file calls read them in the system code page:
// a folder such as "C:\Users\André" (code page 1252) isn't found that way. So every file is opened by its wide path.
std::wstring wpath(const std::string& utf8) {
    if (utf8.empty()) return std::wstring();
    const int n = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), int(utf8.size()), nullptr, 0);
    std::wstring w(size_t(n > 0 ? n : 0), L'\0');
    if (n > 0) MultiByteToWideChar(CP_UTF8, 0, utf8.data(), int(utf8.size()), &w[0], n);
    return w;
}
std::string u8name(const wchar_t* w) {
    const int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
    std::string s(size_t(n > 1 ? n - 1 : 0), '\0');
    if (n > 1) WideCharToMultiByte(CP_UTF8, 0, w, -1, &s[0], n, nullptr, nullptr);
    return s;
}

std::map<std::string, std::string> readIni(const std::string& path, bool* ok = nullptr) {
    std::map<std::string, std::string> kv;
    std::ifstream f(wpath(path));
    if (ok) *ok = bool(f);
    std::string line;
    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;
        const size_t e = line.find('=');
        if (e == std::string::npos) continue;
        kv[line.substr(0, e)] = line.substr(e + 1);
    }
    return kv;
}

// The face.* rows of a shape file: how much of each of our own fat shapes of the face, percent (namespace face).
const char* const kFacePart[] = {"cheeks", "jaw", "chin"};
constexpr int NF = 3;
constexpr float kFaceMost = 200.f;
using Face = std::array<float, NF>;

// A shape file (rows as in Kerosene's Body Shape files) for one character: the absolute control values it gives, and its deltas (abs - base).
// Of Kerosene's Clothes Fit rows only fit.shoulder_w (centimetres) is used; clothes follow the body by themselves.
// fit.arms_out (degrees) is ours: hanging arms held away from the body.
// fit.arm_gap (centimetres, -10 to 15): arms pushed softly off the skin of hips, butt and thighs, this far at least; 0: they touch.
// fit.arm_gap_no_muscle: the same at Muscle Low; not given, fit.arm_gap goes for both. Up to 0.26.2 there were fit.hips_gap and
// fit.hips_gap_no_muscle, from the clothes' bones, up to 18 cm outside a wide hip: their numbers mean nothing here (oldGap).
// stats.weight: pounds, for the pause menu's page.
// physics.belly (percent), physics.belly_soft, physics.belly_rest (0-100): how the belly swings.
constexpr float kShoulderMax = 10.f, kArmsOutMax = 30.f, kBellyMax = 200.f;
constexpr float kNoGap = -1000.f;  // (not given: no push)
// The body the files' percentages go on: Lucia's and Jason's own control values in the game (1.0.2.1). Up to 0.25.0 each file had them
// as base.<id> rows, the same ones: not read any more.
struct BaseRow { uint32_t id; float v; };
const BaseRow kBaseJason[] = {
    {0x083E8443u, 0.75f}, {0x0978BF99u, 0.0f}, {0x12B6DD5Fu, 0.0f}, {0x1D70BFC2u, 0.0f}, {0x2267FEEBu, 0.0f}, {0x334633C1u, 0.0f},
    {0x33C4E1EAu, 0.4f}, {0x36C800C8u, 0.05f}, {0x37657A6Bu, 0.3f}, {0x377B0101u, 0.7f}, {0x3F088CD7u, 0.0f}, {0x47164EB7u, 0.0f},
    {0x48F90678u, 0.0f}, {0x49C5AC98u, 0.0f}, {0x4C92B04Au, 0.0f}, {0x525A6395u, 0.0f}, {0x596B89F1u, 0.0f}, {0x5A502AE2u, 0.2f},
    {0x5A7029E5u, 0.09f}, {0x6D8264CAu, 0.0f}, {0x722B3991u, 0.0f}, {0x74A5940Eu, 0.0f}, {0x7636CA63u, 0.14f}, {0x798AA11Fu, 0.0f},
    {0x7E5F130Bu, 0.0f}, {0x860A629Au, 0.2f}, {0x97D111CFu, 0.6f}, {0x9B89A2B0u, 0.1f}, {0x9E37DC2Eu, 0.03f}, {0x9FFEC641u, 0.24f},
    {0xA064C82Bu, 0.0f}, {0xA1AEDE2Au, 0.0f}, {0xA64A2B22u, 0.0f}, {0xA981E727u, 0.25f}, {0xAB82DA7Bu, 0.57f}, {0xB0C81E7Fu, 0.0f},
    {0xB3925C52u, 0.0f}, {0xB3E7142Fu, 0.0f}, {0xB65F7951u, 0.0f}, {0xC0FD5915u, 0.86f}, {0xC7717EDFu, 0.0f}, {0xC8A41369u, 0.0f},
    {0xE79422CFu, 0.26f}, {0xEE16A69Cu, 0.0f}, {0xEFC4DBFFu, 0.0f}, {0xEFC858C0u, 0.08f}, {0xF8CA1901u, 0.08f}, {0xF9BC636Eu, 0.0f},
    {0xF9DC7B4Cu, 0.0f}, {0xFB039566u, 0.0f}, {0xFBC18785u, 0.0f}, {0xFC1AAED3u, 0.0f}};
const BaseRow kBaseLucia[] = {
    {0x083E8443u, 0.0f}, {0x0978BF99u, 0.55f}, {0x12B6DD5Fu, 0.13f}, {0x1D70BFC2u, 0.0f}, {0x2267FEEBu, 0.03f}, {0x334633C1u, 0.3f},
    {0x33C4E1EAu, 0.0f}, {0x36C800C8u, 0.0f}, {0x37657A6Bu, 0.0f}, {0x377B0101u, 0.0f}, {0x3F088CD7u, 0.0f}, {0x47164EB7u, 0.0f},
    {0x48F90678u, 0.0f}, {0x49C5AC98u, 0.0f}, {0x4C92B04Au, 0.35f}, {0x525A6395u, 0.55f}, {0x596B89F1u, 0.0f}, {0x5A502AE2u, 0.0f},
    {0x5A7029E5u, 0.0f}, {0x6C83D62Bu, 0.0f}, {0x6D8264CAu, 0.25f}, {0x722B3991u, 0.25f}, {0x74A5940Eu, 0.0f}, {0x7636CA63u, 0.0f},
    {0x798AA11Fu, 0.0f}, {0x7E5F130Bu, 0.25f}, {0x860A629Au, 0.0f}, {0x8A7D0C78u, 0.0f}, {0x97D111CFu, 0.0f}, {0x9B89A2B0u, 0.0f},
    {0x9E37DC2Eu, 0.0f}, {0x9FFEC641u, 0.0f}, {0xA064C82Bu, 0.0f}, {0xA1AEDE2Au, 0.0f}, {0xA64A2B22u, 0.0f}, {0xA981E727u, 0.0f},
    {0xAB82DA7Bu, 0.0f}, {0xB0C81E7Fu, 0.3f}, {0xB3925C52u, 0.0f}, {0xB3E7142Fu, 0.0f}, {0xB65F7951u, 0.6f}, {0xC8A41369u, 0.25f},
    {0xE79422CFu, 0.0f}, {0xEE16A69Cu, 0.0f}, {0xEFC4DBFFu, 0.0f}, {0xEFC858C0u, 0.4f}, {0xF8CA1901u, 0.0f}, {0xF9BC636Eu, 0.0f},
    {0xFB039566u, 0.0f}, {0xFBC18785u, 0.24f}, {0xFC1AAED3u, 0.0f}};
#include "hip_rings.inc"
#include "shape.inc"
#include "room.inc"
#include "icons.inc"
struct BellyMove { float swing = 0, soft = 50.f, rest = 50.f, mom = 0, grav = 0, sway = 0, heavy = 0; };  // mom, grav (0.30.1; the belly 0.31.0), sway (0.30.2): the chest only; heavy: the belly's weight
struct ShapeFile {
    bool ok = false;
    Vec abs, delta;
    float shoulder = 0;  // shoulder width, centimetres
    float armsOut = 0;   // hanging arms turned out, degrees
    float feet[6] = {};  // (0.63.0) size, length, width, height, toes, ankle: 1 is 100 % larger; the same at every stage
    float hipsGap[2] = {kNoGap, kNoGap};  // the arms are pushed off the hips: the gap kept, centimetres; at Muscle Low, above it
    BellyMove belly;
    float limbs = 0;  // (0.31.0) thighs and upper arms
    BellyMove chest, butt;  // (0.30.0) breasts and butt on springs of their own, as the belly
    float chestFat = 0;  // (0.56.0) the Chest Fat slider, 1: 100 %
    float weight = 0;    // pounds; 0: not given
    room::Vals room{};   // (0.35.0) Room in Clothes: the clothes alone
    shape::Vals ex{};    // (0.34.0) the mod's own shape of butt, hips and breasts
    Face face{};
};
enum Who { JASON = 0, LUCIA = 1 };
const char* whoKey(int w) { return w == JASON ? "jason" : "lucia"; }
const char* whoName(int w) { return w == JASON ? "Jason" : "Lucia"; }

// ---- a body's values ----------------------------------------------------------------------------------------------
// By the files' names without the character: body.* (percent), face.*, fit.*, physics.*, stats.weight. Kept as they are written
// and shown; compile() makes the shape of them.
using Vals = std::map<std::string, float>;
float baseOf(int who, uint32_t id) {
    if (who == JASON) { for (const BaseRow& b : kBaseJason) if (b.id == id) return b.v; }
    else for (const BaseRow& b : kBaseLucia) if (b.id == id) return b.v;
    return 0.f;
}
Vec baseVec(int who) {
    Vec v;
    if (who == JASON) for (const BaseRow& b : kBaseJason) v[b.id] = b.v;
    else for (const BaseRow& b : kBaseLucia) v[b.id] = b.v;
    return v;
}
bool hasControl(int who, const Control& c) { return baseVec(who).count(c.more) != 0; }
// How far a control goes, percent.
void controlRange(int who, const Control& c, int& lo, int& hi) {
    hi = 200;
    lo = c.less ? -100 : -std::min(100, int(std::lround((baseOf(who, c.more) - kCtlMin) * 100)));
}
// Up to 0.26.0 no control got past 1.5, so a file could ask for more than it got: what it showed is what it means.
void oldCap(Vals& v, int who) {
    for (const Control& c : kControls)
        if (auto it = v.find(std::string("body.") + c.key); it != v.end()) it->second = std::min(it->second, float(std::lround((1.5f - baseOf(who, c.more)) * 100)));
}
constexpr float kGapLeast = -10.f, kGapOff = kGapLeast - 1.f, kGapUsual = 0.f;  // the lowest arm gap (centimetres), what stands for no push, and what files from before it get
struct ValRow { const char* key; float lo, hi; };
const ValRow kValRows[] = {{"face.cheeks", -kFaceMost, kFaceMost}, {"face.jaw", -kFaceMost, kFaceMost}, {"face.chin", -kFaceMost, kFaceMost},
                           {"fit.shoulder_w", 0, kShoulderMax}, {"fit.arms_out", 0, kArmsOutMax}, {"fit.arm_gap", kGapLeast, 15}, {"fit.arm_gap_no_muscle", kGapLeast, 15},
                           {"physics.belly", 0, kBellyMax}, {"physics.belly_soft", 0, 100}, {"physics.belly_rest", 0, 100},
                           {"physics.belly_momentum", 0, 200}, {"physics.belly_gravity", 0, 200}, {"physics.belly_weight", 0, 200}, {"physics.limbs", 0, 200},
                           {"physics.chest", 0, kBellyMax}, {"physics.chest_soft", 0, 100}, {"physics.chest_rest", 0, 100},
                           {"physics.chest_momentum", 0, 200}, {"physics.chest_gravity", 0, 200}, {"physics.chest_sway", 0, 300},
                           {"physics.butt", 0, kBellyMax}, {"physics.butt_soft", 0, 100}, {"physics.butt_rest", 0, 100}, {"stats.weight", 0, 2000},
                           {"feet.size", -50, 100}, {"feet.length", -50, 100}, {"feet.width", -50, 100}, {"feet.height", -50, 100}, {"feet.toes", -50, 100}, {"feet.ankle", -50, 100}};
float valOf(const Vals& v, const std::string& key, float none = 0.f) { auto it = v.find(key); return it != v.end() ? it->second : none; }
// The rows of one character in a file, what isn't ours left out, each in its range. Empty: the file has none of theirs.
Vals readVals(const std::map<std::string, std::string>& kv, int who) {
    const std::string p = std::string(whoKey(who)) + ".";
    Vals out;
    auto take = [&](const std::string& key, float lo, float hi) {
        auto it = kv.find(p + key);
        const float v = it != kv.end() ? strtof(it->second.c_str(), nullptr) : NAN;
        if (std::isfinite(v)) out[key] = v == kGapOff && lo == kGapLeast ? v : std::min(hi, std::max(lo, v));
    };
    for (const Control& c : kControls) {
        int lo, hi;
        controlRange(who, c, lo, hi);
        take(std::string("body.") + c.key, float(lo), float(hi));
    }
    for (const ValRow& r : kValRows) take(r.key, r.lo, r.hi);
    for (const room::Row& r : room::kRows) take(std::string("room.") + r.key, -200, 200);
    for (int i = 0; i < shape::EXS; ++i) if (i != shape::C_SIZE && i != shape::C_ROUND) take(shape::kRows[i].key, shape::kRows[i].lo, shape::kRows[i].hi);
    if (!out.count("fit.arm_gap") && !out.count("fit.arm_gap_no_muscle"))  // a file from before: pushed or not, as it was (off was -16, then -41)
        for (const char* m : {"", "_no_muscle"})
            if (auto it = kv.find(p + "fit.hips_gap" + m); it != kv.end()) {
                const float v = strtof(it->second.c_str(), nullptr);
                out[std::string("fit.arm_gap") + m] = v == -16.f || v == -41.f ? kGapOff : kGapUsual;
            }
    return out;
}
room::Vals roomIn(const Vals& v) {
    room::Vals r{};
    for (int i = 0; i < room::kN; ++i) r[size_t(i)] = valOf(v, std::string("room.") + room::kRows[i].key) / 100.f;
    if (const int t = room::tipRow(); t >= 0 && !v.count(std::string("room.") + room::kTipKey)) r[size_t(t)] = room::kUnset;  // (0.73.8) Butt Follow: none given
    return r;
}
ShapeFile compile(const Vals& v, int who) {
    ShapeFile s;
    if (v.empty()) return s;
    s.abs = baseVec(who);
    for (const Control& c : kControls) {
        float x = valOf(v, std::string("body.") + c.key) / 100.f;
        // The game's fat, size and roundness of the breasts all just bring them out (0.34.0): of the last two only a part is the game's, the
        // rest is the mod's own shape. Of the roundness none (0.36.0): a ball doesn't stand out.
        if (who == LUCIA && !strcmp(c.key, "chest_fat")) s.chestFat = x;
        if (who == LUCIA && !strcmp(c.key, "breast_size")) s.ex[shape::C_SIZE] = x, x *= 0.6f;
        if (who == LUCIA && !strcmp(c.key, "breast_round")) s.ex[shape::C_ROUND] = x, x = 0.f;
        if (x == 0) continue;
        s.abs[c.more] = clampCtl(baseOf(who, c.more) + (c.less ? std::max(x, 0.f) : x));
        if (c.less) s.abs[c.less] = clampCtl(baseOf(who, c.less) + std::max(-x, 0.f));
    }
    for (int i = 0; i < shape::EXS; ++i) if (i != shape::C_SIZE && i != shape::C_ROUND) s.ex[i] = valOf(v, shape::kRows[i].key) / 100.f;
    s.room = roomIn(v);
    for (auto& a : s.abs) s.delta[a.first] = a.second - baseOf(who, a.first);
    s.shoulder = valOf(v, "fit.shoulder_w"), s.armsOut = valOf(v, "fit.arms_out");
    { int i = 0; for (const char* f : {"feet.size", "feet.length", "feet.width", "feet.height", "feet.toes", "feet.ankle"}) s.feet[i++] = valOf(v, f) / 100.f; }
    const float gap = valOf(v, "fit.arm_gap", kGapOff), gap0 = valOf(v, "fit.arm_gap_no_muscle", gap);
    s.hipsGap[1] = gap == kGapOff ? kNoGap : gap, s.hipsGap[0] = gap0 == kGapOff ? kNoGap : gap0;
    s.belly = BellyMove{valOf(v, "physics.belly"), valOf(v, "physics.belly_soft", 50.f), valOf(v, "physics.belly_rest", 50.f),
                        valOf(v, "physics.belly_momentum", 100.f), valOf(v, "physics.belly_gravity", 100.f), 0.f, valOf(v, "physics.belly_weight", 100.f)};
    s.limbs = valOf(v, "physics.limbs", 100.f);
    s.chest = BellyMove{valOf(v, "physics.chest"), valOf(v, "physics.chest_soft", 50.f), valOf(v, "physics.chest_rest", 50.f),
                        valOf(v, "physics.chest_momentum", 100.f), valOf(v, "physics.chest_gravity", 100.f), valOf(v, "physics.chest_sway", 100.f)};
    s.butt = BellyMove{valOf(v, "physics.butt"), valOf(v, "physics.butt_soft", 50.f), valOf(v, "physics.butt_rest", 50.f)};
    s.weight = valOf(v, "stats.weight");
    for (int i = 0; i < NF; ++i) s.face[i] = valOf(v, std::string("face.") + kFacePart[i]);
    s.ok = true;
    return s;
}

// ---- the body at Max, the stages below blended towards it ------------------------------------------------------------
// presets\<who>_14.ini is the user's, written when something is changed in the menu. As long as there is none, the mod's own goes:
// that of kShipped from defaults\ (or the file of 0.25 and before, which lay beside it). defaults\ is also what the editor can
// load: every .ini with rows of the character's; a name=.. row names it, else the file does.
struct Body { Vals v; ShapeFile s; };
Body g_body[2];
bool g_bodyDirty[2] = {};  // to be written
struct Shipped { const char* file; const char* old; };
const Shipped kShipped[2] = {{"jason_default.ini", "jason_fat_max.ini"}, {"lucia_apple.ini", "lucia_fat_max.ini"}};
void shapesChanged();  // (the clothes' part binds again, the pause menu's weights follow)
std::string bodyFile(int who) { return g_dir + "presets\\" + whoKey(who) + "_14.ini"; }
bool fileVals(const std::string& path, int who, Vals& v, std::string* name = nullptr) {
    bool ok = false;
    const auto kv = readIni(path, &ok);
    v = readVals(kv, who);
    if (name && kv.count("name")) *name = kv.at("name");
    return ok && !v.empty();
}
void loadShapes() {
    for (int w = 0; w < 2; ++w) {
        Vals v;
        const char* from = "own";
        if (!fileVals(bodyFile(w), w, v)) {
            from = "default";
            if (fileVals(g_dir + kShipped[w].old, w, v)) oldCap(v, w);
            else if (!fileVals(g_dir + "defaults\\" + kShipped[w].file, w, v)) logAlways("shape file missing: defaults\\%s", kShipped[w].file);
        }
        g_body[w].v = v, g_body[w].s = compile(v, w), g_bodyDirty[w] = false;
        const ShapeFile& s = g_body[w].s;
        if (s.ok)
            logf("%s's body at Max, %s: shoulder width %.2f cm, arms out %.1f deg, arm gap %.0f / %.0f, belly physics %.0f%%, weight %.0f lb", whoName(w), from, s.shoulder, s.armsOut,
                 s.hipsGap[0], s.hipsGap[1], s.belly.swing, s.weight),
                logf("%s's body at Max: chest physics %.0f%% (soft %.0f, settling %.0f), butt physics %.0f%% (soft %.0f, settling %.0f)", whoName(w), s.chest.swing, s.chest.soft,
                     s.chest.rest, s.butt.swing, s.butt.soft, s.butt.rest);
    }
    shapesChanged();
}
std::string bodyText(int who, const Vals& v) {
    std::string t = std::string("# Living Large: the body of ") + whoName(who) + " at Max. Written by Body Shapes in the addon's menu.\r\n"
                    "# After a change by hand: Tools > Reload Settings Files.\r\n";
    auto row = [&](const std::string& key) {
        auto it = v.find(key);
        if (it == v.end()) return;
        char b[96];
        snprintf(b, sizeof b, "%s.%s=%g\r\n", whoKey(who), key.c_str(), double(it->second));
        t += b;
    };
    t += "# Body, percent, on top of the character's own.\r\n";
    for (const Control& c : kControls) row(std::string("body.") + c.key);
    t += "# The mod's own shape, percent: the butt by its sides, the hips' edge rounded, and each breast on top of the body rows above.\r\n";
    for (const shape::Row& r : shape::kRows) row(r.key);
    t += "# Room in Clothes, percent: the same sliders for the clothes alone, on top of where they are. 0: none; 100: about 3 cm.\r\n";
    for (int i = 0; i < room::kN; ++i) if (!i || strcmp(room::kRows[i].key, room::kRows[i - 1].key)) row(std::string("room.") + room::kRows[i].key);
    t += "# Face fat, percent: cheeks, jaw (jowls), chin (double chin). 0 is none, up to 200.\r\n";
    for (const char* f : kFacePart) row(std::string("face.") + f);
    row("fit.shoulder_w");
    t += "# How much further than usual the arms hang away from the body, in degrees (0 to 30). It is a minimum: arms the game holds further out stay there. 0: as in the game.\r\n";
    row("fit.arms_out");
    t += "# Keeps the arms out of hips, butt and thighs: an arm that comes closer to the skin than this is pushed out softly. In centimetres,\r\n"
         "# -10 to 15. 0: they touch. Higher: more room between them. Below 0: the arm may sink in first. -11, or no row: nothing is pushed.\r\n"
         "# arm_gap: Muscle at Medium or higher. arm_gap_no_muscle: Muscle at Low.\r\n";
    row("fit.arm_gap"), row("fit.arm_gap_no_muscle");
    t += "# The feet, percent larger (-50 to 100), the same at every stage from Chubby 1: all of it, longer, wider, taller, the toes, the ankle.\r\n";
    for (const char* f : {"feet.size", "feet.length", "feet.width", "feet.height", "feet.toes", "feet.ankle"}) row(f);
    t += "# How the belly, the breasts and the butt swing (percent: how far, softness, settling), and the weight in the pause menu (pounds).\r\n";
    for (const char* k : {"physics.belly", "physics.belly_soft", "physics.belly_rest", "physics.belly_momentum", "physics.belly_gravity", "physics.belly_weight", "physics.limbs",
                          "physics.chest", "physics.chest_soft", "physics.chest_rest",
                          "physics.chest_momentum", "physics.chest_gravity", "physics.chest_sway",
                          "physics.butt", "physics.butt_soft", "physics.butt_rest", "stats.weight"})
        row(k);
    return t;
}
void saveBody(int who) {
    CreateDirectoryW(wpath(g_dir + "presets").c_str(), nullptr);
    const std::string to = bodyFile(who), tmp = to + ".new";
    std::ofstream f(wpath(tmp), std::ios::binary | std::ios::trunc);
    f << bodyText(who, g_body[who].v);
    f.close();
    const bool ok = f.good() && MoveFileExW(wpath(tmp).c_str(), wpath(to).c_str(), MOVEFILE_REPLACE_EXISTING);
    g_bodyDirty[who] = false;
    logf(ok ? "%s's body saved" : "%s's body could not be saved", whoName(who));
}
struct Default { std::string name; Vals v; };
std::vector<Default> listDefaults(int who) {
    std::vector<Default> out;
    WIN32_FIND_DATAW fd{};
    const HANDLE h = FindFirstFileW(wpath(g_dir + "defaults\\*.ini").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return out;
    do {
        Default d;
        const std::string file = u8name(fd.cFileName);
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || !fileVals(g_dir + "defaults\\" + file, who, d.v, &d.name)) continue;
        if (d.name.empty()) {  // lucia_very_round.ini -> Very Round
            std::string n = file;
            n = n.substr(0, n.rfind('.'));
            if (const std::string p = std::string(whoKey(who)) + "_"; n.compare(0, p.size(), p) == 0) n = n.substr(p.size());
            bool up = true;
            for (char& c : n) {
                if (c == '_') c = ' ';
                if (up) c = char(toupper(uint8_t(c)));
                up = c == ' ';
            }
            d.name = n;
        }
        if (d.name.size() > 60) d.name.resize(60);
        out.push_back(d);
    } while (out.size() < 60 && FindNextFileW(h, &fd));
    FindClose(h);
    return out;
}
// How far a stage is from the game's own Max (0) to the body at Max (1).
float partOf(int stage) { return std::min(1.f, std::max(0.f, float(stage - kVanillaMax) / float(kStages - 1 - kVanillaMax))); }

// Per character state, kept in state.ini.
struct State {
    int vanilla = -1;   // the game's own fat level now: 0..3, -1 not known yet
    int extra = 0;      // stages above (or below) the vanilla level
    int muscle = 0;     // the game's muscle level: 0 Low .. 3 Max, as last read
    Vec ref[4];         // the game's own fat controls at each vanilla level, as seen
};
State g_st[2];
bool g_enabled = true;
// Mod Profile (0.50.0): 0 Full, 1 Visual Only (the body follows the weight, no gameplay changes), 2 Static Body (always the body at Max).
int g_profile = 0;
bool g_hold = false;  // (0.62.0) Hold This Size: the stage and weight stay as they are; meals still fill and empty the stomach
void liveInvalidate(double delay);  // the live fitness records are looked for again after this many seconds
bool g_preview = false;
int g_previewStage = 0;
// (0.63.0) Tools > Preview Past Max: the played body at Max and this much past it (0.5 is +50 %), nothing saved. The study: research/MORBIDLY-OBESE-STUDY.md.
// Past Max, fat goes on along the body at Max; shapes at half the rate; where things sit and muscle stay; the face up to +30 %, the swing up to +25 %.
std::atomic<float> g_past{0.f};
bool g_fitMore = true;  // (0.63.0) Fitness App Details
bool g_dirty = false;
extern uintptr_t g_findHint;
int g_namesMissing = 0;        // the Fitness app's text lookup was searched with these patterns and is not there
constexpr int kNamesTry = 2;   // counts changes of the patterns (2: 0.50.4, the words function may be hooked by the emulator)
// (0.50.6) where the text lookup was found, from the game's start: checked byte for byte at the next load, so the search through the whole game
// (over 4 s with the game frozen) runs only when the game changes. Filled in for 1.0.2.1 (found the same offline and in game).
uint64_t g_namesAt = 0x1CD5270, g_namesGet = 0x3756770;

void saveState() {
    std::ofstream f(wpath(g_dir + "state.ini"), std::ios::trunc);
    if (!f) return;
    f << "# Living Large state. vanilla: the game's fat level (0 Low .. 3 Max). extra: stages added on top.\n";
    char hint[40];
    snprintf(hint, sizeof hint, "find.hint=%llX\n", (unsigned long long)g_findHint);
    f << hint;
    if (g_namesMissing) f << "names.missing=" << g_namesMissing << "\n";
    snprintf(hint, sizeof hint, "names.at=%llX\n", (unsigned long long)g_namesAt);
    f << hint;
    snprintf(hint, sizeof hint, "names.get=%llX\n", (unsigned long long)g_namesGet);
    f << hint;
    for (int w = 0; w < 2; ++w) {
        const State& s = g_st[w];
        f << whoKey(w) << ".vanilla=" << s.vanilla << "\n" << whoKey(w) << ".extra=" << s.extra << "\n" << whoKey(w) << ".muscle=" << s.muscle << "\n";
    }
    g_dirty = false;
}
// The game's own fat controls of both at each of its levels (1.0.2.1, read in game at Low muscle). Up to 0.22 they were
// learned on the way, and a muscular body was taken for the level's.
struct RefRow { uint32_t id; float at[2][4]; };  // Jason, Lucia: Low, Medium, High, Max
const RefRow kRefs[] = {
    {0x0978BF99u, {{0.0f, 0.0f, 0.0f, 0.44f}, {0.25f, 0.4f, 0.45f, 0.55f}}},
    {0x1D70BFC2u, {}},
    {0x334633C1u, {{0.0f, 0.0f, 0.0f, 0.31f}, {0.0f, 0.1f, 0.2f, 0.3f}}},
    {0x47164EB7u, {}},
    {0x49C5AC98u, {}},
    {0x4C92B04Au, {{0.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.13f, 0.23f, 0.35f}}},
    {0x525A6395u, {{0.0f, 0.03f, 0.06f, 0.13f}, {0.3f, 0.36f, 0.45f, 0.55f}}},
    {0x596B89F1u, {}},
    {0x5A7029E5u, {{0.09f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}}},
    {0x6D8264CAu, {{0.0f, 0.0f, 0.0f, 0.4f}, {0.0f, 0.1f, 0.2f, 0.25f}}},
    {0x722B3991u, {{0.0f, 0.1f, 0.2f, 0.3f}, {0.0f, 0.13f, 0.15f, 0.25f}}},
    {0x74A5940Eu, {}},
    {0x7636CA63u, {{0.14f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}}},
    {0x7E5F130Bu, {{0.0f, 0.08f, 0.08f, 0.17f}, {0.0f, 0.1f, 0.2f, 0.25f}}},
    {0x9FFEC641u, {{0.24f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}}},
    {0xB0C81E7Fu, {{0.0f, 0.1f, 0.15f, 0.26f}, {0.0f, 0.13f, 0.2f, 0.3f}}},
    {0xB3925C52u, {}},
    {0xB65F7951u, {{0.0f, 0.1f, 0.2f, 0.3f}, {0.3f, 0.46f, 0.5f, 0.6f}}},
    {0xC8A41369u, {{0.0f, 0.2f, 0.5f, 0.7f}, {0.0f, 0.1f, 0.2f, 0.25f}}},
    {0xE79422CFu, {{0.26f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}}},
    {0xEFC4DBFFu, {}},
    {0xEFC858C0u, {{0.08f, 0.17f, 0.25f, 0.3f}, {0.1f, 0.2f, 0.3f, 0.4f}}},
    {0xFB039566u, {}},
    {0xFBC18785u, {{0.0f, 0.0f, 0.0f, 0.05f}, {0.0f, 0.06f, 0.12f, 0.24f}}},
};
void loadState() {
    auto kv = readIni(g_dir + "state.ini");
    if (kv.count("names.missing")) g_namesMissing = atoi(kv["names.missing"].c_str());
    if (kv.count("names.at")) g_namesAt = strtoull(kv["names.at"].c_str(), nullptr, 16);
    if (kv.count("names.get")) g_namesGet = strtoull(kv["names.get"].c_str(), nullptr, 16);
    if (kv.count("find.hint")) g_findHint = uintptr_t(strtoull(kv["find.hint"].c_str(), nullptr, 16));
    for (int w = 0; w < 2; ++w) {
        State& s = g_st[w];
        const std::string p = whoKey(w);
        if (kv.count(p + ".vanilla")) s.vanilla = std::max(-1, std::min(3, atoi(kv[p + ".vanilla"].c_str())));
        if (kv.count(p + ".extra")) s.extra = std::max(-3, std::min(kStages - 1, atoi(kv[p + ".extra"].c_str())));
        if (kv.count(p + ".muscle")) s.muscle = std::max(0, std::min(4, atoi(kv[p + ".muscle"].c_str())));
        for (int r = 0; r < 4; ++r)
            for (const RefRow& row : kRefs) s.ref[r][row.id] = row.at[w][r];
    }
}

int stageOf(int w) {
    const State& s = g_st[w];
    if (s.vanilla < 0) return -1;
    return std::max(0, std::min(kStages - 1, s.vanilla + s.extra));
}
// The stage the body is shaped for: Static Body shows Max whatever the weight (once the game's level is known).
int bodyStage(int w) {
    const int s = stageOf(w);
    return g_profile == 2 && s >= 0 ? kStages - 1 : s;
}

// ============================================================================================
//  The game (build 1.0.2.1)
// ============================================================================================
constexpr uint32_t kGameBuild = 1794606036u, kImageSize = 0x0B06D000u;
constexpr uint32_t kEntityFromId = 0x04D9FA40, kSetParam = 0x04F95310, kResolveRva = 0x0526E340;
constexpr uint32_t kType3 = 0x0ABC3B18, kType1 = 0x099A9FE8, kType2 = 0x0A95DF30;
constexpr uint32_t kBodyDof = 0x2DEEFADD;
constexpr size_t kEcsOff = 0x9C;
constexpr uint32_t kJasonHash = 0x072B3FF4u, kLuciaHash = 0xD058819Fu;
const uint8_t kSigEntity[] = {0x48, 0x83, 0xEC, 0x28, 0xE8, 0x17, 0x00, 0x00, 0x00, 0x48, 0x85, 0xC0, 0x74, 0x09, 0x48, 0x8B};
const uint8_t kSigSet[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x58};
const uint8_t kSigResolve[] = {0x56, 0x48, 0x83, 0xEC, 0x20, 0xE8};

uintptr_t g_base = 0;
int g_gameState = 0;  // 0 not checked, 1 ok, -1 not usable
bool g_fault = false;
std::string g_why;

// Keeps this module in memory for good: for when a thread or a hook can't be got out of it before an Insert reload.
bool g_detaching = false;  // inside DllMain: the module is going, whatever we do
void pinModule(const char* why) {
    if (g_detaching) return;
    HMODULE m = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCWSTR>(&pinModule), &m);
    logAlways("unload: %s: this copy stays in memory", why);
}
// Threads inside one of our hooks (the unload waits for them).
struct InHook {
    volatile LONG& n;
    explicit InHook(volatile LONG& c) : n(c) { InterlockedIncrement(&n); }
    ~InHook() { InterlockedDecrement(&n); }
};
bool waitOut(volatile LONG& n) {
    for (int i = 0; i < 2000 && n > 0; ++i) Sleep(1);
    Sleep(20);  // the last instructions after the count
    return n <= 0;
}
constexpr uintptr_t kTopOfMemory = 0x7FFFFFFF0000ull;
inline bool inMemory(uintptr_t a, size_t n) { return a >= 0x10000 && a < kTopOfMemory && n <= kTopOfMemory - a; }
// (0.73.87) What may be gone by now (a model the game has let go of): Windows does the copying and only says no, where reading it ourselves raised an
// error each time. LarpCity writes a report of 14 lines for every such error, about 4 ms of the game's time, and one name looked for in
// memory used for something else raised about 45 of them: the quarter-second freezes of 2026-12-29 (51,716 errors in that session).
bool sure(uintptr_t a, void* out, size_t n) {
    SIZE_T got = 0;
    return inMemory(a, n) && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<LPCVOID>(a), out, n, &got) && got == n;
}
template <class T> bool sureRd(uintptr_t a, T& v) { return sure(a, &v, sizeof(T)); }
// A text of up to n - 1 letters: a page at a time, so that one near the end of what is there is read whole. s ends in a 0.
void sureText(uintptr_t a, char* s, size_t n) {
    memset(s, 0, n);
    for (size_t at = 0; at + 1 < n;) {
        const size_t k = std::min(n - 1 - at, size_t(0x1000 - ((a + at) & 0xFFF)));
        if (!sure(a + at, s + at, k)) { memset(s + at, 0, n - at); return; }
        if (memchr(s + at, 0, k)) return;
        at += k;
    }
}
// Can all of it be read? One byte of each page. (0.73.87) Windows' own question (VirtualQuery, readable() below) counts the pages to the end of
// the area first: in the game's main heap (1.1 GB) 5 to 23 ms each time, for every skeleton opened. This takes under 0.01 ms.
bool there(uintptr_t a, size_t n) {
    char c;
    if (!n || !inMemory(a, n) || !sure(a, &c, 1)) return false;
    for (uintptr_t p = (a & ~uintptr_t(0xFFF)) + 0x1000; p < a + n; p += 0x1000) if (!sure(p, &c, 1)) return false;
    return true;
}
// (0.73.97) The allocation an address is in, from its start to its end; false: none, or not memory of the process's own (a file's, an
// image's). By the question that goes by the allocation's own record (0.002 ms). Walking it with VirtualQuery counts every page on the way
// (see there()): 41-69 ms in the game's main heap, on the game's thread, each time a garment of hers changed.
bool heapAround(uintptr_t a, uintptr_t& lo, uintptr_t& hi) {
    struct Region { void* base; DWORD protect, flags; SIZE_T size, commit; };  // WIN32_MEMORY_REGION_INFORMATION; flags bit 0: private
    using Ask = BOOL(WINAPI*)(HANDLE, const void*, int, void*, SIZE_T, SIZE_T*);
    static const Ask ask = reinterpret_cast<Ask>(GetProcAddress(GetModuleHandleW(L"kernelbase.dll"), "QueryVirtualMemoryInformation"));
    Region r{};
    if (ask && ask(GetCurrentProcess(), reinterpret_cast<const void*>(a), 0, &r, sizeof r, nullptr)) {
        lo = uintptr_t(r.base), hi = lo + r.size;
        return (r.flags & 1) && lo && hi > lo;
    }
    MEMORY_BASIC_INFORMATION mi{};  // a Windows without it: the slow way
    if (!VirtualQuery(reinterpret_cast<void*>(a), &mi, sizeof mi) || mi.Type != MEM_PRIVATE) return false;
    lo = hi = uintptr_t(mi.AllocationBase);
    for (int i = 0; i < 8192 && VirtualQuery(reinterpret_cast<void*>(hi), &mi, sizeof mi) && uintptr_t(mi.AllocationBase) == lo; ++i) hi = uintptr_t(mi.BaseAddress) + mi.RegionSize;
    return hi > lo;
}
bool peek(uintptr_t a, void* out, size_t n) {
    if (!inMemory(a, n)) return false;  // (0.73.87) an address no memory can have: not even tried (three in four of the errors above)
    __try {
        memcpy(out, reinterpret_cast<const void*>(a), n);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
template <class T> bool rd(uintptr_t a, T& v) { return a > 0x10000 && peek(a, &v, sizeof(T)); }
bool sigOk(uint32_t rva, const uint8_t* b, size_t n) {
    uint8_t now[32] = {};
    return peek(g_base + rva, now, n) && memcmp(now, b, n) == 0;
}

bool gameOk() {
    if (g_gameState) return g_gameState > 0 && !g_fault;
    g_gameState = -1;
    g_base = reinterpret_cast<uintptr_t>(getGameBase());
    uint32_t pe = 0, stamp = 0, size = 0;
    if (!g_base || !rd(g_base + 0x3C, pe) || pe < 0x40 || pe > 0x1000 || !rd(g_base + pe + 8, stamp) || !rd(g_base + pe + 0x18 + 0x38, size)) {
        g_why = "game image can't be read";
    } else if (stamp != kGameBuild || size != kImageSize) {
        g_why = "needs game build 1.0.2.1";
    } else if (!sigOk(kEntityFromId, kSigEntity, sizeof kSigEntity) || !sigOk(kSetParam, kSigSet, sizeof kSigSet) ||
               !sigOk(kResolveRva, kSigResolve, sizeof kSigResolve)) {
        g_why = "game routines not where 1.0.2.1 has them";
    } else {
        g_gameState = 1;
        logf("bound to game image %llX", (unsigned long long)g_base);
        return true;
    }
    logf("off: %s", g_why.c_str());
    return false;
}

uintptr_t guardedResolve(uint64_t a, uint64_t b) {
    alignas(16) uint64_t ref[2] = {a, b};
    __try {
        return reinterpret_cast<uintptr_t(__fastcall*)(const void*)>(g_base + kResolveRva)(ref);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fault = true;
        return 0;
    }
}
uintptr_t guardedEntity(uint32_t id) {
    __try {
        return reinterpret_cast<uintptr_t (*)(uint32_t)>(g_base + kEntityFromId)(id);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fault = true;
        return 0;
    }
}
// (0.73.39) Her look built again as a whole from what she wears now, so the game hides the skin anew from the garments' masks as they
// are now (the skin mask test). The steps are Kerosene 0.14.5's metaped::guardedRebuild (src/metaped.cpp, MIT License, Copyright (c)
// 2026 ACDevkit and the Kerosene contributors), with its addresses for 1.0.2.1 and its check of each routine's first bytes: an outfit
// collection (_REQUEST_OUTFIT_COLLECTION), the ped copied into it (everything it wears), tied to the ped, built, and put on her by the
// game's own completion, which frees the collection. 1 started, 0 the game said no (step says where), -1 a fault (then never again).
namespace lookbuild {
constexpr uint32_t kAttach = 0x01AD8A60, kBuild = 0x027993D0, kBuilt = 0x0384FD20, kCopy20 = 0x02FA9450, kFailed = 0x02799220, kCopy4 = 0x013B41F0,
                   kNop = 0x00004380, kPedPool = 0x0ABB6918;
const uint8_t kAttachSig[] = {0x41, 0xB0, 0x02, 0xE9, 0xA8, 0x03, 0x00, 0x00};
const uint8_t kBuildSig[] = {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x81, 0xEC, 0x98, 0x00, 0x00, 0x00, 0x89, 0xCE};
const uint8_t kBuiltSig[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x78, 0x44, 0x8B, 0x01, 0x49, 0x81, 0xF8, 0xFF, 0xFF, 0x01, 0x00,
                             0x0F, 0x84, 0xDA, 0x00, 0x00, 0x00, 0x48, 0x8B, 0x15, 0xDB, 0x6B, 0x36, 0x07};
const uint8_t kCopy20Sig[] = {0x48, 0x85, 0xC9, 0x74, 0x0E, 0x8B, 0x02, 0x89, 0x01};
const uint8_t kFailedSig[] = {0x8B, 0x09, 0xE9, 0x99, 0x92, 0xFD, 0xFF};
const uint8_t kCopy4Sig[] = {0x48, 0x85, 0xC9, 0x74, 0x04, 0x8B, 0x02, 0x89, 0x01, 0xC3};
const uint8_t kNopSig[] = {0xC3};
struct Delegate { const void* ctx; uint64_t invoke, copy, destroy; };
static_assert(sizeof(Delegate) == 32, "the game copies a delegate as 32 bytes");
#pragma pack(push, 4)
struct BuiltCtx { uint32_t pedHandle, inv; uint8_t flag, pad[3]; uint32_t ref[2]; };
#pragma pack(pop)
static_assert(sizeof(BuiltCtx) == 0x14, "the completion's context is 0x14 bytes");
using AttachFn = uint8_t(__fastcall*)(uint64_t, uint32_t);
using BuildFn = uint8_t(__fastcall*)(uint32_t, uint8_t, const Delegate*, const Delegate*);
int g_state = 0;  // 0 unchecked, 1 ready, -1 not this build or faulted
int guarded(uint64_t ped, const Ped* pedRef, int* step) {
    __try {
        *step = 0;
        const uint64_t pool = *reinterpret_cast<const uint64_t*>(g_base + kPedPool);
        if (!pool) return 0;
        const uint64_t base = *reinterpret_cast<const uint64_t*>(pool);
        const uint32_t size = *reinterpret_cast<const uint32_t*>(pool + 8);
        const uint64_t flags = *reinterpret_cast<const uint64_t*>(pool + 0x28);
        if (!base || !size || !flags || ped < base) return 0;
        const uint32_t idx = uint32_t((ped - base) / size) & 0x1FFFF;
        const uint32_t handle = (*reinterpret_cast<const uint32_t*>(flags + uint64_t(idx) * 4) & 0xFFFE0000u) | idx;
        *step = 1;
        const uint32_t inv = uint32_t(vh::invoke<int>(0xF3C87E2F9F2FF6B1ull));
        if ((inv & 0xFFFF) == 0xFFFF || !inv) return 0;
        *step = 2;
        if (!vh::invoke<BOOL>(0x01905CE10F8F2159ull, *pedRef, int(inv))) {
            vh::invoke<void>(0x8D7FC24751107432ull, int(inv));
            return 0;
        }
        *step = 3;
        if (!reinterpret_cast<AttachFn>(g_base + kAttach)(ped, inv)) {
            vh::invoke<void>(0x8D7FC24751107432ull, int(inv));
            return 0;
        }
        *step = 4;
        BuiltCtx built{handle, inv, 0, {0, 0, 0}, {0u, 0u}};
        const uint32_t failedCtx = inv;
        const Delegate onBuilt{&built, g_base + kBuilt, g_base + kCopy20, g_base + kNop};
        const Delegate onFailed{&failedCtx, g_base + kFailed, g_base + kCopy4, g_base + kNop};
        if (!reinterpret_cast<BuildFn>(g_base + kBuild)(inv, 1, &onBuilt, &onFailed)) return 0;
        *step = 5;
        return 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}
// p: the played character, ped: its object. True when the game started building her again.
bool rebuild(const Ped& p, uintptr_t ped, const char** why) {
    static const char* const kStep[] = {"no ped slot", "no outfit collection", "the game wouldn't copy her look", "the collection wasn't tied to her",
                                        "the game didn't start the build", "started"};
    *why = "";
    if (!g_state) {
        g_state = gameOk() && sigOk(kAttach, kAttachSig, sizeof kAttachSig) && sigOk(kBuild, kBuildSig, sizeof kBuildSig) && sigOk(kBuilt, kBuiltSig, sizeof kBuiltSig) &&
                          sigOk(kCopy20, kCopy20Sig, sizeof kCopy20Sig) && sigOk(kFailed, kFailedSig, sizeof kFailedSig) && sigOk(kCopy4, kCopy4Sig, sizeof kCopy4Sig) &&
                          sigOk(kNop, kNopSig, sizeof kNopSig)
                      ? 1 : -1;
        if (g_state < 0) logf("her look built again: the game's routines aren't where 1.0.2.1 has them; never done");
    }
    if (g_state < 0) { *why = "the game's routines aren't where 1.0.2.1 has them"; return false; }
    if (!ped || !p.valid()) { *why = "no character"; return false; }
    int step = 0;
    const int r = guarded(uint64_t(ped), &p, &step);
    if (r < 0) {
        g_state = -1;
        *why = "a fault in the game's routines (not tried again this session)";
        logf("her look built again: a fault at step %d (%s); not tried again this session", step, kStep[step]);
        return false;
    }
    if (!r) *why = kStep[step];
    return r > 0;
}
}  // namespace lookbuild
thread_local bool t_ours = false;  // inside one of our own setter calls (the setter log skips them)
void* g_setTarget = nullptr;        // what our calls go to: the setter, or its trampoline once it is hooked
bool guardedSetRaw(uintptr_t store, uint32_t id, float v) {
    __try {
        reinterpret_cast<void (*)(uintptr_t, uint32_t, float)>(g_setTarget ? g_setTarget : reinterpret_cast<void*>(g_base + kSetParam))(store, id, v);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fault = true;
        return false;
    }
}
bool guardedSet(uintptr_t store, uint32_t id, float v) {
    t_ours = true;
    const bool ok = guardedSetRaw(store, id, v);
    t_ours = false;
    return ok;
}
uintptr_t component(uintptr_t obj, size_t type) {
    for (int k = 0; k < 6; ++k) {
        uint8_t s = 0;
        if (!rd(obj + 0x18 + type * 6 + k, s)) return 0;
        if (s != 0x1E) {
            uintptr_t v = 0;
            return rd(obj + 0xA0 + size_t(s) * 8, v) ? v : 0;
        }
    }
    return 0;
}
uintptr_t storeOf(uintptr_t ped) {
    uint32_t ecs = 0;
    if (!ped || !rd(ped + kEcsOff, ecs) || !ecs) return 0;
    const uintptr_t ent = guardedEntity(ecs);
    uint8_t t3 = 0, t1 = 0, t2 = 0;
    if (!ent || !rd(g_base + kType3, t3) || !rd(g_base + kType1, t1) || !rd(g_base + kType2, t2)) return 0;
    const uintptr_t x = component(ent, t3);
    uintptr_t obj = 0, c = 0, s = 0;
    if (!x || !rd(x + 8, obj) || !obj) return 0;
    const uintptr_t a = component(obj, t1);
    uint8_t i = 0xFF;
    if (!a || !rd(a + 0x18, c) || !c || !rd(c + 0xC0 + t2, i) || i == 0xFF || !rd(c + 0x10 + size_t(i) * 8, s)) return 0;
    return s;
}
// The clock for what an update may take.
namespace perf {
int64_t ticks() { LARGE_INTEGER q; QueryPerformanceCounter(&q); return q.QuadPart; }
double msOf(int64_t t) { static const double f = [] { LARGE_INTEGER q; QueryPerformanceFrequency(&q); return 1000.0 / double(q.QuadPart); }(); return double(t) * f; }
}  // namespace perf

// Our body controls in the store, with their values now.
bool readDofs(uintptr_t s, Vec& out) {
    out.clear();
    uintptr_t list = 0, frame = 0;
    uint32_t n = 0;
    if (!s || !rd(s + 0x20, list) || !rd(s + 0x50, n) || n == 0 || n > 50000 || !rd(s + 0x68, frame) || !frame) return false;
    uint32_t from = 0;
    {  // the list a piece at a time; a piece that can't be read whole goes the old way below
        uint8_t b[256 * 12];
        while (from < n) {
            const uint32_t m = std::min(256u, n - from);
            if (!peek(list + size_t(from) * 12, b, size_t(m) * 12)) break;
            for (uint32_t k = 0; k < m; ++k) {
                uint32_t id, ty;
                uint16_t slot;
                memcpy(&ty, b + k * 12 + 4, 4);
                if (ty != kBodyDof) continue;
                memcpy(&id, b + k * 12, 4), memcpy(&slot, b + k * 12 + 0xA, 2);
                float v = 0;
                if (isOurs(id) && rd(frame + size_t(slot) * 4, v) && std::isfinite(v)) out[id] = v;
            }
            from += m;
        }
    }
    for (uint32_t k = from; k < n; ++k) {
        uint32_t id = 0, ty = 0;
        uint16_t slot = 0;
        if (!rd(list + k * 12, id) || !rd(list + k * 12 + 4, ty) || !rd(list + k * 12 + 0xA, slot)) break;
        if (ty != kBodyDof || !isOurs(id)) continue;
        float v = 0;
        if (rd(frame + size_t(slot) * 4, v) && std::isfinite(v)) out[id] = v;
    }
    return !out.empty();
}

int whoOf(const Ped& p) {
    const uint32_t ch = uint32_t(PERSCHAR::VI_GET_PERSCHAR_CHARACTER_HASH(p));
    if (ch == kJasonHash) return JASON;
    if (ch == kLuciaHash) return LUCIA;
    for (int w : {JASON, LUCIA}) {
        const Entity pc = PERSCHAR::_CREATE_PERSISTENT_CHARACTER(w == JASON ? kJasonHash : kLuciaHash);
        if (pc.valid() && PERSCHAR::_GET_PERSCHAR_PED_INDEX(pc) == p) return w;
    }
    return -1;
}


// ============================================================================================
//  What we hold on a ped (the played character, and any twin of it such as the wardrobe's)
// ============================================================================================
struct Hold {
    uintptr_t ped = 0;
    uintptr_t model = 0;        // its model's record (CPed +0x20)
    uintptr_t store = 0;        // its body store, as of the last tick
    Vec own;                    // the game's own value of each of our controls (what it last put there itself)
    Vec written;                // what we wrote and hold
    std::set<uint32_t> letGo;   // controls the game keeps setting: left to it
    std::map<uint32_t, std::pair<int, double>> fights;
};
Hold g_main;
std::vector<Hold> g_twins;
bool g_npcAsk = false;  // Tools: somebody near made bigger, or given back (npc.inc)
// The other one of the two, while in the world beside the played one (a companion, a cutscene): its peds, shaped by its
// own stage. g_model: each character's model record (one fixed place per model for the whole session).
std::vector<Hold> g_others;
uintptr_t g_model[2] = {};
std::vector<Hold> g_parked;  // what was held when the played character changed: the same peds get it back
int g_pedWho = -1;
double g_now = 0;
int g_shownStage[2] = {-2, -2};
#include "news.inc"  // (0.73.5) the game's notices at the side, and the tips
#include "fitbox.inc"  // (0.73.82) the Fitness app's lines in a box drawn like the game's Fitness notification

Ped g_whoPed;
int g_whoCached = -1;
double g_whoAt = -10;
int playedWho(Ped& me) {
    me = PLAYER::PLAYER_PED_ID();
    if (!me.valid() || !ENTITY::DOES_ENTITY_EXIST(me)) return -1;
    if (me == g_whoPed && g_now - g_whoAt < 2.0) return g_whoCached;
    const int w = whoOf(me);
    if (w != g_whoCached || me != g_whoPed) logf("played ped is %s", w < 0 ? "not Jason or Lucia" : whoName(w));
    g_whoPed = me, g_whoCached = w, g_whoAt = g_now;
    return w;
}

// The game's own values: what's in the store, unless it's what we wrote. True when the game wrote something.
bool syncOwn(Hold& h, const Vec& now) {
    bool gameWrote = false;
    for (auto& kv : now) {
        auto w = h.written.find(kv.first);
        if (w == h.written.end()) {
            auto o = h.own.find(kv.first);
            if (o == h.own.end() || std::fabs(o->second - kv.second) > 1e-5f) gameWrote = true;
            h.own[kv.first] = kv.second;
        } else if (std::fabs(w->second - kv.second) > 1e-4f) {
            h.own[kv.first] = kv.second;
            gameWrote = true;
            auto& f = h.fights[kv.first];
            if (g_now - f.second > 3.0) f = {0, g_now};
            if (++f.first > 45 && !h.letGo.count(kv.first)) {
                h.letGo.insert(kv.first);
                logf("control %08X keeps being set by the game: left to it", kv.first);
            }
        }
    }
    return gameWrote;
}
void restoreHold(Hold& h, uintptr_t store) {
    if (store)
        for (auto& w : h.written) {
            auto o = h.own.find(w.first);
            if (o != h.own.end()) guardedSet(store, w.first, o->second);
        }
    h.written.clear();
}
void applyHold(Hold& h, uintptr_t store, const Vec& now, const Vec& want) {
    for (auto it = h.written.begin(); it != h.written.end();) {
        if (want.count(it->first)) { ++it; continue; }
        auto o = h.own.find(it->first);
        if (o != h.own.end()) guardedSet(store, it->first, o->second);
        it = h.written.erase(it);
    }
    for (auto& w : want) {
        if (h.letGo.count(w.first)) continue;
        auto n = now.find(w.first);
        if (n != now.end() && std::fabs(n->second - w.second) <= 1e-4f) { h.written[w.first] = w.second; continue; }
        if (guardedSet(store, w.first, w.second)) h.written[w.first] = w.second;
    }
}

// The control values for a stage, over the game's own body (own). Empty: leave the game's body as it is.
// love: the share of love handles taken back while a garment asks for it (0..1), of what the stage added.
constexpr uint32_t kLoveHandles = 0xB0C81E7Fu;
// A full stomach (0.33.1): added to Belly Fat and Belly Roundness, as their sliders would (1: 100 %). From weight.inc, per character.
constexpr uint32_t kBellyFat = 0xEFC858C0u, kBellyRound = 0xA1AEDE2Au;
std::atomic<float> g_fullFat[2] = {}, g_fullRound[2] = {};
// (0.37.0) Where Weight Goes: added to the controls, per character; from people.inc.
std::atomic<float> g_figAdd[2][NC] = {};
void setFigure(int who, const char* key, float v) {
    for (int i = 0; i < NC; ++i) if (!strcmp(kControls[i].key, key)) g_figAdd[who][i].store(std::isfinite(v) ? v : 0.f, std::memory_order_relaxed);
}
float figureAdd(int who, uint32_t id) {
    for (int i = 0; i < NC; ++i) if (kControls[i].more == id) return g_figAdd[who][i].load(std::memory_order_relaxed);
    return 0.f;
}
struct Edit { bool on = false; int who = -1; double beat = -10; Vals was; } g_edit;
// Gradual Change (0.37.0): the share of the body at Max by the scale, also between two sizes; -1: by the stage alone. From weight.inc.
bool g_gradual = true;
std::atomic<float> g_partNow[2] = {-1.f, -1.f};
float partFor(int who, int stage) {
    const float p = g_partNow[who].load(std::memory_order_relaxed);
    if (p < 0 || stage <= kVanillaMax || stage != stageOf(who) || (who == g_pedWho && (g_edit.on || g_preview || g_past.load() > 0))) return partOf(stage);
    return p;
}
// How far past Max a body is shown: only the played one, only at Max, only while Preview Past Max is on.
float pastFor(int who, int stage) { return who == g_pedWho && stage == kStages - 1 && !g_edit.on ? g_past.load() : 0.f; }
bool placeOf(uint32_t id) {  // where a part sits rather than how big it is: it stays as at Max
    static const char* const kPlace[] = {"breast_height", "breast_spacing", "cleavage", "chest_height", "hip_height"};
    for (const Control& c : kControls)
        if (c.more == id || (c.less && c.less == id))
            for (const char* k : kPlace) if (!strcmp(c.key, k)) return true;
    return false;
}
bool lessOf(uint32_t id) {  // the "smaller" half of a pair: past Max it stays where Max has it (going on would turn it the other way)
    for (const Control& c : kControls) if (c.less && c.less == id) return true;
    return false;
}
int g_pastCapped = 0;  // controls that reached the most the mod allows, in the last body past Max
Vec targets(int who, int stage, const Vec& own, float love = 0) {
    Vec out;
    const State& s = g_st[who];
    if (stage < 0) return out;
    if (stage <= kVanillaMax) {
        if (stage == s.vanilla) return out;  // the game's own body is that stage
        for (auto& kv : s.ref[stage])
            if (own.count(kv.first)) out[kv.first] = kv.second;
        return out;
    }
    // Where the extended stages start: the vanilla Max body (fat controls as learned; the rest as the game has them now).
    Vec start = own;
    for (auto& kv : s.ref[kVanillaMax])
        if (start.count(kv.first)) start[kv.first] = kv.second;

    // The body at Max: absolute values for fat and shape controls, deltas on the game's own for muscle.
    const ShapeFile& to = g_body[who].s;
    if (!to.ok) return out;
    const float t = partFor(who, stage), past = pastFor(who, stage);
    int capped = 0;
    for (auto& kv : own) {
        const uint32_t id = kv.first;
        auto g = [&](const Vec& v, float def) { auto it = v.find(id); return it != v.end() ? it->second : def; };
        float v;
        if (kindOf(id) == K_MUSCLE) {
            const float d = g(to.delta, 0) * t;
            if (d == 0) continue;
            v = kv.second + d;
        } else {
            const float s0 = g(start, kv.second);
            v = lerp(s0, g(to.abs, s0), t + (past <= 0 || lessOf(id) ? 0.f : kindOf(id) == K_FAT ? past : placeOf(id) ? 0.f : 0.5f * past));
            if (past > 0 && (v >= kCtlMax || v <= kCtlMin)) ++capped;
            if (id == kLoveHandles && love > 0 && v > s0) v = lerp(clampCtl(v), s0, std::min(1.f, love));
            if (!g_edit.on && (id == kBellyFat || id == kBellyRound)) v += (id == kBellyFat ? g_fullFat : g_fullRound)[who].load(std::memory_order_relaxed);
            if (!g_edit.on) v += figureAdd(who, id);
        }
        v = clampCtl(v);
        if (std::fabs(v - kv.second) > 1e-4f) out[id] = v;
    }
    if (past > 0) g_pastCapped = capped;
    return out;
}

// The stage a character shows: Preview is for the played one only.
// While the body at Max is open in the editor, that one.
int shownStage(int w) {
    if (g_edit.on && w == g_edit.who && w == g_pedWho) return kStages - 1;
    if (g_past.load() > 0 && w == g_pedWho) return kStages - 1;
    return g_preview && w == g_pedWho ? g_previewStage : bodyStage(w);
}

// A ped seen for the first time (now: its controls) can have our values on it already: it was held before the played
// character changed, or by this mod before an Insert reload. They must not pass for the game's own: muscle deltas would be
// added twice and the vanilla body learned wrong. Taken from what was held, else told by the stage's fat and shape values.
bool adopt(Hold& h, int who, const Vec& now) {
    for (auto it = g_parked.begin(); it != g_parked.end(); ++it)
        if (it->ped == h.ped && it->model == h.model && it->store == h.store) {
            h = *it;
            g_parked.erase(it);
            return !h.written.empty();
        }
    const int stage = bodyStage(who);
    if (stage <= kVanillaMax || g_st[who].ref[g_st[who].vanilla].empty()) return false;
    Vec own = now;
    for (auto& kv : g_st[who].ref[g_st[who].vanilla])
        if (own.count(kv.first)) own[kv.first] = kv.second;
    const ShapeFile& to = g_body[who].s;
    if (!to.ok) return false;
    for (auto& kv : to.abs)
        if (kindOf(kv.first) == K_SHAPE && own.count(kv.first)) own[kv.first] = kv.second - to.delta.at(kv.first);
    const Vec want = targets(who, stage, own);
    int same = 0;
    for (auto& kv : want) {
        if (kindOf(kv.first) == K_MUSCLE || kv.first == kLoveHandles || kv.first == kBellyFat || kv.first == kBellyRound || figureAdd(who, kv.first) != 0) continue;  // (love handles: less under some clothes; the others change by themselves)
        if (std::fabs(now.at(kv.first) - kv.second) > (g_partNow[who].load(std::memory_order_relaxed) < 0 ? 1e-3f : 0.02f)) return false;
        ++same;
    }
    if (same < 5) return false;
    for (auto& kv : want) {
        if (kindOf(kv.first) == K_MUSCLE) own[kv.first] = clampCtl(2 * now.at(kv.first) - kv.second);  // want = now + delta here
        h.written[kv.first] = now.at(kv.first);
    }
    h.own = own;
    return true;
}

bool recPut(uintptr_t a, uint32_t v);
// What the game's record says the level is, counting a step that waits in it by day: the game itself works its step out in the
// night, so such a one is this mod's, from a save made with 0.14 to 0.22 (they had her dressed anew that way).
int levelOf(const uint32_t* f) {
    if (int32_t(f[3]) == 1 && f[2] < 3) return int(f[2]) + 1;
    if (int32_t(f[3]) == -1 && f[2] == 1) return 0;
    return int(f[2]);
}

// The vanilla level from the game's own fat controls.
bool g_attrHooked = false;
void classify(int who) {
    State& s = g_st[who];
    if (s.vanilla < 0 || g_attrHooked) return;  // (the level comes from the game's report)
    const Vec fat = fatOnly(g_main.own);
    if (fat.empty()) return;
    const float fi = fatIndex(fat);
    int best = -1;
    float bd = 0.02f;
    for (int r = 0; r < 4; ++r)
        if (const float d = std::fabs(fi - fatIndex(s.ref[r])); d <= bd) bd = d, best = r;
    if (best < 0 || best == s.vanilla) return;
    logf("%s: the body is vanilla %s now (was %s)", whoName(who), kVanillaName[best], kVanillaName[s.vanilla]);
    s.vanilla = best;
    g_dirty = true;
}

// ============================================================================================
//  Saves: which slot the game loads and writes (seen from the layer opening the save files)
// ============================================================================================
// Under larp / Vodka a save slot is a folder ...\saves\...\SARC000N~<hash>\v<version>\ with blob "0" (the save) and
// "1" (its header, read for the load menu). Reading blob 0 is a load; creating a file in the folder is a save. Opened without
// the right to read it, blob 0 is only looked up for its size: Vodka does that to every slot whenever the saves are listed.
// vodka.exe opens them with kernel32 CreateFileW, so its import of it is pointed here.
// (0.73.98) CNF 2.0 (cnf.exe) keeps them in ...\GameSave\<user>\<scid>\<hash>\v<version>\: the folder is only the hash, which is the
// FNV-1a 64 of the slot's name ("SARC0003"), and its blobs are the other way round: "0" the header, "1" the save.
using CreateFileWFn = HANDLE(WINAPI*)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
CreateFileWFn g_realCreateFileW = nullptr;
std::vector<void**> g_patched;
using CreateFile2Fn = HANDLE(WINAPI*)(LPCWSTR, DWORD, DWORD, DWORD, LPCREATEFILE2_EXTENDED_PARAMETERS);
CreateFile2Fn g_realCreateFile2 = nullptr;  // (0.73.98) cnf.exe imports it too
std::vector<void**> g_patched2;
volatile LONG g_inHook = 0;
CRITICAL_SECTION g_evLock;
bool g_evLockInit = false;
struct SaveEvent { bool load; int slot; ULONGLONG t; bool kept = false; };  // t: the real time, as the ticks stop in the pause menu
std::vector<SaveEvent> g_events;
// (0.73.54) The pause menu stops our frames, and a save was kept on the next frame: so a save made in the menu was kept only once
// the game went on, and one made just before quitting never was (2026-12-26: the day-24 game saved into slot 14 at 21:25:36, the
// window closed at 21:25:41; loaded again, slot 14 had the stages from ten days before and no weight, and Lucia came back four
// stages and 22 kg lighter). Now, while no frame of ours runs and the last one was in play, a save is kept at once, here, on the
// game's own thread: what is kept is what the last frame left, which is what the game saved. Only our own files are written
// (saves.ini, lifestyle.ini, mood.ini): no game call and nothing of Kerosene's, as the game's script thread may be waiting.
CRITICAL_SECTION g_frameLock;  // held while our tick runs (tick()), so the two never overlap
bool g_frameLockInit = false;
std::atomic<ULONGLONG> g_lastFrameAt{0}, g_lastPlayAt{0};  // the last frame of ours; the last one with the game in play
std::atomic<bool> g_keepHere{false};  // the addon is running: set as it starts, cleared first as it stops
bool keepInMenu(int slot);  // below, after keepStages

// (0.73.98) The slot of a CNF save folder's name (16 hex digits), or -1: the profile's and the settings' folders are named the same way.
int slotOfHash(uint64_t hash) {
    for (int n = 0; n < 100; ++n) {
        char name[16];
        snprintf(name, sizeof name, "SARC%04d", n);
        uint64_t h = 0xCBF29CE484222325ull;
        for (const char* c = name; *c; ++c) h = (h ^ uint8_t(*c)) * 0x100000001B3ull;
        if (h == hash) return n;
    }
    return -1;
}
bool inCnf(const wchar_t* path) { return wcsstr(path, L"\\GameSave\\") || wcsstr(path, L"/GameSave/"); }
int slotOfCnf(const wchar_t* path) {
    for (const wchar_t* c = path; *c; ++c) {
        if (*c != L'\\' && *c != L'/') continue;
        uint64_t v = 0;
        int i = 0;
        for (; i < 16; ++i) {
            const wchar_t d = c[1 + i];
            const int x = d >= L'0' && d <= L'9' ? d - L'0' : d >= L'a' && d <= L'f' ? d - L'a' + 10 : d >= L'A' && d <= L'F' ? d - L'A' + 10 : -1;
            if (x < 0) break;
            v = v << 4 | uint64_t(x);
        }
        if (i < 16 || (c[17] != L'\\' && c[17] != L'/')) continue;  // (the user's folder has 16 digits as well: no slot has its number)
        if (const int slot = slotOfHash(v); slot >= 0) return slot;
    }
    return -1;
}
int slotOf(const wchar_t* path) {
    if (inCnf(path)) return slotOfCnf(path);
    const wchar_t* s = wcsstr(path, L"\\saves\\");
    if (!s) s = wcsstr(path, L"/saves/");
    if (!s) return -1;
    const wchar_t* c = wcsstr(s, L"SARC");
    if (!c) return -1;
    int n = 0;
    for (int i = 4; i < 8; ++i) {
        if (c[i] < L'0' || c[i] > L'9') return -1;
        n = n * 10 + (c[i] - L'0');
    }
    return n;
}
void noteFile(const wchar_t* path, DWORD access, DWORD disp) {
    const int slot = slotOf(path);
    if (slot < 0) return;
    const wchar_t* leaf = wcsrchr(path, L'\\');
    const wchar_t* leaf2 = wcsrchr(path, L'/');
    if (leaf2 > leaf) leaf = leaf2;
    leaf = leaf ? leaf + 1 : path;
    const bool writing = (access & GENERIC_WRITE) || disp == CREATE_ALWAYS || disp == CREATE_NEW;
    const bool reading = (access & (GENERIC_READ | GENERIC_ALL | FILE_READ_DATA)) != 0;
    const bool load = !writing && reading && wcscmp(leaf, inCnf(path) ? L"1" : L"0") == 0;
    if (!writing && !load) return;
    const bool kept = writing && g_keepHere.load() && !g_detaching && keepInMenu(slot);  // (0.73.54)
    EnterCriticalSection(&g_evLock);
    if (g_events.size() >= 64) g_events.erase(g_events.begin());  // (the last ones count)
    g_events.push_back({load, slot, GetTickCount64(), kept});
    LeaveCriticalSection(&g_evLock);
}
HANDLE WINAPI hookCreateFileW(LPCWSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sa, DWORD disp, DWORD flags, HANDLE tmpl) {
    InterlockedIncrement(&g_inHook);
    HANDLE h = g_realCreateFileW(name, access, share, sa, disp, flags, tmpl);
    if (name && h != INVALID_HANDLE_VALUE) {
        const DWORD err = GetLastError();
        noteFile(name, access, disp);
        SetLastError(err);
    }
    InterlockedDecrement(&g_inHook);
    return h;
}
HANDLE WINAPI hookCreateFile2(LPCWSTR name, DWORD access, DWORD share, DWORD disp, LPCREATEFILE2_EXTENDED_PARAMETERS ext) {  // (0.73.98)
    InterlockedIncrement(&g_inHook);
    HANDLE h = g_realCreateFile2(name, access, share, disp, ext);
    if (name && h != INVALID_HANDLE_VALUE) {
        const DWORD err = GetLastError();
        noteFile(name, access, disp);
        SetLastError(err);
    }
    InterlockedDecrement(&g_inHook);
    return h;
}
bool hookSaves() {
    if (!g_patched.empty()) return true;  // since the module was loaded
    if (!g_evLockInit) InitializeCriticalSection(&g_evLock), g_evLockInit = true;
    if (!g_frameLockInit) InitializeCriticalSection(&g_frameLock), g_frameLockInit = true;  // (0.73.54)
    const HMODULE exe = GetModuleHandleW(nullptr);
    void* k32 = reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "CreateFileW"));
    HMODULE kbm = GetModuleHandleW(L"kernelbase.dll");
    void* kb = kbm ? reinterpret_cast<void*>(GetProcAddress(kbm, "CreateFileW")) : nullptr;
    void* k32b = reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "CreateFile2"));  // (0.73.98)
    void* kbb = kbm ? reinterpret_cast<void*>(GetProcAddress(kbm, "CreateFile2")) : nullptr;
    if (!exe || !k32) return false;
    auto* b = reinterpret_cast<uint8_t*>(exe);
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(b);
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(b + dos->e_lfanew);
    const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress) return false;
    for (auto* d = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(b + dir.VirtualAddress); d->Name; ++d)
        for (auto* t = reinterpret_cast<void**>(b + d->FirstThunk); *t; ++t) {
            const bool two = (k32b && *t == k32b) || (kbb && *t == kbb);
            if (two) {
                g_realCreateFile2 = reinterpret_cast<CreateFile2Fn>(*t);
                DWORD was = 0;
                if (!VirtualProtect(t, sizeof(void*), PAGE_READWRITE, &was)) continue;
                *t = reinterpret_cast<void*>(&hookCreateFile2);
                VirtualProtect(t, sizeof(void*), was, &was);
                g_patched2.push_back(t);
                continue;
            }
            if (*t != k32 && (!kb || *t != kb)) continue;
            if (!g_realCreateFileW) g_realCreateFileW = reinterpret_cast<CreateFileWFn>(*t);
            DWORD old = 0;
            if (!VirtualProtect(t, sizeof(void*), PAGE_READWRITE, &old)) continue;
            *t = reinterpret_cast<void*>(&hookCreateFileW);
            VirtualProtect(t, sizeof(void*), old, &old);
            g_patched.push_back(t);
        }
    return !g_patched.empty();
}
void unhookSaves() {
    for (void** t : g_patched) {
        DWORD old = 0;
        if (VirtualProtect(t, sizeof(void*), PAGE_READWRITE, &old)) {
            *t = reinterpret_cast<void*>(g_realCreateFileW);
            VirtualProtect(t, sizeof(void*), old, &old);
        }
    }
    g_patched.clear();
    for (void** t : g_patched2) {
        DWORD old = 0;
        if (VirtualProtect(t, sizeof(void*), PAGE_READWRITE, &old)) {
            *t = reinterpret_cast<void*>(g_realCreateFile2);
            VirtualProtect(t, sizeof(void*), old, &old);
        }
    }
    g_patched2.clear();
    if (!waitOut(g_inHook)) pinModule("a file call is still inside the save hook");
}

namespace life {  // lifestyle.inc: conditioning and the day go with each save; the day's burn can cancel the nightly gain
void keep(int slot);
void load(int slot);
bool burnCancels(int w);
bool weighs();  // weight.inc decides the stage: the game's nightly step is held
void burnUsed(int w);
}
// Each slot's stages: saves.ini, "<slot>.<who>=<vanilla>,<extra>".
std::map<int, std::pair<int, int>> g_slot[2];
int g_loadedSlot = -1;
// (0.73.55) Playthroughs. The game's saves don't say which game they belong to (the header of each holds the time, sizes and the last
// mission's name), so the mod numbers them: each save carries the number of the playthrough it was made in (saves.ini, <slot>.playthrough;
// a save from before: 1), a load makes its number the one played, and Tools > Start a New Playthrough begins a new one from nothing.
// What each save had of perks, outfits, rides and foods goes with it too (playthrough.inc). The user: "a new campaign 2 will start from 0".
int g_play = 1;                  // the playthrough played now
int g_playMost = 1;              // the highest number given
std::map<int, int> g_slotPlay;   // each save slot's
int slotPlay(int slot) { const auto it = g_slotPlay.find(slot); return it != g_slotPlay.end() ? it->second : 1; }
// A new game shows as the world coming back, or the game starting, with no save loaded: then the mod asks (it never starts over by itself)
ULONGLONG g_moduleAt = 0;                          // when this copy of the mod was loaded (DllMain)
ULONGLONG g_gapEndAt = 0, g_gapLen = 0;            // the last time our frames stood 5 s or more (a loading screen, or the pause menu), and how long
bool g_gapFaded = false;                           // the screen faded in after it (a loading screen does; the pause menu doesn't)
ULONGLONG g_newPending = 0;                        // the played character changed then with no save loaded: looked at again 3 s on
int g_newWhy = 0;                                  // 1: after the frames stood; 2: the game's first character, no save loaded
int g_suspect = 0;                                 // the same, once taken for a new game: shown in Tools > Playthrough until a load or a new one
void progressKeep(int slot);                       // playthrough.inc
void progressLoad(int slot, int was);
void newGameMaybe(bool first, bool loaded);
void loadSlots() {
    auto kv = readIni(g_dir + "saves.ini");
    int keptSlot = -1;
    for (auto& e : kv) {
        if (e.first == "current.playthrough") { g_play = std::max(1, atoi(e.second.c_str())); continue; }  // (0.73.55)
        if (e.first == "playthroughs") { g_playMost = std::max(1, atoi(e.second.c_str())); continue; }
        if (e.first == "current.slot") { keptSlot = atoi(e.second.c_str()); continue; }
        int slot = -1;
        char who[16] = "";
        if (sscanf(e.first.c_str(), "%d.%15s", &slot, who) != 2 || slot < 0) continue;
        if (strcmp(who, "playthrough") == 0) { g_slotPlay[slot] = std::max(1, atoi(e.second.c_str())); continue; }
        int v = -1, x = 0;
        if (sscanf(e.second.c_str(), "%d,%d", &v, &x) != 2) continue;
        const int w = strcmp(who, "jason") == 0 ? JASON : strcmp(who, "lucia") == 0 ? LUCIA : -1;
        if (w >= 0) g_slot[w][slot] = {v, x};
    }
    // (0.73.55) the slot played, kept over Insert (which loads no save): only in the same run of the game (a new start has loaded none yet)
    const auto run = kv.find("current.run");
    if (run != kv.end() && strtoul(run->second.c_str(), nullptr, 10) == GetCurrentProcessId()) g_loadedSlot = keptSlot;
}
void saveSlots() {
    std::ofstream f(wpath(g_dir + "saves.ini"), std::ios::trunc);
    f << "# Living Large per save slot (SARC number): <slot>.<who>=<vanilla level>,<added stages>; <slot>.playthrough=<the playthrough it was made in>\n";
    for (int w = 0; w < 2; ++w)
        for (auto& s : g_slot[w]) f << s.first << "." << whoKey(w) << "=" << s.second.first << "," << s.second.second << "\n";
    g_playMost = std::max(g_playMost, g_play);  // (0.73.55)
    f << "current.playthrough=" << g_play << "\n" << "playthroughs=" << g_playMost << "\n" << "current.slot=" << g_loadedSlot << "\n"
      << "current.run=" << GetCurrentProcessId() << "\n";
    for (auto& s : g_slotPlay) f << s.first << ".playthrough=" << s.second << "\n";
}
// A load is told apart from the load menu: the menu may read every slot's save at once, a load reads one slot's, and only
// a load rebuilds the played ped afterwards. So one slot read alone becomes a candidate, applied when the played ped changes
// within two minutes. Both can have happened before the first tick that hears of them, so they go by the real time.
std::set<int> g_burst;
ULONGLONG g_burstLast = 0;
int g_candidate = -1;
ULONGLONG g_candidateT = 0;
ULONGLONG g_pedChangeT = 0;   // when the played ped last changed, or first came
bool g_firstPedSeen = false;
std::set<int> g_heldSaves;    // written while a candidate waited: whose stages they get is known once it is decided
constexpr ULONGLONG kAlone = 750, kConfirm = 120000;
struct KeptSave { ULONGLONG at = 0, last = 0; };  // (0.73.88) when a save was kept, and its last file (see keepOnce)
std::map<int, KeptSave> g_keptSaves;
void applyLoad(int slot) {
    const int was = g_play;  // (0.73.55)
    g_keptSaves.clear();  // (0.73.88) what a save is given now is the loaded one's
    g_play = slotPlay(slot), g_newPending = 0, g_suspect = 0;
    g_loadedSlot = slot;
    for (int w = 0; w < 2; ++w) {
        auto it = g_slot[w].find(slot);
        if (it != g_slot[w].end()) {
            if (it->second.first >= 0) g_st[w].vanilla = it->second.first;
            g_st[w].extra = it->second.second;
        } else {
            g_st[w].extra = 0;  // a save from before the mod: the game's own level
        }
    }
    g_dirty = true;
    g_shownStage[0] = g_shownStage[1] = -2;
    liveInvalidate(8.0);  // the world was rebuilt: new record objects
    life::load(slot);
    progressLoad(slot, was);  // (0.73.55) its perks, outfits, rides and foods
    saveSlots();  // (the playthrough and the slot played, for Insert)
    logf("save slot %d loaded: Lucia vanilla %d extra %d, Jason vanilla %d extra %d, playthrough %d%s", slot, g_st[LUCIA].vanilla,
         g_st[LUCIA].extra, g_st[JASON].vanilla, g_st[JASON].extra, g_play, was != g_play ? (" (was " + std::to_string(was) + ")").c_str() : "");
}
double g_keepMs[3] = {};  // (0.73.88) what the files kept with a save took in this update: saves.ini, the body and mood, the playthrough's
int g_keepRuns = 0, g_keepSame = 0;
void keepStages(int slot) {
    const int64_t a = perf::ticks();
    for (int w = 0; w < 2; ++w) g_slot[w][slot] = {g_st[w].vanilla, g_st[w].extra};
    g_slotPlay[slot] = g_play;  // (0.73.55)
    saveSlots();
    const int64_t b = perf::ticks();
    life::keep(slot);
    const int64_t c = perf::ticks();
    progressKeep(slot);
    g_keepMs[0] += perf::msOf(b - a), g_keepMs[1] += perf::msOf(c - b), g_keepMs[2] += perf::msOf(perf::ticks() - c), ++g_keepRuns;
}
// (0.73.88) One save of the game is several files (four, some 10 ms apart), and each one opened is heard of: what goes with the save was written
// again for every one of them, some twenty files on the game's own thread (608 ms in one update on 2026-12-30). Now the first one keeps it
// and the others of the same save, each within a second of the one before, don't. Never more than 5 s on one keeping, and a load or a new
// playthrough in between starts afresh.
constexpr ULONGLONG kSameSave = 1000, kKeepMost = 5000;
bool sameSave(int slot, ULONGLONG t) {
    const auto it = g_keptSaves.find(slot);
    if (it == g_keptSaves.end()) return false;
    KeptSave& k = it->second;
    if (t < k.last || t - k.last > kSameSave || t - k.at > kKeepMost) return false;
    k.last = t;
    return true;
}
void keepOnce(int slot, ULONGLONG t) {
    if (sameSave(slot, t)) return (void)++g_keepSame;
    keepStages(slot);
    g_keptSaves[slot] = {t, t};
}
// (0.73.54) a save written while the pause menu is up (see g_frameLock): kept now, once for the save's several files
bool keepGuarded(int slot) {
    __try {
        keepStages(slot);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
bool keepInMenu(int slot) {
    if (!g_frameLockInit || !TryEnterCriticalSection(&g_frameLock)) return false;  // our tick is running: it keeps it
    static int lastSlot = -1;
    static ULONGLONG lastAt = 0;
    bool kept = false;
    const ULONGLONG now = GetTickCount64(), f = g_lastFrameAt.load(), p = g_lastPlayAt.load();
    // no frame for 0.4 s, the last one in play (not a loading screen), and no load waiting to be told apart from the menu
    if (g_keepHere.load() && f && p && now - f > 400 && f - p < 400 && g_candidate < 0) {
        kept = slot == lastSlot && now - lastAt < 5000 ? true : keepGuarded(slot);
        if (kept) lastSlot = slot, lastAt = now;
    }
    LeaveCriticalSection(&g_frameLock);
    return kept;
}
void dropCandidate() {
    g_candidate = -1;
    for (int slot : g_heldSaves) keepStages(slot);
    g_heldSaves.clear();
}
// Called when the played ped changed: a pending load is applied now. first: the session's first one, however long it took to come.
bool loadConfirm(bool first = false) {
    const bool apply = g_candidate >= 0 && (first || GetTickCount64() - g_candidateT < kConfirm);
    if (apply) applyLoad(g_candidate);
    dropCandidate();
    return apply;
}
void pedChanged() {
    const bool first = !g_firstPedSeen;
    g_pedChangeT = GetTickCount64(), g_firstPedSeen = true;
    newGameMaybe(first, loadConfirm(first));  // (0.73.55)
}
void closeBurst() {
    if (g_burst.size() == 1) {
        g_candidate = *g_burst.begin(), g_candidateT = g_burstLast;
        logf("save slot %d read alone: a load if the world reloads", g_candidate);
        if (g_firstPedSeen && g_pedChangeT >= g_candidateT && g_pedChangeT - g_candidateT < kConfirm) loadConfirm();  // it has already
    }
    g_burst.clear();
}
void takeSaveEvents() {
    std::vector<SaveEvent> ev;
    EnterCriticalSection(&g_evLock);
    ev.swap(g_events);
    LeaveCriticalSection(&g_evLock);
    static int lastSaved = -1;
    static double lastSavedAt = -100;
    for (const SaveEvent& e : ev) {
        if (static int told = 0; told < 40) ++told, logf("save file: slot %d %s", e.slot, e.load ? "read" : "written");  // (0.73.98)
        if (!g_burst.empty() && e.t - g_burstLast > kAlone) closeBurst();
        if (e.load) {
            g_burst.insert(e.slot);
            g_burstLast = e.t;
        } else {
            g_burst.erase(e.slot);  // (read for the writing)
            if (e.kept) {  // (0.73.54) kept already, in the pause menu, as it was written
                if (e.slot != lastSaved || g_now - lastSavedAt > 5) logf("save slot %d written in the pause menu: stages kept with it at once", e.slot);
                lastSaved = e.slot, lastSavedAt = g_now;
                g_keptSaves[e.slot] = {e.t, e.t};  // (0.73.88) a last file of it heard of in play isn't a save of its own
                continue;
            }
            if (g_candidate == e.slot && e.t - g_candidateT < 5000) dropCandidate();
            if (g_candidate >= 0) g_heldSaves.insert(e.slot);
            else keepOnce(e.slot, e.t);
            if (e.slot != lastSaved || g_now - lastSavedAt > 5) logf("save slot %d written: stages kept with it", e.slot);
            lastSaved = e.slot, lastSavedAt = g_now;
        }
    }
    if (const double all = g_keepMs[0] + g_keepMs[1] + g_keepMs[2]; g_keepRuns && all > 20.0) {  // (0.73.88)
        static int told = 0;
        if (told++ < 40) logf("a save kept slowly: %.1f ms (saves.ini %.1f, body and mood %.1f, playthrough %.1f), written %d time(s), %d more file(s) of the same save", all,
                              g_keepMs[0], g_keepMs[1], g_keepMs[2], g_keepRuns, g_keepSame);
    }
    g_keepMs[0] = g_keepMs[1] = g_keepMs[2] = 0, g_keepRuns = g_keepSame = 0;
    const ULONGLONG t = GetTickCount64();
    if (!g_burst.empty() && t - g_burstLast > kAlone) closeBurst();
    if (g_candidate >= 0 && g_firstPedSeen && t - g_candidateT >= kConfirm) dropCandidate();  // the world didn't reload
}

// ============================================================================================
//  Twins: other peds that show the played character's body (the wardrobe's preview)
// ============================================================================================
constexpr uint32_t kPedPoolRva = 0x0ABB6918;
bool g_scene = false, g_sceneBlack = false;  // the game plays a scene with the character (sceneTick); the screen is black
double g_twinScanAt = 0;
double g_dressedUntil = 0;  // clothes just changed: for a while a double (the wardrobe's, a shop's) is looked for more often
double g_otherAt = 0;  // when the other character's body is next compared with its stage
uint32_t charHashOf(int w) { return w == JASON ? kJasonHash : kLuciaHash; }
int g_poolSeen = 0;
uintptr_t poolObject(uintptr_t arr, uint32_t stride, int idx) { return arr + uintptr_t(idx) * stride; }
// How many places of it can be read at all: the memory after it is reserved and not there. Asking costs far less than a fault.
int poolPlaces(uintptr_t arr, uint32_t stride) {
    uintptr_t q = arr;
    const uintptr_t most = arr + uintptr_t(stride) * 4096;
    MEMORY_BASIC_INFORMATION mi;
    while (q < most && VirtualQuery(reinterpret_cast<void*>(q), &mi, sizeof mi) && mi.State == MEM_COMMIT && !(mi.Protect & (PAGE_GUARD | PAGE_NOACCESS))) {
        const uintptr_t to = reinterpret_cast<uintptr_t>(mi.BaseAddress) + mi.RegionSize;
        if (to <= q) break;
        q = to;
    }
    return int((std::min(q, most) - arr) / stride);
}
// The same body: the same controls, the same values (the game's own), and not a plain one.
bool sameBody(const Vec& a, const Vec& b) {
    if (a.size() < 20 || a.size() != b.size()) return false;
    int nonzero = 0;
    for (auto& kv : a) {
        auto it = b.find(kv.first);
        if (it == b.end() || std::fabs(it->second - kv.second) > 1e-3f) return false;
        if (std::fabs(kv.second) > 0.02f) ++nonzero;
    }
    return nonzero >= 5;
}
// A ped's model record (CPed +0x20, as Kerosene's looks.cpp reads it). Jason's and Lucia's models are theirs alone, so
// a ped with the played character's model is that character: the wardrobe's preview, whatever body it was given. The
// body comparison alone missed it when the game's values on the preview weren't the ones last seen on the played ped.
uintptr_t modelRecord(uintptr_t ped) {
    uintptr_t m = 0;
    return ped && rd(ped + 0x20, m) && m > 0x10000 ? m : 0;
}
// A copy of the played ped made with our values already on it: those aren't the game's own.
bool hasOurBody(const Vec& body) {
    if (g_main.written.size() < 5) return false;
    for (auto& w : g_main.written) {
        auto it = body.find(w.first);
        if (it == body.end() || std::fabs(it->second - w.second) > 1e-3f) return false;
    }
    return true;
}
// The other character's model, from its ped (the game's own list of characters), until it is known.
void learnOther(int w) {
    static double at = 0;
    if (g_model[w] || g_now < at) return;
    at = g_now + 2.0;
    const Entity pc = PERSCHAR::_CREATE_PERSISTENT_CHARACTER(charHashOf(w));
    if (!pc.valid()) return;
    const Ped p = PERSCHAR::_GET_PERSCHAR_PED_INDEX(pc);
    if (!p.valid() || !ENTITY::DOES_ENTITY_EXIST(p)) return;
    g_model[w] = modelRecord(guardedResolve(p.a, p.b));
    if (g_model[w]) logf("%s's model: %llX", whoName(w), (unsigned long long)g_model[w]);
}
void addOther(int w, uintptr_t obj, int slot) {
    for (auto& t : g_others)
        if (t.ped == obj) return;
    Hold h;
    Vec body;
    h.ped = obj, h.model = g_model[w], h.store = storeOf(obj);
    if (!h.store || !readDofs(h.store, body)) return;
    const bool ours = adopt(h, w, body);
    const int stage = bodyStage(w);
    logf("%s is here too: ped %llX (pool slot %d), stage %s; the body %s, fat index %.3f", whoName(w), (unsigned long long)obj, slot,
         stage < 0 ? "not known" : kStageName[stage], ours ? "is ours already" : "is the game's", fatIndex(fatOnly(body)));
    g_others.push_back(h);
    g_otherAt = 0;
}
// What the search knows of each ped (by its place in the pool): who was looked at, and when to look again. A ped is another one when its
// model or its number in the game changes. Its body is read a few times early on (bodies come in late), then every 6 s.
struct Looked { uintptr_t model = 0; uint32_t ecs = 0; int times = 0; double next = 0; };
std::vector<Looked> g_looked;
uintptr_t g_lookedFor = 0;             // the played ped they were compared with
std::vector<uintptr_t> g_builtStores;  // bodies the game has just dressed: looked at at once
// The pool is gone through in pieces, going on where the last update stopped: 0.30.8 went through all of it at every update while bodies were
// left to read, and in the game that alone takes milliseconds. Only up to a little past the last ped seen, all of it every eighth time.
int g_sweepAt = 0, g_sweepTop = 0, g_sweeps = 0;
double g_sweepFrom = 0;
std::vector<uintptr_t> g_sweepBuilt;
constexpr double kSweepMs = 0.4, kSweepBuiltMs = 1.0;  // the time one update may take for it
void scanTwins() {
    if (g_now < g_twinScanAt) return;
    const double every = g_now < g_dressedUntil ? 0.0 : g_scene ? 0.2 : 1.0;  // (a scene may bring its own double of the character: shaped before it is seen for long)
    g_twinScanAt = g_now + every;
    if (g_lookedFor != g_main.ped) g_looked.clear(), g_lookedFor = g_main.ped, g_sweepAt = 0, g_sweeps = 0;
    if (g_sweepAt == 0) g_sweepFrom = g_now, g_sweepBuilt = std::move(g_builtStores), g_builtStores.clear();  // (those dressed meanwhile: next time round)
    const std::vector<uintptr_t>& built = g_sweepBuilt;
    const int64_t began = perf::ticks();
    const double most = built.empty() && g_now >= g_dressedUntil ? kSweepMs : kSweepBuiltMs;  // (a double seen before it is shaped jumps into shape)
    uintptr_t vt = 0, pool = 0, arr = 0;
    uint32_t stride = 0;
    if (!rd(g_main.ped, vt) || !rd(g_base + kPedPoolRva, pool) || !rd(pool, arr) || !rd(pool + 8, stride)) return;
    if (stride < 0x100 || stride > 0x10000) return;
    const uintptr_t model = modelRecord(g_main.ped);
    // drop twins that are gone (or whose place in the pool another ped took)
    for (auto it = g_twins.begin(); it != g_twins.end();) {
        uintptr_t v = 0;
        if (!rd(it->ped, v) || v != vt || modelRecord(it->ped) != it->model || !storeOf(it->ped)) {
            logf("twin %llX gone", (unsigned long long)it->ped);
            it = g_twins.erase(it);
        } else {
            ++it;
        }
    }
    const int other = 1 - g_pedWho;
    learnOther(other);
    int peds = 0;
    const int end = std::min(poolPlaces(arr, stride), g_sweeps % 8 == 0 ? 4096 : g_sweepTop + 64);
    int i = g_sweepAt;
    for (; i < end; ++i) {
        if ((i & 15) == 15 && perf::msOf(perf::ticks() - began) > most) break;
        const uintptr_t obj = poolObject(arr, stride, i);
        uintptr_t v = 0;
        if (!rd(obj, v)) continue;
        if (v != vt) continue;
        ++peds;
        g_sweepTop = std::max(g_sweepTop, i);
        if (obj == g_main.ped) continue;
        if (g_model[other] && g_model[other] != model && modelRecord(obj) == g_model[other]) {
            addOther(other, obj, i);
            continue;
        }
        bool known = false;
        for (auto& t : g_twins) known = known || t.ped == obj;
        if (known) continue;
        Vec body;
        const uintptr_t m = modelRecord(obj);
        const bool byModel = model && m == model;
        if (!byModel) {
            uint32_t ecs = 0;
            rd(obj + kEcsOff, ecs);
            if (g_looked.size() <= size_t(i)) g_looked.resize(size_t(i) + 1);
            Looked& l = g_looked[size_t(i)];
            if (l.model != m || l.ecs != ecs) l = Looked{m, ecs, 0, 0};
            const bool dressed = !built.empty() && std::find(built.begin(), built.end(), storeOf(obj)) != built.end();
            if (!dressed) {
                if (g_now < l.next) continue;
                if (perf::msOf(perf::ticks() - began) > most) break;  // from here on in the next update
            }
            l.next = g_now + (++l.times < 4 ? 1.0 : 6.0);
        }
        if (!readDofs(storeOf(obj), body)) continue;
        const bool same = sameBody(g_main.own, body), ours = byModel && hasOurBody(body);
        if (!byModel && !same) continue;
        Hold h;
        h.ped = obj;
        h.model = m;
        if (ours) h.own = g_main.own, h.written = g_main.written;
        g_twins.push_back(h);
        logf("twin of %s found: ped %llX (pool slot %d, by %s; its body %s, fat index %.3f, the played ped's %.3f)", whoName(g_pedWho),
             (unsigned long long)obj, i, byModel ? "model" : "body", ours ? "is ours already" : same ? "is the game's" : "differs",
             fatIndex(fatOnly(body)), fatIndex(fatOnly(g_main.own)));
    }
    if (i < end) g_sweepAt = i, g_twinScanAt = g_now;  // not through yet
    else {
        if (++g_sweeps % 8 == 0) g_sweepTop = 0;       // (learned anew by the whole one that comes next: the pool empties)
        g_sweepAt = 0, g_sweepBuilt.clear(), g_twinScanAt = std::max(g_now, g_builtStores.empty() ? g_sweepFrom + every : g_now);
    }
    if (peds != g_poolSeen) g_poolSeen = peds;
}
// For the log: every ped in the pool with body controls that could be a copy of the played one (Tools page).
// ---- fitness record (the fitness script's per-character data) ------------------------------------
// From the decrypted saves (ScriptSaveBlocks[15], 2026-12-10): per character {character hash, fat level, fat level,
// 0, float progress, 0, 0, 0, 0, int, int, int, int (a meter), time, bool}. The script keeps it in memory; it is found by
// the character hash followed by the level twice, in 8-byte slots (script values) or 4-byte fields.
// a = S+4 (the body-type id; S+0 is the character hash), fat level at a+stride. live: a script object field points at
// it (the character object's field 72 holds the record object; script 000069 class 1149 methods 10/11 read/write S+4).
struct FitHit { uintptr_t a; int stride; uint32_t who; bool live = false; };
// Pattern (the save's field order, 4-byte fields as the live meal log uses): [level, level, 0, progress (float),
// 0, 0, 0, 0, a, b, c, meter, time]; or the same in 8-byte slots. FitHit.a points at the first level.
uint32_t g_fitTimeLo = 1500000000u, g_fitTimeHi = 1700000000u;  // the record's time must fall here (set from the game clock)
int g_fitWant = -1;                                              // the level the record must hold (-1: any)
size_t scanFit(const uint32_t* p, size_t n, FitHit* out, size_t cap) {
    size_t k = 0;
    const uint32_t lo = g_fitTimeLo, hi = g_fitTimeHi;
    const int want = g_fitWant;
    auto isTime = [lo, hi](uint32_t t) { return t >= lo && t <= hi; };
    auto okFloat = [](uint32_t u) {
        float f;
        memcpy(&f, &u, 4);
        return u == 0 || (std::isfinite(f) && f > -1000.f && f < 1000.f);
    };
    __try {
        for (size_t i = 1; i + 28 < n && k < cap; ++i) {
            // 4-byte fields after the character id: S+4 body-type id (muscle*4 + fat, 16+ enhanced), S+8 fat level,
            // S+12 pending change -1/0/+1, S+16 float, S+20 muscle level (script 000069 func_257bea), S+24..+32 counters (not
            // always 0: Jason's +32 was 1, and his record was never found for it), S+44 a meter that goes past 100 with the muscle at its
            // top (130 and 115 seen)
            const uint32_t id = p[i], F = p[i + 1], pend = p[i + 2], M = p[i + 4];
            if ((p[i - 1] == kLuciaHash || p[i - 1] == kJasonHash) && F <= 3 && M <= 4 && id <= 20 && (id == M * 4 + F || id >= 16) &&
                (want < 0 || F == uint32_t(want)) && (pend == 0 || pend == 1 || pend == 0xFFFFFFFFu) && okFloat(p[i + 3]) &&
                p[i + 5] < 100000 && p[i + 6] < 100000 && p[i + 7] < 1000 && p[i + 8] < 1000 && p[i + 9] < 1000 && p[i + 10] < 1000 && p[i + 11] < 1000 &&
                isTime(p[i + 12])) {
                out[k++] = {uintptr_t(p + i), 4, p[i - 1]};
                continue;
            }
            const uint32_t L = p[i];
            if (L > 3 || p[i + 1] != L || (want >= 0 && L != uint32_t(want))) continue;
            // 8-byte slots (not seen in game; kept off unless the id is there too)
            if (i >= 2 && (p[i - 2] == kLuciaHash || p[i - 2] == kJasonHash) && ((uintptr_t(p + i)) & 7) == 0 && p[i + 1] == 0 && p[i + 2] == L && p[i + 3] == 0 && p[i + 4] == 0 && p[i + 5] == 0 &&
                okFloat(p[i + 6]) && p[i + 8] == 0 && p[i + 10] == 0 && p[i + 12] == 0 && p[i + 14] == 0 && p[i + 22] < 1000 && isTime(p[i + 24]))
                out[k++] = {uintptr_t(p + i), 8, p[i - 2]};
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return k;
}
// qwords in p[0..n) equal to one of tv: where (at) and which (ti)
size_t scanPtrs(const uint64_t* q, size_t n, const uintptr_t* tv, size_t tn, uintptr_t* at, size_t* ti, size_t cap) {
    size_t k = 0;
    __try {
        for (size_t i = 0; i < n && k < cap; ++i) {
            const uint64_t v = q[i];
            if (v < 0x10000 || v > 0x7FFFFFFFFFFFull) continue;
            for (size_t t = 0; t < tn; ++t)
                if (v == tv[t]) { at[k] = uintptr_t(q + i), ti[k] = t, ++k; break; }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return k;
}
// ---- the live fitness record: the game's own level, held at High ------------------------------------------------
// S: the record (S+0 character hash, +4 body-type id, +8 fat level, +12 pending -1/0/+1, +20 muscle level), the
// fields of a script object whose 8-byte header is at S-8; the character object's field 72 points at S-8. Found by a
// background scan (finder + pointer check) after the start and after every load; checked every second.
constexpr int kHigh = 2;
constexpr uint32_t kFatLevelStat = 0x9C0E774Cu;  // the fitness script's fat level report (0..3)
struct LiveRec { volatile uintptr_t S = 0; uint64_t header = 0; };
LiveRec g_rec[2];
bool g_convert[2] = {false, false};   // a Max -> High step staged by the mod (saves from before 0.5)
double g_findAt = 4.0;                // when to look next (g_now)
volatile LONG g_findBusy = 0, g_findDone = 0, g_findStop = 0;
HANDLE g_findThread = nullptr;
struct FindOut { uintptr_t S[2]; uint64_t header[2]; size_t hits; DWORD ms; bool byHint; } g_findOut;
// The script heap a record was last found in is looked through first (kept in state.ini): a fraction of a second against
// many for the whole process, which is only searched when that finds nothing.
uintptr_t g_findHint = 0;  // (declared extern above)
constexpr uintptr_t kNear = 256u << 20;
int g_findWho = -1;                   // whose record is wanted: the played character's
int g_findFails = 0;

int ownerWho(uint32_t ch) { return ch == 0xB3634B85u ? LUCIA : ch == 0x25350E5Cu ? JASON : -1; }
bool recRead(uintptr_t S, uint32_t* f, int n, uint64_t* header) {
    __try {
        for (int i = 0; i < n; ++i) f[i] = reinterpret_cast<const volatile uint32_t*>(S)[i];
        if (header) *header = *reinterpret_cast<const volatile uint64_t*>(S - 8);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
bool recPut(uintptr_t a, uint32_t v) {
    __try {
        *reinterpret_cast<volatile uint32_t*>(a) = v;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
// The record of w as it should look (body id not checked: the nightly update sets the level before the id).
bool recOk(int w, uint32_t* f) {
    const uintptr_t S = g_rec[w].S;
    uint64_t h = 0;
    if (!S || !recRead(S, f, 6, &h)) return false;
    const uint32_t pend = f[3];
    return h == g_rec[w].header && f[0] == charHashOf(w) && f[2] <= 3 && f[5] <= 4 && f[1] <= 20 &&
           (pend == 0 || pend == 1 || pend == 0xFFFFFFFFu);
}

// The scans go in pieces: a memory region can be gigabytes, and an unload has to wait for this thread (a scan that only
// looked at g_findStop between regions outlived the 10 s wait, and the module was unloaded under it).
constexpr size_t kPiece = 8u << 20;
void findIn(uintptr_t lo, uintptr_t hi, FindOut& out) {
    std::vector<FitHit> hits, buf(256);
    uintptr_t a = lo;
    MEMORY_BASIC_INFORMATION mi{};
    while (!g_findStop && a < hi && VirtualQuery(reinterpret_cast<void*>(a), &mi, sizeof mi) && hits.size() < 64) {
        const uintptr_t end = uintptr_t(mi.BaseAddress) + mi.RegionSize, base = std::max(uintptr_t(mi.BaseAddress), lo), size = std::min(end, hi) - base;
        if (mi.State == MEM_COMMIT && (mi.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE)) && !(mi.Protect & (PAGE_GUARD | PAGE_NOCACHE | PAGE_WRITECOMBINE))) {
            constexpr size_t kOver = 64 * 4;  // a record across two pieces: found in the first (it looks 28 fields ahead, 2 back)
            for (size_t o = 0; o < size && !g_findStop; o += kPiece) {
                const size_t from = o ? o - 8 : 0, to = std::min(size, o + kPiece + kOver);
                const size_t got = scanFit(reinterpret_cast<const uint32_t*>(base + from), (to - from) / 4, buf.data(), buf.size());
                for (size_t i = 0; i < got; ++i) {
                    bool dup = buf[i].stride != 4;
                    for (size_t j = hits.size(); j-- > 0 && !dup;) dup = hits[j].a == buf[i].a;
                    if (!dup) hits.push_back(buf[i]);
                }
            }
        }
        if (end <= a) break;
        a = end;
    }
    out.hits = hits.size();
    std::vector<uintptr_t> tv;
    for (auto& h : hits) tv.push_back(h.a - 4 - 8);  // S-8: where the character object's field 72 points
    a = lo;
    while (!g_findStop && !tv.empty() && a < hi && VirtualQuery(reinterpret_cast<void*>(a), &mi, sizeof mi)) {
        const uintptr_t end = uintptr_t(mi.BaseAddress) + mi.RegionSize, base = std::max(uintptr_t(mi.BaseAddress), lo), size = std::min(end, hi) - base;
        if (mi.State == MEM_COMMIT && (mi.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE)) && !(mi.Protect & (PAGE_GUARD | PAGE_NOCACHE | PAGE_WRITECOMBINE))) {
            for (size_t o = 0; o < size && !g_findStop; o += kPiece) {
            uintptr_t at[64];
            size_t ti[64];
            const size_t got = scanPtrs(reinterpret_cast<const uint64_t*>(base + o), std::min(kPiece, size - o) / 8, tv.data(), tv.size(), at, ti, 64);
            for (size_t j = 0; j < got; ++j) {
                const FitHit& h = hits[ti[j]];
                uint32_t c1 = 0, c2 = 0;
                peek(at[j] - 68, &c1, 4);
                peek(at[j] - 76, &c2, 4);
                if (c1 != h.who && c2 != h.who) continue;
                const int w = h.who == kJasonHash ? JASON : LUCIA;
                out.S[w] = h.a - 4;
                peek(out.S[w] - 8, &out.header[w], 8);
            }
            }
        }
        if (end <= a) break;
        a = end;
    }
}
DWORD findWork() {
    const DWORD t0 = GetTickCount();
    const int who = g_findWho;
    const uintptr_t hint = g_findHint & ~uintptr_t(0xFFFF);
    FindOut out{};
    if (hint > kNear) findIn(hint - kNear, hint + kNear, out), out.byHint = true;
    if (!g_findStop && (who < 0 || !out.S[who])) {
        out = FindOut{};
        findIn(0x10000, UINTPTR_MAX, out);
    }
    out.ms = GetTickCount() - t0;
    if (!g_findStop) {
        g_findOut = out;
        InterlockedExchange(&g_findDone, 1);
    }
    InterlockedExchange(&g_findBusy, 0);
    return 0;
}
// The thread begins in a few bytes of their own page (never freed), not in this module: an unload can come between its
// making and its first instruction, and it can't be waited for then (it waits for the loader's lock, which the unload
// holds) nor be killed (it may hold locks of the system's own: a process hung on that in a test). state: 1 made, 2 running
// our code, 0 out of it, 3 called off before it began. The bytes: if state goes 1 -> 2, call fn.
struct Launch { volatile LONG state; LONG pad; void* fn; uint8_t code[48]; };
Launch* g_launch = nullptr;
void __fastcall findRun(void*) {
    Launch* l = g_launch;
    findWork();
    InterlockedExchange(&l->state, 0);
}
bool findRunning() { return g_launch && (g_launch->state == 1 || g_launch->state == 2); }
__declspec(noinline) void findLaunch() {
    if (!g_launch) {
        auto* l = static_cast<Launch*>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!l) return;
        l->fn = reinterpret_cast<void*>(&findRun);
        // sub rsp,28h; mov r10,l; mov eax,1; mov edx,2; lock cmpxchg [r10],edx; jne out; xor ecx,ecx; call [r10+8];
        // out: xor eax,eax; add rsp,28h; ret
        const uint8_t a[] = {0x48, 0x83, 0xEC, 0x28, 0x49, 0xBA}, b[] = {0xB8, 1, 0, 0, 0, 0xBA, 2, 0, 0, 0, 0xF0, 0x41, 0x0F, 0xB1, 0x12, 0x75, 0x06, 0x31, 0xC9,
                             0x41, 0xFF, 0x52, 0x08, 0x31, 0xC0, 0x48, 0x83, 0xC4, 0x28, 0xC3};
        memcpy(l->code, a, sizeof a), memcpy(l->code + sizeof a, &l, 8), memcpy(l->code + sizeof a + 8, b, sizeof b);
        FlushInstructionCache(GetCurrentProcess(), l, sizeof *l);
        g_launch = l;
    }
    InterlockedExchange(&g_findBusy, 1);
    InterlockedExchange(&g_launch->state, 1);
    g_findThread = CreateThread(nullptr, 0, reinterpret_cast<LPTHREAD_START_ROUTINE>(reinterpret_cast<uintptr_t>(g_launch->code)), nullptr, 0, nullptr);
    if (!g_findThread) InterlockedExchange(&g_launch->state, 0), InterlockedExchange(&g_findBusy, 0);
}
void liveInvalidate(double delay) {
    g_rec[0].S = g_rec[1].S = 0;
    g_convert[0] = g_convert[1] = false;
    g_findFails = 0;
    g_findAt = g_now + delay;
}
void liveStartFind() {
    if (g_findBusy || findRunning()) return;
    const int now = CLOCK::VI_GET_CLOCK_EPOCH_SECONDS();  // the record's time must be near the game clock
    if (now < 1000000000) return;
    g_fitTimeLo = uint32_t(now) - 60u * 86400u;
    g_fitTimeHi = uint32_t(now) + 86400u;
    g_fitWant = -1;
    if (g_findThread) CloseHandle(g_findThread), g_findThread = nullptr;
    findLaunch();
}
void liveStopFind() {
    InterlockedExchange(&g_findStop, 1);
    if (g_launch) {
        if (InterlockedCompareExchange(&g_launch->state, 3, 1) == 1) g_launch = nullptr;  // it hasn't begun and won't: the page is left to it
        for (int i = 0; g_launch && i < 5000 && g_launch->state == 2; ++i) Sleep(1);
        if (g_launch && g_launch->state == 2) pinModule("the record search didn't stop");
        Sleep(20);  // its last instructions here
    }
    if (g_findThread) CloseHandle(g_findThread), g_findThread = nullptr;
    g_findBusy = g_findDone = 0;
    InterlockedExchange(&g_findStop, 0);  // switched on again, it looks again
}

#include "skinmask.inc"  // (0.73.30) Tools > Test Skin Masks (0.73.33: from the game's garment table, and her own copies; 0.73.34: flagged ids; 0.73.36: kept garments; 0.73.37: her look object)

// The nightly report (the script's thread, inside its update): value = the level the script just set (S+8 after
// S+8 += S+12). Returns the level to report; the script reads S+8 again for the body, so a level put back holds.
struct HoldEv { int who, delta, from, to; bool conv, burnt; };
HoldEv g_holdRing[16];
volatile LONG g_holdHead = 0;
LONG g_holdTail = 0;
struct QuietEv { int who, pend; };  // (0.67.0) a nightly step quieted, logged from the tick
QuietEv g_quietRing[8];
volatile LONG g_quietHead = 0;
LONG g_quietTail = 0;
int32_t holdReport(uint32_t ch, int32_t value) {
    if (!g_enabled) return value;
    const int w = ownerWho(ch);
    if (w < 0) return value;
    uint32_t f[6];
    if (!recOk(w, f) || int32_t(f[2]) != value) return value;
    const int pend = int32_t(f[3]);
    if (pend != 1 && pend != -1) return value;  // not the nightly step (a load, a menu): as it is
    const int prev = value - pend, extra = g_st[w].extra;
    HoldEv e{w, 0, prev, value, false, false};
    bool hold = false;
    if (g_hold || (life::weighs() && !(pend == -1 && prev == kVanillaMax))) {  // (Hold This Size: every step)
        if (!recPut(g_rec[w].S + 8, uint32_t(prev))) return value;
        // (0.67.0) and the step itself taken back, so what the script does next with it (the Fitness app's notice of a
        // gain or a loss) sees none: with the scale on, the mod's own nightly notice says what the body did
        recPut(g_rec[w].S + 12, 0);
        const LONG at = InterlockedIncrement(&g_quietHead) - 1;
        g_quietRing[uint32_t(at) % 8] = {w, pend};
        return prev;  // the level stays: the scale has the say
    }
    const bool burnt = pend == 1 && life::burnCancels(w);  // Lifestyle: the day's activity burned tonight's gain off
    if (burnt) {
        hold = true, e.burnt = true;  // the level put back, no stage added
    } else if (pend == 1 && prev == kHigh) {
        hold = true;  // High -> Max: one stage up instead, the game stays at High
        e.delta = kHigh + extra < kStages - 1 ? 1 : 0;
    } else if (pend == -1 && prev == kVanillaMax) {
        e.conv = g_convert[w];  // Max -> High: through (a step the mod staged keeps the stage)
        g_convert[w] = false;
    } else if (pend == -1 && extra > 0) {
        hold = true;  // a loss takes an added stage first
        e.delta = -1;
    }
    if (hold) {
        if (!recPut(g_rec[w].S + 8, uint32_t(prev))) return value;
        e.to = prev;
        value = prev;
    }
    if (hold || e.conv) {  // (a burnt gain: told and the burn used up by the tick)
        const LONG at = InterlockedIncrement(&g_holdHead) - 1;
        if (at - g_holdTail < 16) g_holdRing[uint32_t(at) % 16] = e;
    }
    return value;
}

// Every tick: results of the background scan, the records checked, the level read, old saves at Max converted.
void liveTick(int who) {
    while (g_quietTail < g_quietHead) {
        const QuietEv q = g_quietRing[uint32_t(g_quietTail++) % 8];
        logf("%s: the game's nightly %s held and its step taken back (the scale has the say)", whoName(q.who), q.pend > 0 ? "gain" : "loss");
    }
    while (g_holdTail < g_holdHead) {
        const HoldEv e = g_holdRing[uint32_t(g_holdTail++) % 16];
        State& st = g_st[e.who];
        if (e.burnt) {
            life::burnUsed(e.who);
            logf("%s: tonight's gain (%s -> %s) burned off by the day's activity: held at %s", whoName(e.who), kVanillaName[e.from],
                 kVanillaName[std::min(3, e.from + 1)], kVanillaName[e.to]);
            newsf(news::TOAST, "Living Large: %s's activity burned off tonight's weight gain", whoName(e.who));
        } else if (e.conv) {
            ++st.extra;
            logf("%s: Max -> High staged by the mod: extra %d (stage kept)", whoName(e.who), st.extra);
        } else {
            st.extra += e.delta;
            logf("%s: the game went %s -> %s at night: held at %s, extra %+d -> %d", whoName(e.who), kVanillaName[e.from],
                 kVanillaName[e.from + (e.delta >= 0 ? 1 : -1)], kVanillaName[e.to], e.delta, st.extra);
        }
        st.vanilla = e.to;
        g_dirty = true;
    }
    if (g_findDone) {
        InterlockedExchange(&g_findDone, 0);
        const FindOut& o = g_findOut;
        for (int w = 0; w < 2; ++w)
            if (o.S[w]) g_rec[w].S = o.S[w], g_rec[w].header = o.header[w];
        logf("fitness records: Lucia %s, Jason %s (%zu candidates, %.1f s, %s)", o.S[LUCIA] ? "found" : "not found",
             o.S[JASON] ? "found" : "not found", o.hits, o.ms / 1000.0, o.byHint ? "where it was last time" : "all memory searched");
        const int w = g_findWho;
        if (w >= 0 && g_rec[w].S) {
            if (g_findHint != g_rec[w].S) g_findHint = g_rec[w].S, g_dirty = true;
            g_findFails = 0;
        } else {  // not there (yet): less and less often
            static const double kAgain[] = {30, 60, 120, 300, 600};
            g_findAt = g_now + kAgain[std::min(g_findFails++, 4)];
        }
    }
    if (who < 0) return;
    static double checkAt = 0;
    if (g_now < checkAt) return;
    checkAt = g_now + 1.0;
    bool missing = false;
    for (int w = 0; w < 2; ++w) {
        uint32_t f[6];
        if (!g_rec[w].S) { missing = missing || w == who; continue; }
        if (!recOk(w, f)) {
            logf("%s: fitness record gone (a load?): looking again", whoName(w));
            g_rec[w].S = 0;
            if (w == who) missing = true, g_findFails = 0;
            continue;
        }
        State& st = g_st[w];
        const int lv = levelOf(f);
        if (st.muscle != int(f[5])) {
            logf("%s: muscle level %d (was %d here)", whoName(w), int(f[5]), st.muscle);
            st.muscle = int(f[5]), g_dirty = true;
        }
        if (f[3] != 0 && !g_convert[w] && f[1] < 16 && recPut(g_rec[w].S + 12, 0) && recPut(g_rec[w].S + 8, uint32_t(lv)) && recPut(g_rec[w].S + 4, f[5] * 4 + uint32_t(lv)))
            logf("%s: a step left waiting in the save taken back (level %s)", whoName(w), kVanillaName[lv]), f[3] = 0, f[2] = uint32_t(lv);
        if (st.vanilla != lv) {
            logf("%s: the game's fat level is %s (was %s here)", whoName(w), kVanillaName[lv], st.vanilla < 0 ? "?" : kVanillaName[st.vanilla]);
            st.vanilla = lv;
            g_dirty = true;
        }
        // a save from before 0.5 at Max: one step down staged for the night, its level kept as an added stage
        if (g_enabled && f[2] == uint32_t(kVanillaMax) && f[3] == 0 && !g_convert[w] && recPut(g_rec[w].S + 12, 0xFFFFFFFFu)) {
            g_convert[w] = true;
            logf("%s: at the game's Max: a step down to High is staged for the next night (the stage stays)", whoName(w));
        }
    }
    // One search per load or change of character; the other one's record is found when it is played.
    if (missing && who != g_findWho) g_findFails = 0, g_findAt = std::min(g_findAt, g_now + 4.0);
    if (missing && !g_findBusy && !findRunning() && g_now >= g_findAt) {
        g_findWho = who;
        g_findAt = g_now + 60.0;
        liveStartFind();
    }
}
void txtLive(void*, char* o, uint32_t n) {
    std::string t;
    for (int w : {LUCIA, JASON}) {
        uint32_t f[6];
        t += whoName(w);
        if (g_rec[w].S && recOk(w, f)) {
            const int p = int32_t(f[3]);
            t += std::string(": ") + kVanillaName[levelOf(f)] + (p > 0 ? " (+1 tonight)" : p < 0 ? " (-1 tonight)" : "");
        } else {
            t += g_findBusy ? ": looking" : ": not found";
        }
        if (w == LUCIA) t += ", ";
    }
    snprintf(o, n, "%s", t.c_str());
}

// ---- the fitness script's level report ---------------------------------------------------------------------------
// STATS::_STAT_HUMAN_ATTRIBUTE_CHANGED(owner, attribute, value): its handler calls game+0447CC90, a 5-byte jump to
// game+03336210 followed by int3 padding (1.0.2.1). The thunk is pointed at hookAttr, which calls 03336210 itself with
// the same arguments (the level possibly put back, see holdReport).
constexpr uint32_t kAttrThunk = 0x0447CC90, kAttrTarget = 0x03336210;
struct AttrRec { uint32_t ch; int32_t value; };
AttrRec g_attrRing[64];
volatile LONG g_attrHead = 0;
LONG g_attrTail = 0;
uint8_t g_attrOrig[16];
volatile LONG g_inAttr = 0, g_inSet = 0;
void __fastcall hookAttr(uint32_t ch, uint32_t attr, int32_t value, uint64_t r9) {
    InHook in(g_inAttr);
    if (attr == kFatLevelStat) {
        value = holdReport(ch, value);
        const LONG at = InterlockedIncrement(&g_attrHead) - 1;
        if (at - g_attrTail < 64) g_attrRing[uint32_t(at) % 64] = {ch, value};
    }
    reinterpret_cast<void(__fastcall*)(uint32_t, uint32_t, int32_t, uint64_t)>(g_base + kAttrTarget)(ch, attr, value, r9);
}
bool patchQuiet(uint8_t* at, const uint8_t* bytes, size_t n);
bool hookAttrThunk() {
    if (g_attrHooked) return true;
    uint8_t* t = reinterpret_cast<uint8_t*>(g_base + kAttrThunk);
    uint8_t cur[16];
    if (!peek(uintptr_t(t), cur, 16)) return false;
    int32_t rel = 0;  // E9 rel32 to 03336210, then 11 bytes of int3
    memcpy(&rel, cur + 1, 4);
    if (cur[0] != 0xE9 || uintptr_t(t + 5 + rel) != g_base + kAttrTarget) return false;
    for (int i = 5; i < 16; ++i) if (cur[i] != 0xCC) return false;
    memcpy(g_attrOrig, cur, 16);
    uint8_t patch[16] = {0xFF, 0x25, 0, 0, 0, 0};  // jmp [hookAttr]
    const uintptr_t to = reinterpret_cast<uintptr_t>(&hookAttr);
    memcpy(patch + 6, &to, 8);
    patch[14] = patch[15] = 0xCC;
    for (int tries = 0; tries < 5; ++tries)
        if (patchQuiet(t, patch, 16)) return g_attrHooked = true;
    return false;
}
void unhookAttrThunk() {
    if (!g_attrHooked) return;
    for (int tries = 0; tries < 200; ++tries)
        if (patchQuiet(reinterpret_cast<uint8_t*>(g_base + kAttrThunk), g_attrOrig, 16)) { g_attrHooked = false; break; }
    if (g_attrHooked || !waitOut(g_inAttr)) pinModule("the level report hook is still in use");
}
// The level each report gives (already put back where held): the game's own level of that character.
void drainAttr() {
    const LONG head = g_attrHead;
    while (g_attrTail < head) {
        if (head - g_attrTail > 64) { g_attrTail = head - 64; continue; }
        const AttrRec r = g_attrRing[uint32_t(g_attrTail++) % 64];
        const int owner = ownerWho(r.ch);
        if (owner < 0 || r.value < 0 || r.value > kVanillaMax) continue;
        State& st = g_st[owner];
        if (st.vanilla == r.value) continue;
        logf("%s: the game reports fat level %s (was %s here)", whoName(owner), kVanillaName[r.value], st.vanilla < 0 ? "?" : kVanillaName[st.vanilla]);
        st.vanilla = r.value;
        g_dirty = true;
    }
}

// ---- the pause menu's "Jason & Lucia" page ----
// Its two are peds of the game's pool like any other, with the two's own models, made when the menu opens and given the
// game's plain bodies. The tick (the game's scripts) stands still then, so they are found and shaped on the threads posing
// skeletons, which go on. Nothing of the game is called from there: plain reads and the values' floats.
std::atomic<ULONGLONG> g_tickMs{0};  // when the tick last ran
std::atomic<bool> g_menuBusy{false};
std::atomic<int> g_menuSeen{0};      // for the log
std::vector<Hold> g_menuPeds;        // only with g_menuBusy taken, or by the tick
uintptr_t entityQuiet(uint32_t id) {  // what kEntityFromId does, by reading alone
    const uintptr_t p = g_base + 0x4D9FA6C + 98695492 + size_t((id >> 17) & 31) * 568;
    uint32_t n = 0;
    uint8_t slot = 0xFF;
    uintptr_t index = 0, cols = 0, at = 0, size = 0, out = 0;
    uint16_t ix = 0xFFFF;
    if (!rd(p + 20, n) || !n || !rd(p + 56, slot)) return 0;
    if (slot == 0xFF || !rd(p + 32, index) || !rd(index + 2 * (size_t(n) * (id & 0x1FFFF) + slot), ix) || ix == 0xFFFF) return 0;
    if (!rd(p + 48, cols) || !rd(cols + size_t(slot) * 16, at) || !rd(cols + size_t(slot) * 16 + 8, size)) return 0;
    return rd(size_t(ix) * size + at + 48, out) ? out : 0;
}
uintptr_t storeFrom(uintptr_t ent) {
    uint8_t t3 = 0, t1 = 0, t2 = 0;
    if (!ent || !rd(g_base + kType3, t3) || !rd(g_base + kType1, t1) || !rd(g_base + kType2, t2)) return 0;
    const uintptr_t x = component(ent, t3);
    uintptr_t obj = 0, c = 0, s = 0;
    if (!x || !rd(x + 8, obj) || !obj) return 0;
    const uintptr_t a = component(obj, t1);
    uint8_t i = 0xFF;
    if (!a || !rd(a + 0x18, c) || !c || !rd(c + 0xC0 + t2, i) || i == 0xFF || !rd(c + 0x10 + size_t(i) * 8, s)) return 0;
    return s;
}
uintptr_t storeQuiet(uintptr_t ped) {
    uint32_t ecs = 0;
    return ped && rd(ped + kEcsOff, ecs) && ecs ? storeFrom(entityQuiet(ecs)) : 0;
}
bool poke(uintptr_t a, float v) {
    __try {
        *reinterpret_cast<volatile float*>(a) = v;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
// Values straight into the store, where they differ.
void putDofs(Hold& h, const Vec& want) {
    uintptr_t list = 0, frame = 0;
    uint32_t n = 0;
    if (!rd(h.store + 0x20, list) || !rd(h.store + 0x50, n) || n == 0 || n > 50000 || !rd(h.store + 0x68, frame) || !frame) return;
    for (uint32_t k = 0; k < n; ++k) {
        uint32_t id = 0, ty = 0;
        uint16_t slot = 0;
        if (!rd(list + k * 12, id) || !rd(list + k * 12 + 4, ty) || !rd(list + k * 12 + 0xA, slot)) return;
        if (ty != kBodyDof || h.letGo.count(id)) continue;
        auto w = want.find(id);
        float now = 0;
        if (w == want.end() || !rd(frame + size_t(slot) * 4, now) || !std::isfinite(now)) continue;
        if (std::fabs(now - w->second) <= 1e-4f || poke(frame + size_t(slot) * 4, w->second)) h.written[id] = w->second;
    }
}
bool tickStale() { return GetTickCount64() - g_tickMs.load() > 500; }
void menuWork() {
    static std::vector<std::pair<uintptr_t, uintptr_t>> last;  // ped and store, the pass before
    uintptr_t vt = 0, pool = 0, arr = 0;
    uint32_t stride = 0;
    if (!g_main.ped || !rd(g_base + kPedPoolRva, pool) || !rd(pool, arr) || !rd(pool + 8, stride) || stride < 0x100 || stride > 0x10000) return;
    if (!rd(g_main.ped, vt) || vt < g_base || vt >= g_base + kImageSize) return;
    auto held = [](uintptr_t ped) {
        if (ped == g_main.ped) return true;
        for (auto* l : {&g_twins, &g_others})
            for (auto& t : *l)
                if (t.ped == ped) return true;
        return false;
    };
    std::vector<std::pair<uintptr_t, uintptr_t>> now;
    const int places = poolPlaces(arr, stride);
    for (int i = 0; i < places; ++i) {
        const uintptr_t ped = poolObject(arr, stride, i);
        uintptr_t v = 0;
        if (!rd(ped, v)) break;
        const uintptr_t m = v == vt ? modelRecord(ped) : 0;
        const int w = !m ? -1 : m == g_model[JASON] ? JASON : m == g_model[LUCIA] ? LUCIA : -1;
        if (w < 0 || held(ped)) continue;
        const uintptr_t store = storeQuiet(ped);
        if (!store) continue;
        now.push_back({ped, store});
        if (std::find(last.begin(), last.end(), now.back()) == last.end()) continue;  // there for a moment at least
        Vec body;
        if (!readDofs(store, body) || body.size() < 20) continue;
        Hold* h = nullptr;
        for (auto& t : g_menuPeds)
            if (t.ped == ped) h = &t;
        if (!h || h->store != store) {
            if (!h) g_menuPeds.push_back(Hold{}), h = &g_menuPeds.back(), g_menuSeen.fetch_add(1);
            *h = Hold{};
            h->ped = ped, h->model = m, h->store = store;
        }
        syncOwn(*h, body);
        const int stage = bodyStage(w);
        if (stage > kVanillaMax) putDofs(*h, targets(w, stage, h->own));
    }
    last.swap(now);
}
void menuTick() {  // from the posing threads, every pose
    if (!tickStale() || !g_enabled || g_gameState <= 0 || g_fault) return;
    static std::atomic<ULONGLONG> next{0};
    const ULONGLONG t = GetTickCount64();
    if (t < next.load(std::memory_order_relaxed) || g_menuBusy.exchange(true)) return;
    next.store(t + 100);
    if (tickStale()) menuWork();  // (looked at again now that the tick would wait)
    g_menuBusy.store(false);
}
void menuTickOver() {  // the tick runs again: it takes over, and waits for a pass under way
    g_tickMs.store(GetTickCount64());
    for (int i = 0; i < 200 && g_menuBusy.load(); ++i) Sleep(1);
    if (!g_menuBusy.load() && !g_menuPeds.empty()) g_menuPeds.clear();
    static int said = 0;
    if (const int n = g_menuSeen.load(); n != said) logf("pause menu: %d of its characters shaped", n - said), said = n;
}

// The page's weight. The story script (069) has it as fixed pounds per body type (Lucia 120 to 155, 134 at fat High; Jason 200 to 237)
// and has the game make a text of it: label F180DAF4 with the number as its one argument, by the native at
// game+37589B0 (its arguments: {context, label, values}; values: +8 how many, the first at +0x28: an
// object {its type, whose +0x1C is 8000000B for a whole number; +8 the number}). The label's text is "~1ew~": a weight, in the units set.
// The number is changed on the way in; which of the two it is of is told by the number.
constexpr uint32_t kMakeText = 0x037589B0, kWeightLabel = 0xF180DAF4;
const uint8_t kSigText[18] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE, 0x78, 0x44, 0x48, 0x8D};
constexpr size_t kTextPatch = 14;  // whole instructions, none tied to their place (the flags the next one reads stay)
uint8_t* g_textTramp = nullptr;
bool g_textHooked = false;
volatile LONG g_inText = 0;
struct WeightSeen { int from, to; uint32_t raw[16]; };
WeightSeen g_weightSeen[8];
volatile LONG g_weightN = 0, g_weightReady = 0;
// Asked for on a thread of the game's, so it has numbers of its own: weight = a * the game's + b, made when the bodies change.
std::atomic<float> g_weightA[2][kStages], g_weightB[2][kStages];
void publishWeights() {
    for (int w = 0; w < 2; ++w)
        for (int st = 0; st < kStages; ++st) {
            const float to = g_body[w].s.weight, t = to > 0 ? partOf(st) : 0.f;  // (none given: the game's)
            g_weightA[w][st] = 1.f - t, g_weightB[w][st] = to * t;
        }
}
float stageWeight(int who, int stage, float game) { return stage < 0 ? game : g_weightA[who][stage] * game + g_weightB[who][stage]; }
std::atomic<float> g_kgShown[2];  // the scale's, 0: none
int ourWeight(int lb) {
    if (!g_enabled || lb < 100 || lb > 290) return lb;
    const int w = lb < 165 ? LUCIA : JASON;
    if (const float kg = g_kgShown[w].load(std::memory_order_relaxed); kg > 0) return int(std::lround(kg / 0.45359f));
    return int(std::lround(stageWeight(w, stageOf(w), float(lb))));
}
void noteWeight(uintptr_t values, int from, int to) {
    static int last[2] = {-1, -1};
    if (from == last[0] && to == last[1]) return;
    last[0] = from, last[1] = to;
    const LONG i = InterlockedIncrement(&g_weightN) - 1;
    if (i >= 8) return;
    g_weightSeen[i].from = from, g_weightSeen[i].to = to;
    peek(values, g_weightSeen[i].raw, sizeof g_weightSeen[i].raw);
    InterlockedIncrement(&g_weightReady);
}
// Where the number lies, with ours in it, and the game's own for afterwards; 0: not the weight, or nothing to change.
std::atomic<int> g_pageWho{-1};  // whose page is being built, from its weight row to its Body Fat row
uintptr_t weightArg(uintptr_t ctx, int32_t& own) {
    uintptr_t args = 0, values = 0, box = 0, type = 0;
    uint32_t label = 0, n = 0, kind = 0;
    if (!rd(ctx, args) || !rd(args + 8, label) || label != kWeightLabel || !rd(args + 0x10, values) || !rd(values + 8, n)) return 0;
    if (n != 1 || !rd(values + 0x28, box) || !rd(box, type) || !rd(type + 0x1C, kind) || kind != 0x8000000Bu || !rd(box + 8, own)) {
        noteWeight(values, -1, int(kind));
        return 0;
    }
    const int v = ourWeight(own);
    g_pageWho.store(own < 100 || own > 290 ? -1 : own < 165 ? LUCIA : JASON);
    noteWeight(values, own, v);
    return v != own && recPut(box + 8, uint32_t(v)) ? box + 8 : 0;
}
void __fastcall hookText(uintptr_t ctx) {
    InHook in(g_inText);
    int32_t own = 0;
    const uintptr_t at = weightArg(ctx, own);
    reinterpret_cast<void(__fastcall*)(uintptr_t)>(g_textTramp)(ctx);
    if (at) recPut(at, uint32_t(own));
}
bool patchQuiet(uint8_t* at, const uint8_t* bytes, size_t n);
bool hookMakeText() {
    if (g_textHooked) return true;
    uint8_t* tgt = reinterpret_cast<uint8_t*>(g_base + kMakeText);
    if (!sigOk(kMakeText, kSigText, sizeof kSigText)) return false;
    if (!g_textTramp) {
        g_textTramp = static_cast<uint8_t*>(VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!g_textTramp) return false;
        memcpy(g_textTramp, kSigText, kTextPatch);
        const uint8_t jmp[6] = {0xFF, 0x25, 0, 0, 0, 0};
        memcpy(g_textTramp + kTextPatch, jmp, 6);
        const uintptr_t back = uintptr_t(tgt + kTextPatch);
        memcpy(g_textTramp + kTextPatch + 6, &back, 8);
        FlushInstructionCache(GetCurrentProcess(), g_textTramp, 64);
    }
    uint8_t patch[kTextPatch] = {0xFF, 0x25, 0, 0, 0, 0};
    const uintptr_t to = reinterpret_cast<uintptr_t>(&hookText);
    memcpy(patch + 6, &to, 8);
    for (int i = 0; i < 5 && !g_textHooked; ++i) g_textHooked = patchQuiet(tgt, patch, kTextPatch);
    return g_textHooked;
}
void unhookMakeText() {
    if (!g_textHooked) return;
    for (int i = 0; i < 200 && g_textHooked; ++i) g_textHooked = !patchQuiet(reinterpret_cast<uint8_t*>(g_base + kMakeText), kSigText, kTextPatch);
    if (g_textHooked || !waitOut(g_inText)) pinModule("the text hook is still in use");  // (the trampoline is never freed)
}
void drainWeights() {
    static int said = 0;
    for (; said < std::min(8, int(g_weightReady)); ++said) {
        const WeightSeen& w = g_weightSeen[said];
        logf("the page's weight: %d lb shown as %d (values %X %X %X %X | %X %X %X %X | %X %X %X %X)", w.from, w.to, w.raw[0], w.raw[1], w.raw[2], w.raw[3], w.raw[4], w.raw[5], w.raw[6], w.raw[7], w.raw[8], w.raw[9], w.raw[10], w.raw[11]);
    }
}

// ---- the setter hook: body values replaced as the game writes them --------------------------
// The game's setter (0x04F95310) starts with 16 bytes of whole, position-independent instructions (eight pushes and a
// sub rsp): they are replaced by a jump to our hook, which swaps in our values and goes on through a trampoline that runs
// those 16 bytes, then jumps back. Written with every other thread suspended and none inside those bytes.
struct SetRec { uintptr_t store, ret; uint32_t id; float v; bool sub; };

// What the hook puts in place of the game's own values: per store (the played character, its twins and the other character), the stage's
// value for each control. Two copies; the tick fills the one not in use, then switches.
struct SubTable { uintptr_t store; uint32_t n; uint32_t id[64]; float v[64]; };
constexpr int kSubStores = 16;
SubTable g_sub[2][kSubStores];
volatile LONG g_subCur = 0;
constexpr uint32_t kLookBuilderRet = 0x01184325;  // where the game's look builder calls the setter from (1.0.2.1)
constexpr uint32_t kLookResetRet = 0x03998155;    // where it first sets every control to 0, just before (1.0.2.1)
constexpr uint32_t kSetRing = 8192;
SetRec g_ring[kSetRing];
volatile LONG g_ringHead = 0;
LONG g_ringTail = 0;
volatile LONG g_ringLost = 0;
uint8_t* g_tramp = nullptr;
bool g_setHooked = false;
uint8_t g_setOrig[16];

void __fastcall hookSet(uintptr_t store, uint64_t id, float v, uint64_t r9) {
    InHook in(g_inSet);
    float out = v;
    if (!t_ours && kindOf(uint32_t(id)) >= 0) {
        bool sub = false;
        const SubTable* tb = g_sub[g_subCur & 1];
        for (int k = 0; k < kSubStores && !sub; ++k) {
            if (tb[k].store != store) continue;
            for (uint32_t i = 0; i < tb[k].n; ++i)
                if (tb[k].id[i] == uint32_t(id)) { out = tb[k].v[i], sub = true; break; }
            break;
        }
        const LONG at = InterlockedIncrement(&g_ringHead) - 1;
        if (at - g_ringTail < LONG(kSetRing)) {
            SetRec& r = g_ring[uint32_t(at) % kSetRing];
            r.store = store, r.id = uint32_t(id), r.v = v, r.sub = sub;
            r.ret = reinterpret_cast<uintptr_t>(_ReturnAddress());
        } else {
            InterlockedIncrement(&g_ringLost);
        }
    }
    reinterpret_cast<void(__fastcall*)(uintptr_t, uint64_t, float, uint64_t)>(g_tramp)(store, id, out, r9);
}

// Writes `bytes` over `at` with every other thread of the process suspended and none of them inside it.
bool patchQuiet(uint8_t* at, const uint8_t* bytes, size_t n) {
    std::vector<HANDLE> threads;
    const DWORD self = GetCurrentThreadId(), pid = GetCurrentProcessId();
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    THREADENTRY32 te{sizeof te};
    std::vector<DWORD> ids;
    ids.reserve(512);
    for (BOOL ok = Thread32First(snap, &te); ok; ok = Thread32Next(snap, &te))
        if (te.th32OwnerProcessID == pid && te.th32ThreadID != self) ids.push_back(te.th32ThreadID);
    CloseHandle(snap);
    threads.reserve(ids.size());  // nothing may be allocated below: a suspended thread can hold the heap's lock
    bool clear = true;
    for (DWORD id : ids) {
        HANDLE h = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT, FALSE, id);
        if (!h) continue;
        if (SuspendThread(h) == DWORD(-1)) { CloseHandle(h); continue; }
        threads.push_back(h);
        CONTEXT ctx{};
        ctx.ContextFlags = CONTEXT_CONTROL;
        if (GetThreadContext(h, &ctx) && ctx.Rip >= uintptr_t(at) && ctx.Rip < uintptr_t(at) + n) clear = false;
    }
    bool done = false;
    if (clear) {
        DWORD old = 0;
        if (VirtualProtect(at, n, PAGE_EXECUTE_READWRITE, &old)) {
            memcpy(at, bytes, n);
            FlushInstructionCache(GetCurrentProcess(), at, n);
            VirtualProtect(at, n, old, &old);
            done = true;
        }
    }
    for (HANDLE h : threads) ResumeThread(h), CloseHandle(h);
    return done;
}
bool hookSetter() {
    if (g_setHooked) return true;
    uint8_t* tgt = reinterpret_cast<uint8_t*>(g_base + kSetParam);
    if (!sigOk(kSetParam, kSigSet, sizeof kSigSet)) return false;
    if (!g_tramp) {
        g_tramp = static_cast<uint8_t*>(VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!g_tramp) return false;
        memcpy(g_tramp, tgt, 16);
        const uint8_t jmp[6] = {0xFF, 0x25, 0, 0, 0, 0};
        memcpy(g_tramp + 16, jmp, 6);
        const uintptr_t back = uintptr_t(tgt + 16);
        memcpy(g_tramp + 22, &back, 8);
        FlushInstructionCache(GetCurrentProcess(), g_tramp, 64);
    }
    memcpy(g_setOrig, tgt, 16);
    uint8_t patch[16] = {0xFF, 0x25, 0, 0, 0, 0};
    const uintptr_t to = reinterpret_cast<uintptr_t>(&hookSet);
    memcpy(patch + 6, &to, 8);
    patch[14] = patch[15] = 0x90;
    g_setTarget = g_tramp;  // our own calls skip the hook
    for (int tries = 0; tries < 5; ++tries)
        if (patchQuiet(tgt, patch, 16)) {
            g_setHooked = true;
            return true;
        }
    g_setTarget = nullptr;
    return false;
}
void unhookSetter() {
    if (!g_setHooked) return;
    for (int tries = 0; tries < 200; ++tries)
        if (patchQuiet(reinterpret_cast<uint8_t*>(g_base + kSetParam), g_setOrig, 16)) {
            g_setHooked = false;
            break;
        }
    // (the trampoline is never freed: a thread may still be on its way out through it)
    if (g_setHooked || !waitOut(g_inSet)) pinModule("the body setter hook is still in use");
}

bool g_otherBuild = false;  // the look builder dressed a body we don't hold (a new twin?)
// Returns true when the game's own value of a control on the played character changed (values the hook replaced
// never reach the store, so they are taken from here).
bool drainSetLog() {
    const LONG head = g_ringHead;
    bool mainChanged = false;
    while (g_ringTail < head) {
        if (head - g_ringTail > LONG(kSetRing)) { g_ringTail = head - kSetRing; continue; }
        const SetRec r = g_ring[uint32_t(g_ringTail) % kSetRing];
        ++g_ringTail;
        Hold* h = r.store == g_main.store && r.store ? &g_main : nullptr;
        for (auto& t : g_twins) if (!h && t.store && t.store == r.store) h = &t;
        for (auto& t : g_others) if (!h && t.store && t.store == r.store) h = &t;
        // only the look builder writes the game's own preset; other writers (the blend between two bodies, the reset to
        // 0) start from what is on the body, i.e. from our values
        if (h && r.sub && r.ret == g_base + kLookBuilderRet) {
            auto o = h->own.find(r.id);
            if (o == h->own.end() || std::fabs(o->second - r.v) > 1e-5f) {
                h->own[r.id] = r.v;
                if (h == &g_main) mainChanged = true;
            }
        }
        // a muscle the preset hasn't got is only reset: that 0 is the game's own value. Taken from the body after a load, ours was
        // on it already and was added twice.
        if (h && r.sub && r.ret == g_base + kLookResetRet && kindOf(r.id) == K_MUSCLE) {
            auto o = h->own.find(r.id);
            if (o == h->own.end() || std::fabs(o->second - r.v) > 1e-5f) {
                h->own[r.id] = r.v;
                if (h == &g_main) mainChanged = true;
            }
        }
        if (!h && r.ret == g_base + kLookBuilderRet) {
            g_otherBuild = true;
            if (r.store && g_builtStores.size() < 64 && std::find(g_builtStores.begin(), g_builtStores.end(), r.store) == g_builtStores.end()) g_builtStores.push_back(r.store);
        }
    }
    g_ringLost = 0;
    return mainChanged;
}

// The hook's table for the next calls: the played character's and each twin's held values.
void publishSubs(bool clear) {
    const LONG next = (g_subCur + 1) & 1;
    SubTable* tb = g_sub[next];
    int k = 0;
    auto put = [&](const Hold& h) {
        if (k >= kSubStores || !h.store || h.written.empty()) return;
        SubTable& t = tb[k++];
        t.store = h.store;
        t.n = 0;
        for (auto& w : h.written) {
            if (t.n >= 64) break;
            if (h.letGo.count(w.first)) continue;
            t.id[t.n] = w.first, t.v[t.n] = w.second, ++t.n;
        }
    };
    if (!clear) {
        put(g_main);
        for (auto& t : g_twins) put(t);
        for (auto& t : g_others) put(t);
    }
    for (int i = k; i < kSubStores; ++i) tb[i].store = 0, tb[i].n = 0;
    InterlockedExchange(&g_subCur, next);
}

// ============================================================================================
//  Fitness app names: the game's fat level labels show the stage
// ============================================================================================
// The fitness settings' fat level list (list 0) names each level by a text label hash, two per level (1.0.2.1, the
// same for Lucia and Jason). A loaded text table holds a 16-byte entry per label, {vtable, words}, read each time the
// label is shown. Found with the game's own lookup under its text lock, an entry is pointed at our words (kept in
// memory that is never freed) and given back the game's on exit; about once a second it is pointed again (the game
// reloads tables). Method and patterns from VISE (core/src/text_labels.cpp, profiles/1.0.2.1.json, MIT, letilav0).
struct TextEntry { const void* const* vtable; const char* words; };
struct TextApi {
    void* lockObj = nullptr;
    void (*lock)(void*) = nullptr;
    void (*unlock)(void*) = nullptr;
    TextEntry* (*find)(uint64_t*, uint32_t, bool, void*) = nullptr;
    const void* getWords = nullptr;
    int state = 0;  // 0 not set up, 1 ok (our own entries), 2 ok (ViceHook's labels), -1 not usable
} g_txt;
// (0.73.80) ViceHook 0.33.0 puts a hook of its own on the game's text lookup (for textLabelSet, its pause rows and radio names),
// so the lookup's first bytes are its jump and our check of them refused it: the Fitness app and the pause row showed the
// game's words again. With a ViceHook that has textLabelSet, the labels go through it (it owns that lookup now); our own
// entries only with one that hasn't.
using LabelSetFn = BOOL (*)(uint32_t, const char*);
using LabelClearFn = void (*)(uint32_t);
using LabelGetFn = int (*)(uint32_t, char*, int);
LabelSetFn g_labelSet = nullptr;
LabelClearFn g_labelClear = nullptr;
LabelGetFn g_labelGet = nullptr;
bool g_fitLabelOurs = false;   // our text is set on kFitLabel through ViceHook
std::string g_fitLabelText;    // what was set
constexpr size_t kLabelMax = 511;
// The Fitness app's body line: "~b~~1~~b~~n~Muscle - ~2~~n~Body Fat - ~3~" (English), ~3~ filled with the fat level's
// word (a label shared with the muscle levels). Our words: the game's own text with its last ~3~ replaced by the
// stage name, one copy per stage, built again if the game's text changes (another language).
constexpr uint32_t kFitLabel = 0x2F2D47F5u;
constexpr size_t kWordsEach = 256;
char* g_words = nullptr;              // kStages texts of kWordsEach bytes; never freed (the game may hold a pointer)
const char* g_fitOrig = nullptr;      // the game's words
char g_fitSeen[kWordsEach] = "";      // a copy of them
bool g_namesOn = true;

// A byte pattern ("48 8B ?? ..") in the game's committed code; 0 when not found or found twice.
size_t findBytes(const uint8_t* p, size_t n, const uint8_t* pat, const uint8_t* mask, size_t m, size_t* second) {
    size_t hit = SIZE_MAX;
    __try {
        for (size_t i = 0; i + m <= n; ++i) {
            if (p[i] != pat[0]) continue;
            size_t k = 1;
            while (k < m && (!mask[k] || p[i + k] == pat[k])) ++k;
            if (k < m) continue;
            if (hit == SIZE_MAX) hit = i;
            else { *second = i; break; }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return hit;
}
uintptr_t scanGame(const char* text) {
    uint8_t pat[96], mask[96];
    size_t m = 0;
    for (const char* c = text; *c && m < sizeof pat;) {
        if (*c == ' ') { ++c; continue; }
        if (c[0] == '?') { pat[m] = 0, mask[m++] = 0; c += 2; continue; }
        pat[m] = uint8_t(strtoul(std::string(c, 2).c_str(), nullptr, 16)), mask[m++] = 1;
        c += 2;
    }
    uintptr_t found = 0;
    int count = 0;
    uintptr_t a = g_base;
    MEMORY_BASIC_INFORMATION mi{};
    while (a < g_base + kImageSize && VirtualQuery(reinterpret_cast<void*>(a), &mi, sizeof mi)) {
        const uintptr_t base = uintptr_t(mi.BaseAddress), size = mi.RegionSize;
        if (mi.State == MEM_COMMIT && (mi.Protect & (PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE))) {
            size_t second = SIZE_MAX;
            const size_t at = findBytes(reinterpret_cast<const uint8_t*>(base), size, pat, mask, m, &second);
            if (at != SIZE_MAX) found = base + at, ++count;
            if (second != SIZE_MAX) ++count;
        }
        a = base + size;
    }
    return count == 1 ? found : 0;
}
uintptr_t rel32At(uintptr_t at) {
    int32_t d = 0;
    return peek(at, &d, 4) ? at + 4 + d : 0;
}
bool bytesAre(uintptr_t at, const char* text) {
    uint8_t pat[64], mask[64];
    size_t m = 0;
    for (const char* c = text; *c && m < sizeof pat;) {
        if (*c == ' ') { ++c; continue; }
        if (c[0] == '?') { pat[m] = 0, mask[m++] = 0; c += 2; continue; }
        pat[m] = uint8_t(strtoul(std::string(c, 2).c_str(), nullptr, 16)), mask[m++] = 1;
        c += 2;
    }
    uint8_t cur[64];
    if (!at || !peek(at, cur, m)) return false;
    for (size_t i = 0; i < m; ++i) if (mask[i] && cur[i] != pat[i]) return false;
    return true;
}
bool textSetup() {
    if (g_txt.state) return g_txt.state > 0;
    g_txt.state = -1;
    if (const HMODULE vh = GetModuleHandleW(L"ViceHook.dll")) {
        g_labelSet = reinterpret_cast<LabelSetFn>(GetProcAddress(vh, "textLabelSet"));
        g_labelClear = reinterpret_cast<LabelClearFn>(GetProcAddress(vh, "textLabelClear"));
        g_labelGet = reinterpret_cast<LabelGetFn>(GetProcAddress(vh, "textLabelGet"));
        if (g_labelSet && g_labelClear && g_labelGet) {
            g_txt.state = 2;
            logf("Fitness app names: through ViceHook's text labels (textLabelSet)");
            return true;
        }
    }
    if (g_namesMissing == kNamesTry) return false;  // searched before, not in this game: 0.14 s saved at every load
    const char* const kExists = "56 57 53 48 83 EC 30 48 8D 3D ?? ?? ?? ?? 89 CE 48 89 F9 E8 ?? ?? ?? ?? 48 B8 00 00 00 00 FF FF FF FF";
    const char* const kGet = "48 8B 41 08 C5 F8 57 C0 49 89 40 18 C4 C1 78 11 00 66 41 C7 40 10 00 00 48 83 79 08 00 0F 95 C0 C3";
    const bool known = g_namesAt && g_namesGet && g_namesAt < kImageSize && g_namesGet < kImageSize && bytesAre(g_base + g_namesAt, kExists) && bytesAre(g_base + g_namesGet, kGet);
    const uintptr_t exists = known ? g_base + g_namesAt : scanGame(kExists);
    const uintptr_t lockObj = exists ? rel32At(exists + 0x0A) : 0, lock = exists ? rel32At(exists + 0x14) : 0;
    const uintptr_t wordsOf = exists ? rel32At(exists + 0x30) : 0, unlock = exists ? rel32At(exists + 0x3E) : 0;
    const uintptr_t find = wordsOf ? rel32At(wordsOf + 0x0D) : 0;
    const uintptr_t getWords = known ? g_base + g_namesGet : scanGame(kGet);
    if (!exists || !getWords || !bytesAre(lock, "41 57 41 56 56 57 55 53 48 83 EC 28 8B 69 1C 48") ||
        !bytesAre(wordsOf, "?? ?? ?? ?? ?? ?? ?? 45 31 C9 31 F6 E8 ?? ?? ?? ??") || !bytesAre(unlock, "48 8B 01 FF 49 10 75 ?? 49 B8 00 00 00 00 FF FF") ||
        !bytesAre(find, "41 57 41 56 41 55 41 54 56 57 55 53 48 83 EC 78 C5 F9 7F 74 24 60")) {
        logf("Fitness app names: the game's text lookup wasn't found (text at game+%llX; looks up %d, lock %d, words %d, unlock %d, find %d): names stay the game's",
             (unsigned long long)(exists ? exists - g_base : 0), int(getWords != 0), int(bytesAre(lock, "41 57 41 56 56 57 55 53 48 83 EC 28 8B 69 1C 48")),
             int(bytesAre(wordsOf, "?? ?? ?? ?? ?? ?? ?? 45 31 C9 31 F6 E8 ?? ?? ?? ??")), int(bytesAre(unlock, "48 8B 01 FF 49 10 75 ?? 49 B8 00 00 00 00 FF FF")),
             int(bytesAre(find, "41 57 41 56 41 55 41 54 56 57 55 53 48 83 EC 78 C5 F9 7F 74 24 60")));
        g_namesMissing = kNamesTry, g_dirty = true;  // (Stage Names In Fitness App off and on: searched again)
        return false;
    }
    g_txt.lockObj = reinterpret_cast<void*>(lockObj);
    g_txt.lock = reinterpret_cast<void (*)(void*)>(lock);
    g_txt.unlock = reinterpret_cast<void (*)(void*)>(unlock);
    g_txt.find = reinterpret_cast<TextEntry* (*)(uint64_t*, uint32_t, bool, void*)>(find);
    g_txt.getWords = reinterpret_cast<const void*>(getWords);
    g_txt.state = 1;
    if (!known) g_namesAt = exists - g_base, g_namesGet = getWords - g_base, g_dirty = true;
    logf("Fitness app names: the game's text lookup found (text at game+%llX%s%s)", (unsigned long long)(exists - g_base), known ? ", where it was last time" : ", searched for", [&] { uint8_t b0 = 0; return peek(wordsOf, &b0, 1) && b0 == 0xE9; }() ? ", its words function hooked by the emulator" : "");
    return true;
}
// (0.63.0) Fitness App Details: the body line with more lines under it, which change as they play. Each new text goes into the next of
// kLive slots of one block that is never freed, so a text the game may still be reading is not written over for a long while.
constexpr int kLive = 256;
constexpr size_t kLiveEach = 768;  // (0.73.75: 512 before)
char* g_live = nullptr;
int g_liveAt = -1;
std::string g_liveText;
bool fitDetails(int who, char* o, size_t n);  // after lifestyle.inc
bool isOurWords(const char* w) { return (g_words && w >= g_words && w < g_words + kStages * kWordsEach) || (g_live && w >= g_live && w < g_live + kLive * kLiveEach); }

// With the lock held: the label's entry looked up now; its words copied to g_fitSeen, then pointed at `want` (null:
// the game's words). No C++ objects here (structured exception handling).
bool textWork(const char* want, bool* found) {
    __try {
        uint64_t sel = 0xFFFFFFFF00000000ull;  // any loaded table
        TextEntry* e = g_txt.find(&sel, kFitLabel, true, nullptr);
        if (!e || !e->vtable || e->vtable[1] != g_txt.getWords) return true;
        const char* cur = e->words;
        if (!cur) return true;
        *found = true;
        if (!isOurWords(cur)) {
            g_fitOrig = cur;  // the game's own (again, after a reload)
            size_t k = 0;
            while (k + 1 < kWordsEach && cur[k]) g_fitSeen[k] = cur[k], ++k;
            g_fitSeen[k] = 0;
        }
        const char* to = want ? want : g_fitOrig;
        if (to && cur != to) *reinterpret_cast<const char* volatile*>(&e->words) = to;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
bool textLocked(const char* want, bool* found) {
    bool locked = false, ok = true;
    __try {
        g_txt.lock(g_txt.lockObj);
        locked = true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ok = false;
    }
    if (locked) ok = textWork(want, found);
    if (locked) {
        __try {
            g_txt.unlock(g_txt.lockObj);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            ok = false;
        }
    }
    return ok;
}
// Our texts from the game's: false when it has no ~3~.
std::string g_wordsFrom;  // the game's text they were made from
bool buildWords() {
    if (g_wordsFrom == g_fitSeen && g_words) return true;
    const std::string t = g_fitSeen;
    const size_t at = t.rfind("~3~");
    if (at == std::string::npos) return false;
    // a new block each time (the game may be reading the old one)
    char* w = static_cast<char*>(VirtualAlloc(nullptr, kStages * kWordsEach, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!w) return false;
    for (int i = 0; i < kStages; ++i) snprintf(w + i * kWordsEach, kWordsEach, "%s%s%s", t.substr(0, at).c_str(), kStageName[i], t.substr(at + 3).c_str());
    g_words = w;
    g_wordsFrom = t;
    logf("Fitness app: body line \"%s\" shows the stage in place of ~3~", t.c_str());
    return true;
}
// (0.73.80) The same through ViceHook's labels: the game's own text read while ours isn't set, our text set when it changes
// (up to 511 bytes: lines from the end left out to fit), the game's back when off.
void labelsTick(const char* want) {
    if (!g_fitLabelOurs) {
        char cur[kWordsEach] = "";
        const int got = g_labelGet(kFitLabel, cur, int(sizeof cur));
        static int gotWas = -2;
        if ((got > 0) != (gotWas > 0)) gotWas = got, logAlways("Fitness app: the game's body line read through ViceHook: %d bytes", got);  // (0.73.86)
        if (got > 0 && strcmp(cur, g_fitSeen)) {
            snprintf(g_fitSeen, sizeof g_fitSeen, "%s", cur);
            if (!buildWords()) {
                logf("Fitness app: body line \"%s\" has no ~3~: left as it is", g_fitSeen);
                g_txt.state = -1;
                return;
            }
        }
    }
    if (!want) {
        if (g_fitLabelOurs) g_labelClear(kFitLabel), g_fitLabelOurs = false, g_fitLabelText.clear();
        return;
    }
    std::string t = want;
    while (t.size() > kLabelMax) {  // whole lines off the end
        const size_t cut = t.rfind("~n~", kLabelMax - 3);
        if (cut == std::string::npos || cut == 0) { t.resize(kLabelMax); break; }
        t.resize(cut);
    }
    if (g_fitLabelOurs && t == g_fitLabelText) return;
    if (g_labelSet(kFitLabel, t.c_str())) {
        g_fitLabelOurs = true, g_fitLabelText = t;
        static int told = 0;
        if (told++ < 3) logf("Fitness app: set through ViceHook (%zu bytes)", t.size());
    } else {
        static bool said = false;
        if (!said) said = true, logAlways("Fitness app names: ViceHook refused the label (its text labels off or full): the game's text stays");
    }
}
// Every second on the script thread: the played character's stage in the Fitness app; the game's words when off.
void namesTick(int who) {
    static double at = 0;
    if (g_now < at) return;
    at = g_now + 1.0;
    if (g_txt.state < 0 || !textSetup()) return;
    const bool on = g_namesOn && g_enabled && who >= 0 && stageOf(who) >= 0;
    bool found = false;
    const char* want = nullptr;
    if (on && g_words && g_wordsFrom == g_fitSeen) want = g_words + stageOf(who) * kWordsEach;
    {  // (0.73.86) why the Fitness app shows our text or not, each time that changes (the user: "the information is still not there")
        static std::string was;
        char why[200];
        snprintf(why, sizeof why, "on %d (names %d, enabled %d, who %d, stage %d), words %d, made from the game's %d, way %d, ours set %d", int(on), int(g_namesOn),
                 int(g_enabled), who, who >= 0 ? stageOf(who) : -9, int(g_words != nullptr), int(g_wordsFrom == g_fitSeen), g_txt.state, int(g_fitLabelOurs));
        if (was != why) was = why, logAlways("Fitness app: %s", why);
    }
    char more[560] = "";  // (0.73.75: 320 before; more lines)
    if (want && g_fitMore && fitDetails(who, more, sizeof more)) {
        if (!g_live) g_live = static_cast<char*>(VirtualAlloc(nullptr, kLive * kLiveEach, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        const std::string text = std::string(want) + more;
        if (g_live && text.size() < kLiveEach) {
            if (text != g_liveText || g_liveAt < 0) {
                g_liveAt = (g_liveAt + 1) % kLive, g_liveText = text;
                memcpy(g_live + g_liveAt * kLiveEach, text.c_str(), text.size() + 1);
                static int told = 0;
                if (told++ < 3) logf("Fitness app: details \"%s\"", text.c_str());
            }
            want = g_live + g_liveAt * kLiveEach;
        }
    }
    if (g_txt.state == 2) return labelsTick(want);
    if (!textLocked(want, &found)) {
        g_txt.state = -1;
        return logAlways("Fitness app names: a game call failed: the game's text stays");
    }
    // first sight of the game's text (or a new one): make our texts, set them next second
    if (found && g_fitSeen[0] && g_wordsFrom != g_fitSeen) {
        if (!buildWords()) {
            logf("Fitness app: body line \"%s\" has no ~3~: left as it is", g_fitSeen);
            g_txt.state = -1;
        } else if (on) {
            textLocked(g_words + stageOf(who) * kWordsEach, &found);  // at once: the app may read it only as it opens
        }
    }
}
void namesRestore() {
    if (g_txt.state == 2) {
        if (g_fitLabelOurs && g_labelClear) g_labelClear(kFitLabel);
        g_fitLabelOurs = false, g_fitLabelText.clear();
        return;
    }
    if (g_txt.state <= 0 || !g_fitOrig) return;
    bool found = false;
    textLocked(nullptr, &found);
}

// ---- the pause menu's Body Fat row: the stage's name ----
// After the weight, script 069 func_1e614b makes a row as an object {+0 its label, +0x10 the label of its word} and tells the
// game of each field by the native at game+44CC9A0 (its argument: the field's address). The word of Body Fat is one
// shared with Muscle ("High"), so it can't be reworded: the field gets a label of ours instead, one for each character.
// Labels can't be added, so two of the game's are borrowed: rare fishing messages ("This fish doesn't beat Cal's 9.6 kg
// cobia.." and "9.1 kg permit.."), given back when the scripts have run on for a few seconds after the page was built.
constexpr uint32_t kRowField = 0x044CC9A0, kBodyFatLabel = 0x453BA79D, kLent[2] = {0xFDBAFF06, 0x0EDC8CBE};
const uint8_t kSigRow[15] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE, 0x78, 0x28};
constexpr size_t kRowPatch = 13;  // up to the jump, which needs the flags: kept on the way back
uint8_t* g_rowTramp = nullptr;
bool g_rowHooked = false;
volatile LONG g_inRow = 0;
char* g_rowNames = nullptr;                 // the stages' names, 32 bytes each, in memory that is never freed
const char* g_lentWords[2] = {};            // the game's words of the borrowed labels
std::atomic<bool> g_lentOut[2];
std::atomic<int> g_rowsMade{0};
bool rowWordsWork(int w, const char* want) {  // with the text lock held
    __try {
        uint64_t sel = 0xFFFFFFFF00000000ull;
        TextEntry* e = g_txt.find(&sel, kLent[w], true, nullptr);
        if (!e || !e->vtable || e->vtable[1] != g_txt.getWords || !e->words) return false;
        const bool ours = g_rowNames && e->words >= g_rowNames && e->words < g_rowNames + kStages * 32;
        if (!ours) g_lentWords[w] = e->words;
        const char* to = want ? want : g_lentWords[w];
        if (!to) return false;
        *reinterpret_cast<const char* volatile*>(&e->words) = to;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
bool rowWords(int w, const char* want) {
    if (g_txt.state == 2) {
        if (!want) return g_labelClear(kLent[w]), true;
        return g_labelSet(kLent[w], want) != FALSE;
    }
    bool locked = false, ok = false;
    __try {
        g_txt.lock(g_txt.lockObj);
        locked = true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    if (!locked) return false;
    ok = rowWordsWork(w, want);
    __try {
        g_txt.unlock(g_txt.lockObj);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ok = false;
    }
    return ok;
}
void rowField(uintptr_t ctx) {
    uintptr_t args = 0, field = 0;
    uint32_t label = 0;
    if (g_pageWho.load() < 0 || !rd(ctx, args) || !rd(args, field) || !rd(field - 16, label) || label != kBodyFatLabel) return;
    const int w = g_pageWho.exchange(-1);
    const int stage = w >= 0 ? stageOf(w) : -1;
    if (!g_namesOn || !g_enabled || stage < 0 || stage >= kStages || g_txt.state <= 0 || !g_rowNames) return;
    if (!rowWords(w, g_rowNames + stage * 32)) return;
    g_lentOut[w] = true;
    recPut(field, kLent[w]);
    g_rowsMade.fetch_add(1);
}
void __fastcall hookRowField(uintptr_t ctx) {
    InHook in(g_inRow);
    rowField(ctx);
    reinterpret_cast<void(__fastcall*)(uintptr_t)>(g_rowTramp)(ctx);
}
bool hookRow() {
    if (g_rowHooked) return true;
    uint8_t* tgt = reinterpret_cast<uint8_t*>(g_base + kRowField);
    if (!sigOk(kRowField, kSigRow, sizeof kSigRow)) return false;
    if (!g_rowNames) {
        char* n = static_cast<char*>(VirtualAlloc(nullptr, kStages * 32, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        if (!n) return false;
        for (int i = 0; i < kStages; ++i) snprintf(n + i * 32, 32, "%s", kStageName[i]);
        g_rowNames = n;
    }
    if (!g_rowTramp) {
        g_rowTramp = static_cast<uint8_t*>(VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!g_rowTramp) return false;
        memcpy(g_rowTramp, kSigRow, kRowPatch);
        const uint8_t jmp[6] = {0xFF, 0x25, 0, 0, 0, 0};
        memcpy(g_rowTramp + kRowPatch, jmp, 6);
        const uintptr_t back = uintptr_t(tgt + kRowPatch);
        memcpy(g_rowTramp + kRowPatch + 6, &back, 8);
        FlushInstructionCache(GetCurrentProcess(), g_rowTramp, 64);
    }
    uint8_t patch[kRowPatch] = {0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xE0, 0x90};  // mov rax, hook; jmp rax
    const uintptr_t to = reinterpret_cast<uintptr_t>(&hookRowField);
    memcpy(patch + 2, &to, 8);
    for (int i = 0; i < 5 && !g_rowHooked; ++i) g_rowHooked = patchQuiet(tgt, patch, kRowPatch);
    return g_rowHooked;
}
void unhookRow() {
    if (g_rowHooked) {
        for (int i = 0; i < 200 && g_rowHooked; ++i) g_rowHooked = !patchQuiet(reinterpret_cast<uint8_t*>(g_base + kRowField), kSigRow, kRowPatch);
        if (g_rowHooked || !waitOut(g_inRow)) pinModule("the row hook is still in use");  // (the trampoline is never freed)
    }
    for (int w = 0; w < 2; ++w)
        if (g_lentOut[w].exchange(false)) rowWords(w, nullptr);
}
void rowTick() {  // the borrowed labels back, once the scripts have run on for a while after the page was built
    static int said = 0;
    static double since = -1;
    if (const int n = g_rowsMade.load(); n != said) {
        logf("pause menu: Body Fat shows the stage (%d rows so far)", n);
        said = n, since = g_now;
    }
    if (since < 0 || g_now - since < 5.0) return;
    since = -1;
    for (int w = 0; w < 2; ++w)
        if (g_lentOut[w].exchange(false)) rowWords(w, nullptr);
}

// ============================================================================================
//  Tick
// ============================================================================================
// ============================================================================================
//  Clothes: the body's shape on them a little larger, and the shoulder width
// ============================================================================================
// The shape moves bones: the body's skin hangs on the body's own (BM_*), clothes on bones of their own around it
// (GM_U01_C_Spine1_CF ..), each placed from a skeleton bone. Both get the shape from the same controls. The pose routine
// (game+4DA5740) puts every bone's place in from the frame, else its rest place, from the skeleton's part list
// (+0x14 count, +0x18 parts; a part: +0x28 bones of 0x50 bytes {rotation, place +0x10, name hash +0x1C, scale +0x20,
// name +0x30}, +0x6C their count). So place - rest place is what the shape does to a garment bone, and a garment's size adds
// its share of that once more: the same shape, times 1.00 to 1.10, on clothes only. What a garment hangs on the body's
// own bones (tight tops, some shorts) can't be told apart from the skin and stays as it is.
// Shoulder width (fit.shoulder_w) moves the upper arms out along the clavicle line: Kerosene's method (bodyshape.cpp
// 0.10.0, credits there), as are the hook and the skeleton's reading. Both only from Chubby 1 on.
namespace face { bool install(); void sendLike(uintptr_t object); }  // (0.73.41) for tight clothes' vertices (cfit::tight, tight.inc)
namespace cfit {
constexpr uint32_t kBoneIndex = 0x000746E0, kSkelUpdate = 0x04DA4DB0, kSkelPose = 0x04DA5740;
const uint8_t kSigBoneIndex[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x38};
const uint8_t kSigSkelUpdate[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x8B, 0x81, 0xD4, 0x01, 0x00, 0x00, 0x85, 0xC0, 0x7E, 0x4A};
const uint8_t kSigPose[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0x28, 0x01, 0x00, 0x00};
constexpr size_t kPatch = sizeof kSigPose;
constexpr uint64_t kMagic = 0x3154494653544757ull;  // "WGTSFIT1"
// Garment bones known by name (Kerosene's list), for a part whose names can't be read.
const char* const kKnownBones[] = {
    "gm_bra_c_spine4_c", "gm_bra_l_breast01_c", "gm_bra_l_breast02_c", "gm_bra_l_breast02_i", "gm_bra_l_breast02_o",
    "gm_bra_l_breast03_c", "gm_bra_l_breast03_i", "gm_bra_l_breast03_o", "gm_bra_l_breast04_c", "gm_bra_l_breast04_i",
    "gm_bra_l_strap01_c", "gm_bra_r_breast01_c", "gm_bra_r_breast02_c", "gm_bra_r_breast02_i", "gm_bra_r_breast02_o",
    "gm_bra_r_breast03_c", "gm_bra_r_breast03_i", "gm_bra_r_breast03_o", "gm_bra_r_breast04_c", "gm_bra_r_breast04_i",
    "gm_bra_r_strap01_c", "gm_l01_c_pelvis_cb", "gm_l01_c_pelvis_cf", "gm_l01_c_pelvis_cm", "gm_l01_c_pelvis_l",
    "gm_l01_c_pelvis_lb", "gm_l01_c_pelvis_lf", "gm_l01_c_pelvis_r", "gm_l01_c_pelvis_rb", "gm_l01_c_pelvis_rf",
    "gm_l01_c_spine0_cb", "gm_l01_c_spine0_cf", "gm_l01_c_spine0_l", "gm_l01_c_spine0_lb", "gm_l01_c_spine0_lf",
    "gm_l01_c_spine0_r", "gm_l01_c_spine0_rb", "gm_l01_c_spine0_rf", "gm_l01_c_spine1_cb", "gm_l01_c_spine1_cf",
    "gm_l01_c_spine1_l", "gm_l01_c_spine1_lb", "gm_l01_c_spine1_lf", "gm_l01_c_spine1_r", "gm_l01_c_spine1_rb",
    "gm_l01_c_spine1_rf", "gm_l01_l_knee_cb", "gm_l01_l_knee_cf", "gm_l01_l_knee_i", "gm_l01_l_knee_o",
    "gm_l01_l_thigh01_cb", "gm_l01_l_thigh01_cf", "gm_l01_l_thigh01_i", "gm_l01_l_thigh01_o", "gm_l01_l_thigh02_cb",
    "gm_l01_l_thigh02_cf", "gm_l01_l_thigh02_i", "gm_l01_l_thigh02_o", "gm_l01_l_thighbutt_cb", "gm_l01_r_knee_cb",
    "gm_l01_r_knee_cf", "gm_l01_r_knee_i", "gm_l01_r_knee_o", "gm_l01_r_thigh01_cb", "gm_l01_r_thigh01_cf",
    "gm_l01_r_thigh01_i", "gm_l01_r_thigh01_o", "gm_l01_r_thigh02_cb", "gm_l01_r_thigh02_cf", "gm_l01_r_thigh02_i",
    "gm_l01_r_thigh02_o", "gm_l01_r_thighbutt_cb", "gm_u01_c_neck1_cb", "gm_u01_c_neck1_cf", "gm_u01_c_neck1_lb",
    "gm_u01_c_neck1_lf", "gm_u01_c_neck1_rb", "gm_u01_c_neck1_rf", "gm_u01_c_pelvis_cb", "gm_u01_c_pelvis_cf",
    "gm_u01_c_pelvis_l", "gm_u01_c_pelvis_lb", "gm_u01_c_pelvis_lf", "gm_u01_c_pelvis_r", "gm_u01_c_pelvis_rb",
    "gm_u01_c_pelvis_rf", "gm_u01_c_spine0_cb", "gm_u01_c_spine0_cf", "gm_u01_c_spine0_l", "gm_u01_c_spine0_lb",
    "gm_u01_c_spine0_lf", "gm_u01_c_spine0_r", "gm_u01_c_spine0_rb", "gm_u01_c_spine0_rf", "gm_u01_c_spine1_cb",
    "gm_u01_c_spine1_cf", "gm_u01_c_spine1_l", "gm_u01_c_spine1_lb", "gm_u01_c_spine1_lf", "gm_u01_c_spine1_r",
    "gm_u01_c_spine1_rb", "gm_u01_c_spine1_rf", "gm_u01_c_spine3_cb", "gm_u01_c_spine3_cf", "gm_u01_c_spine3_l",
    "gm_u01_c_spine3_lb", "gm_u01_c_spine3_lf", "gm_u01_c_spine3_r", "gm_u01_c_spine3_rb", "gm_u01_c_spine3_rf",
    "gm_u01_c_spine4_cb", "gm_u01_c_spine4_cf", "gm_u01_c_spine4_lb", "gm_u01_c_spine4_lf", "gm_u01_c_spine4_rb",
    "gm_u01_c_spine4_rf", "gm_u01_c_spine5_cb", "gm_u01_c_spine5_cf", "gm_u01_c_spine5_lb", "gm_u01_c_spine5_lf",
    "gm_u01_c_spine5_rb", "gm_u01_c_spine5_rf", "gm_u01_c_thigh01_cb", "gm_u01_c_thigh01_cf", "gm_u01_c_trap",
    "gm_u01_l_armpit", "gm_u01_l_delt_b", "gm_u01_l_delt_f", "gm_u01_l_delt_o", "gm_u01_l_thigh01_cb",
    "gm_u01_l_thigh01_cf", "gm_u01_l_thigh01_o", "gm_u01_l_trap", "gm_u01_r_armpit", "gm_u01_r_delt_b",
    "gm_u01_r_delt_f", "gm_u01_r_delt_o", "gm_u01_r_thigh01_cb", "gm_u01_r_thigh01_cf", "gm_u01_r_thigh01_o",
    "gm_u01_r_trap",
};

// ---- the hook: a stub in its own page, never freed (an Insert reload finds it again through the environment) ----
struct Hook {
    uint64_t magic, target;
    void* volatile cb;          // void (*)(uintptr_t skeleton), or null
    volatile LONG busy;         // threads inside the callback
    uint32_t installed;
    uint64_t tramp;             // address of trampCode (for the stub's indirect call)
    RUNTIME_FUNCTION rf;
    uint8_t unwind[12];
    uint8_t stub[0x60];
    uint8_t trampCode[0x40];
};
constexpr const char* kEnv = "WEIGHTSTAGES_POSE_HOOK";
Hook* g_hook = nullptr;
std::string g_why;              // why the fit can't run ("" when it can or wasn't tried)
int g_tries = 0;
double g_retryAt = 0;
std::atomic<bool> g_fault{false};

bool readable(uintptr_t a, size_t n) {
    if (a < 0x10000 || !n) return false;
    MEMORY_BASIC_INFORMATION mi{};
    if (!VirtualQuery(reinterpret_cast<const void*>(a), &mi, sizeof mi) || mi.State != MEM_COMMIT || (mi.Protect & (PAGE_GUARD | PAGE_NOACCESS)))
        return false;
    return a + n <= reinterpret_cast<uintptr_t>(mi.BaseAddress) + mi.RegionSize;
}
bool inImage(uintptr_t a) { return a >= g_base && a < g_base + kImageSize; }
void emit(uint8_t*& p, std::initializer_list<uint8_t> b) { for (uint8_t x : b) *p++ = x; }
void rel32(uint8_t*& p, const volatile void* target) {
    const int32_t r = int32_t(reinterpret_cast<intptr_t>(const_cast<void*>(target)) - reinterpret_cast<intptr_t>(p + 4));
    memcpy(p, &r, 4);
    p += 4;
}
// push rbx; push rsi; sub rsp,28h; mov rbx,rcx; call [tramp] (the routine's first bytes, then on into it); mov rsi,rax;
// lock inc [busy]; mov rax,[cb]; if rax: mov rcx,rbx; call rax; lock dec [busy]; mov rax,rsi; return.
void build(Hook* h, uintptr_t target, size_t patch = kPatch) {
    memset(h, 0, sizeof *h);
    h->magic = kMagic;
    h->target = target;
    uint8_t* t = h->trampCode;
    memcpy(t, reinterpret_cast<const void*>(target), patch);
    t += patch;
    emit(t, {0xFF, 0x25, 0, 0, 0, 0});
    const uint64_t back = target + patch;
    memcpy(t, &back, 8);
    h->tramp = reinterpret_cast<uint64_t>(h->trampCode);
    uint8_t* p = h->stub;
    emit(p, {0x53, 0x56, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x89, 0xCB, 0xFF, 0x15});
    rel32(p, &h->tramp);
    emit(p, {0x48, 0x89, 0xC6, 0xF0, 0xFF, 0x05});
    rel32(p, &h->busy);
    emit(p, {0x48, 0x8B, 0x05});
    rel32(p, &h->cb);
    emit(p, {0x48, 0x85, 0xC0, 0x74, 0x05, 0x48, 0x89, 0xD9, 0xFF, 0xD0, 0xF0, 0xFF, 0x0D});
    rel32(p, &h->busy);
    emit(p, {0x48, 0x89, 0xF0, 0x48, 0x83, 0xC4, 0x28, 0x5E, 0x5B, 0xC3});
    const uint8_t uw[12] = {0x01, 0x06, 0x03, 0x00, 0x06, 0x42, 0x02, 0x60, 0x01, 0x30, 0x00, 0x00};  // push rbx, push rsi, sub 28h
    memcpy(h->unwind, uw, sizeof uw);
    const auto base = reinterpret_cast<uintptr_t>(h);
    h->rf.BeginAddress = DWORD(reinterpret_cast<uintptr_t>(h->stub) - base);
    h->rf.EndAddress = DWORD(reinterpret_cast<uintptr_t>(p) - base);
    h->rf.UnwindData = DWORD(reinterpret_cast<uintptr_t>(h->unwind) - base);
}
void jumpBytes(const Hook* h, uint8_t* out, size_t patch = kPatch) {
    memset(out, 0x90, patch);
    out[0] = 0xFF, out[1] = 0x25;  // jmp [rip+0]: displacement 0, the address right after
    out[2] = out[3] = out[4] = out[5] = 0;
    const uint64_t to = reinterpret_cast<uint64_t>(h->stub);
    memcpy(out + 6, &to, 8);
}
Hook* findHook() {
    char v[40] = {};
    if (!GetEnvironmentVariableA(kEnv, v, sizeof v)) return nullptr;
    const auto a = uintptr_t(_strtoui64(v, nullptr, 16));
    uint64_t m[2] = {};
    if (!readable(a, sizeof(Hook)) || !peek(a, m, sizeof m) || m[0] != kMagic || m[1] != g_base + kSkelPose) return nullptr;
    return reinterpret_cast<Hook*>(a);
}
void poseCb(uintptr_t skel);
void installCopies();
// "" when the hook is in place (or now put there), else why not.
std::string install() {
    if (!sigOk(kBoneIndex, kSigBoneIndex, sizeof kSigBoneIndex) || !sigOk(kSkelUpdate, kSigSkelUpdate, sizeof kSigSkelUpdate))
        return "the game's skeleton routines aren't where 1.0.2.1 has them";
    const uintptr_t target = g_base + kSkelPose;
    if (!g_hook) g_hook = findHook();
    uint8_t jmp[kPatch];
    if (g_hook && g_hook->installed) {
        uint8_t now[kPatch] = {};
        jumpBytes(g_hook, jmp);
        if (!peek(target, now, kPatch) || memcmp(now, jmp, kPatch) != 0) return "the game's pose routine was changed by something else";
    } else {
        if (!sigOk(kSkelPose, kSigPose, kPatch)) return "the game's pose routine is hooked by another mod (Kerosene's face/fit/bounce?)";
        if (!g_hook) {
            auto* h = static_cast<Hook*>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
            if (!h) return "no memory for the stub";
            build(h, target);
            FlushInstructionCache(GetCurrentProcess(), h, 0x1000);
            RtlAddFunctionTable(&h->rf, 1, reinterpret_cast<DWORD64>(h));
            char v[40];
            snprintf(v, sizeof v, "%llx", static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(h)));
            SetEnvironmentVariableA(kEnv, v);
            g_hook = h;
        }
        jumpBytes(g_hook, jmp);
        bool ok = false;
        for (int i = 0; i < 20 && !ok; ++i) ok = patchQuiet(reinterpret_cast<uint8_t*>(target), jmp, kPatch);
        if (!ok) return "a game thread stayed inside the pose routine";
        g_hook->installed = 1;
        logf("clothes: pose hook in place (stub %p)", static_cast<void*>(g_hook->stub));
    }
    InterlockedExchangePointer(&g_hook->cb, reinterpret_cast<void*>(&poseCb));
    installCopies();
    return "";
}
// ---- the pose's copies: the pose job (which frame, map and owner a skeleton has) and the job that copies frames ------
// Simulated cloth (the loose part of sleeves, hems) works from copies of the frame, not from the skeleton: with the arms
// moved only in the pose, a shirt's lower sleeves stayed where they were. Sites and layouts from Kerosene (bodyshape.cpp,
// standing height): pose job +28 frame, +30 skeleton, +38 map, +40 owner; copy job +28 to, +30 from, +40 plain copy, +50
// floats' bytes, +58 owner. A copy gets the arms' new place where it holds exactly their rest places.
struct Site { const char* env; uint32_t rva; size_t n; uint8_t sig[16]; Hook* h; };
Site g_poseJob = {"WEIGHTSTAGES_POSEJOB_HOOK", 0x048AB3F0, 15, {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0x41, 0x40}, nullptr};
Site g_copyJob = {"WEIGHTSTAGES_COPYJOB_HOOK", 0x048ADB00, 16, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x38}, nullptr};
void poseJobCb(uintptr_t job);
void copyJobCb(uintptr_t job);
std::string g_copyWhy;  // why the copies can't be had ("" when they can)
bool g_copyTried = false;
std::string installSite(Site& s, void (*cb)(uintptr_t)) {
    const uintptr_t target = g_base + s.rva;
    uint8_t jmp[24], now[24] = {};
    if (!s.h) {  // from before an Insert reload
        char v[40] = {};
        uint64_t m[2] = {};
        if (GetEnvironmentVariableA(s.env, v, sizeof v)) {
            const auto a = uintptr_t(_strtoui64(v, nullptr, 16));
            if (readable(a, sizeof(Hook)) && peek(a, m, sizeof m) && m[0] == kMagic && m[1] == target) s.h = reinterpret_cast<Hook*>(a);
        }
    }
    if (!peek(target, now, s.n)) return "unreadable";
    if (s.h && s.h->installed) {
        jumpBytes(s.h, jmp, s.n);
        if (memcmp(now, jmp, s.n) != 0) return "changed by something else";
    } else {
        if (memcmp(now, s.sig, s.n) != 0) return "not where 1.0.2.1 has it, or hooked by another mod";
        if (!s.h) {
            auto* h = static_cast<Hook*>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
            if (!h) return "no memory for the stub";
            build(h, target, s.n);
            FlushInstructionCache(GetCurrentProcess(), h, 0x1000);
            RtlAddFunctionTable(&h->rf, 1, reinterpret_cast<DWORD64>(h));
            char v[40];
            snprintf(v, sizeof v, "%llx", static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(h)));
            SetEnvironmentVariableA(s.env, v);
            s.h = h;
        }
        jumpBytes(s.h, jmp, s.n);
        bool ok = false;
        for (int i = 0; i < 20 && !ok; ++i) ok = patchQuiet(reinterpret_cast<uint8_t*>(target), jmp, s.n);
        if (!ok) return "a game thread stayed inside it";
        s.h->installed = 1;
    }
    InterlockedExchangePointer(&s.h->cb, reinterpret_cast<void*>(cb));
    return "";
}
void installCopies() {
    if (g_copyTried) return;
    g_copyTried = true;
    g_copyWhy = installSite(g_poseJob, &poseJobCb);
    if (g_copyWhy.empty()) g_copyWhy = installSite(g_copyJob, &copyJobCb);
    logf("clothes: the pose's copies %s%s", g_copyWhy.empty() ? "hooked (loose sleeves)" : "can't be had: ", g_copyWhy.c_str());
}
void detachSite(Site& s) {
    if (!s.h) return;
    InterlockedExchangePointer(&s.h->cb, nullptr);
    if (!waitOut(s.h->busy)) pinModule("a pose's copy is still being worked on");
}

void detach() {
    detachSite(g_copyJob);
    detachSite(g_poseJob);
    g_copyTried = false;
    if (!g_hook) return;
    InterlockedExchangePointer(&g_hook->cb, nullptr);
    if (!waitOut(g_hook->busy)) pinModule("a pose is still being worked on");
}

// ---- the skeleton (Kerosene's reading): +0 pose buffer (48 bytes a slot: rotation, translation, scale; n locals,
// then the root and the object-space ones, then the bone -> slot table), +0x1D0 rig bones, +0x1D4 all, +0x1D8 slots ----
struct Skel { uintptr_t obj = 0, buf = 0; int n = 0; uint32_t count = 0, parts = 0; uint64_t sig = 0; };
uint64_t partsSig(const uint64_t* part, uint32_t n) {
    uint64_t h = 1469598103934665603ull ^ n;
    for (uint32_t i = 0; i < n; ++i) h = (h ^ part[i]) * 1099511628211ull;
    return h;
}
uintptr_t guardedGetter(uintptr_t fn, uintptr_t ctx) {
    __try {
        return reinterpret_cast<uintptr_t (*)(uintptr_t)>(fn)(ctx);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}
bool openSkel(uintptr_t ped, Skel& s) {
    s = {};
    uintptr_t vt = 0, fn = 0;
    if (!ped || !rd(ped, vt) || !inImage(vt) || !rd(vt + 0xA8, fn) || !inImage(fn)) return false;
    const uintptr_t obj = guardedGetter(fn, ped);
    int32_t n = 0;
    uint32_t p = 0, n0 = 0;
    if (obj < 0x10000 || !rd(obj, s.buf) || !rd(obj + 0x14, p) || !rd(obj + 0x1D0, n0) || !rd(obj + 0x1D4, s.count) || !rd(obj + 0x1D8, n)) return false;
    if (n <= 0 || n > 2048 || s.count == 0 || s.count > 4096 || p == 0 || p > 48 || n0 > s.count) return false;
    s.n = n;
    if (!there(s.buf, size_t(2 * n + 1) * 48 + size_t(s.count) * 4)) return false;
    uint64_t part[48] = {};
    if (!peek(obj + 0x18, part, p * 8)) return false;
    s.parts = p, s.sig = partsSig(part, p);
    s.obj = obj;
    return true;
}
uint32_t joaat(const char* s) {
    uint32_t h = 0;
    for (; *s; ++s) {
        char c = *s;
        if (c >= 'A' && c <= 'Z') c = char(c + 32);
        h += uint8_t(c);
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    h += h << 15;
    return h;
}
int boneIndex(uintptr_t skel, const char* name) {
    int ix = -1;
    __try {
        if (!reinterpret_cast<bool (*)(uintptr_t, uint32_t, int*)>(g_base + kBoneIndex)(skel, joaat(name), &ix)) ix = -1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ix = -1;
    }
    return ix;
}

// ---- sets: bound on the tick, read by the threads posing skeletons; three rotate, rebound at most every 100 ms ----
void rotate(const float* q, const float* v, float* o) {  // v turned by the rotation q (x, y, z, w)
    const float tx = 2 * (q[1] * v[2] - q[2] * v[1]), ty = 2 * (q[2] * v[0] - q[0] * v[2]), tz = 2 * (q[0] * v[1] - q[1] * v[0]);
    o[0] = v[0] + q[3] * tx + q[1] * tz - q[2] * ty, o[1] = v[1] + q[3] * ty + q[2] * tx - q[0] * tz, o[2] = v[2] + q[3] * tz + q[0] * ty - q[1] * tx;
}
// d: a bone's 12 floats in the pose (rotation 0-3, place 4-6, scale 8-10). b: the game's own, l: what we wrote last.
struct Keep {
    float b[3] = {}, l[3] = {};
    bool seen = false;
    bool take(const float* d) {  // the game's value, unless it's still ours; true: a new one
        if (seen && d[0] == l[0] && d[1] == l[1] && d[2] == l[2]) return false;
        b[0] = d[0], b[1] = d[1], b[2] = d[2];
        return true;
    }
    void put(float* d, const float* v) { memcpy(d, v, 12), memcpy(l, v, 12), seen = true; }
};
struct Ent { bool arm = false, skin = false; float grow = 0, most = 0.1f;
    float follow = 0; int parent = -1, clav = -1, bone = -1;  // the share of the shoulder width it follows; its parent, the clavicle and itself (bones: their
                                                              // slots change whenever the game goes between its full and its light skeleton)
    float side = 0; int fore = -1;  // an upper arm: 1 left, -1 right; its forearm
    float t0[3] = {}, s0[3] = {}; Keep t, s; };
constexpr int kEnts = 1024;
constexpr int kSkels = 8;  // the played ped, its twins and the other character
// ---- belly physics: two damped springs per skeleton (upper and lower belly) after the method of Kerosene's bounce. The game has
// springs on the breasts and the butt only; the belly's bones just breathe. A bone of the belly takes a share of the
// springs' swing, mix: how much of it from the lower one.
struct Swing {
    float more[2] = {};  // how much further out each arm goes off a wide side (Press::elbow; for the copies of a frame, 0.47.0)
    uintptr_t skel = 0;
    float way[shape::kNW] = {}, bway[shape::kBNW] = {}; double wayAt = 0;
    float skinOut[kRings][kRingPoints] = {}; bool skinSeen = false;  // (0.71.9) how far the skin of the rings has come out, for Clothes Cover Belly  // the rounder hip: how far each bone goes
    int64_t last = 0;
    float dt = 0;
    bool on[2] = {};
    float x[2][3] = {}, v[2][3] = {}, off[2][3] = {};
    int64_t hipLast = 0;
    float hip[2] = {-90.f, -90.f};  // how far out each upper arm has to be to clear its hip, degrees (left, right), evened out
    // breasts and butt (0.30.0): four springs, left and right breast, left and right butt
    int64_t bLast = 0;
    float bDt = 0;
    bool bOn[8] = {};
    float bx[8][3] = {}, bv[8][3] = {}, bOff[8][3] = {};
    int nEpoch = -1, hitB = -1, hitS = -1;  // the belly's own memory of the movement; the last knock the belly, and the rest, have felt
    float nV[3] = {}, nW = 0, burstB = 0, burstS = 0;
    int mEpoch = -1;                  // the body's movement as last felt (g_motion)
    float mV[3] = {}, mW = 0;
    float load[2] = {};               // how much each leg carries, as the buttock over it last felt it
    float bp[8][3] = {}, bpv[8][3] = {};  // where the animation had each, and how fast it moved (the side sway)
};
#include "gesture.inc"
#include "touch.inc"
#include "press.inc"
constexpr int kWobs = 192, kFingers = 15;  // a hand: thumb, index to little finger, three joints each
struct Wob { int bone = -1, parent = -1; float share = 0, mix = 0; Keep t; float mid[3] = {}; int over = -1; arms::TouchNear skin; float press = 0; bool cloth = false; float lag = 1;
    float now[3] = {}; bool nowOk = false; };  // (0.73.19) the change of place it got in this pose (local), for Cloth Follows Belly  // (cloth, lag: a garment's, and how much of its share it takes as the belly swings back in)  // (press: its share of what presses, a bone of the skin; mid: where its skin lies, as the bone sees it; over: the bone here it hangs on)
struct Bob { int bone = -1, parent = -1, spring = 0; float share = 0; int also = -1; float alsoShare = 0; float air[3] = {}; float room = 0, less[3] = {1, 1, 1}; float seat = 0; Keep t, s; float mid[3] = {}; arms::TouchNear skin; };  // (seat: its share of the spread on a seat)  // (air: what a breath moves it by: ahead, up, to the left) a bone that takes a breast's or the butt's swing
// Room between the butt and the clothes over it (0.33.8): metres, the menu's; each bone takes its Bob::room of it, and a part of how far the
// butt swings now on top: the skin's own bone isn't the only one its points hang on, so cloth that goes just as far still gets poked through.
std::atomic<float> g_behind{0.01f};
constexpr float kBehindSwing = 0.25f;
std::atomic<float> g_hipOut{0.f}, g_hipIn{0.f};  // for the log: how far the hip has come out at its widest, how far the rounding takes its bone
std::atomic<float> g_butted{0.f}, g_clothed{0.f};  // furthest: the butt's swing, the clothes over it (for the log)
constexpr int kBobs = 208, kSprings = 8, kGroups = 4;  // springs, left and right: breasts, butt, thighs, upper arms
static_assert(sizeof(Swing::bx) / sizeof(Swing::bx[0]) == kSprings && sizeof(Swing::bp) == sizeof(Swing::bx) && sizeof(Swing::bpv) == sizeof(Swing::bx) &&
              sizeof(Swing::bv) == sizeof(Swing::bx) && sizeof(Swing::bOff) == sizeof(Swing::bx) && sizeof(Swing::bOn) == kSprings, "a Swing has room for every spring");
// A bone of the mod's own shape (0.34.0; shape.inc): moved by T, and by M of how far it is from c (clothes over a breast), larger by ds, turned
// by q, and its part in the rounder hip: rc, how much of each of shape::kWays; x, y: the body's left and back as its parent sees them.
// Clothes go as far as the skin below them does. A bone made larger takes its skin along by how far that lies from it at rest, times the size the
// game has it at: not by where the clothes are now (0.34.5; with the hips 10 cm out, a dress stood off the body by as much again).
struct Pull { int bone = -1; float by[3][3] = {}, raw[3][3] = {}, ball = 0, rest[3] = {}, out[3] = {}, in[3] = {}; };  // (raw: as by, of the whole size; ball: shape::ballOf; rest, out: its place at rest and the way ahead; in: the way back, as the clothes see it)  // the skin's bone, and the way (the parent's space) for each of its own axes at size 1
constexpr int kPulls = 4;
std::atomic<float> g_followChest{1.f}, g_followHips{1.f}, g_followSwing{1.f}, g_cover{1.f};
std::atomic<float> g_covered{0.f}, g_coverSkin{0.f}, g_coverNow{0.f};  // (for the log: the furthest a garment was taken out over the belly)  // the menu's: how much of it
std::atomic<float> g_buttSkin{0.f}, g_buttOut{0.f};  // (0.73.8; for the log) Butt Follow: the furthest the skin under a following bone has come out, and the cloth taken out
// (0.73.10) Tools > Test Butt Bones: -2 off; -1 every Butt Follow bone pushed back 10 cm; 0 on: just that one (in k.x order)
std::atomic<int> g_probe{-2}, g_probeN{0};
std::atomic<bool> g_probeAsk{false};
char g_probeNames[64][32] = {};
std::string g_buttSaid;     // (the script thread's) what Butt Follow last said it had, by outfit
double g_buttLogAt = -1;    // when to say how far the skin and the cloth came out
std::atomic<bool> g_longTop{false};  // the played character's top reaches down over the backs of the thighs (the menu's Butt Tip shows 100 for it)
struct Shp { int bone = -1; float T[3] = {}, back[4] = {0, 0, 0, 1}, ds[3] = {}, q[4] = {0, 0, 0, 1}, rc[shape::kNW] = {}, brc[shape::kBNW] = {}, x[3] = {}, y[3] = {};
    int np = 0; Pull pull[kPulls]; bool chest = false; float R[3] = {}; float ball = 0, in = 0, rest[3] = {};  // (R: Room in Clothes; ball: a breast's bone, in: how much it is drawn in)
    bool larger = false, turned = false, round = false, own = false;
    int nf = 0; int8_t fr[4] = {}, fc[4] = {}; float fw[4] = {}, nOut[3] = {}, loc0[3] = {}, cov = 0;  // (0.71.9) a garment over the belly: the skin's points below it, its way out, its place at rest
    int pn = -1; float pv[3] = {};  // (0.73.11) Test Butt Bones: its number in the test, and the way straight back from where it rests
    float bt = 0, bf = 0;  // (0.73.8) Butt Follow instead (the points are the skin's behind it): its garment's strength (1: 100 %), and how much of it here (fades at the edge)
    Keep t, s; float qb[4] = {}, ql[4] = {}; bool qseen = false; float skin = 0;  // (skin, 0.73.14: how far the skin under a Butt Follow bone has come out, metres)
    // (0.73.24) Room in Clothes' Lower Sternum, kept apart from R: its push in the parent's frame at rest (metres) and the parent's size now, turned
    // round (rsK, the pose's: metres into the parent's own units); rsUp: that parent (-1: no Lower Sternum here)
    float Rs[3] = {}, rsK[3] = {1.f, 1.f, 1.f}; int rsUp = -1; };
constexpr int kShps = 320, kChain = 48;
struct Rest { int bone = -1, up = -1, ring = -1; float l[12] = {}; };  // a bone the hip's skin hangs on, at rest: rotation, place, scale; up: its parent among them
// (0.73.18) Cloth Follows Belly: a worn garment's bone in front of the belly (where Clothes Cover Belly looks, whatever its name), the skin's points
// under it (as Cover Belly weighs them) and the skin's way out there, in its parent's frame (the copies hold its place there)
struct BellyF { int bone = -1, nf = 0; int8_t fr[4] = {}, fc[4] = {}; float fw[4] = {}, nOut[3] = {};
    // (0.73.19) the belly's live swing at it: its parent; the skin's share of the springs' swing there and the lower spring's part of it (from the
    // belly's own skin bones, for a bone the belly physics doesn't move itself); each pose (the pose thread's): its change of place now, local, and from
    // where (1: the skeleton's own swing of this very bone, 2: the skin's near it)
    int up = -1; float share = 0, mix = 0; float live[3] = {}; bool liveOn = false; int8_t from = 0;
    float front = 0, scale = 1; };  // (0.73.20) how far the belly's front swings there now (the skeleton's space, metres; from 3), its parent's size (for the log)
constexpr int kBellyF = 64;
struct OwnShape { float bustR[2][3] = {}, bustC[2][3] = {};  /* (0.73.78) each breast's size along right, ahead, up added by Breast Upper, Front and Bottom, and its middle moved (metres): the arms' ellipsoid */ int nx = 0, nr = 0, nRs = 0; Shp x[kShps];  /* (nRs, 0.73.24: how many of x have Lower Sternum room) */ Rest r[kChain]; BellyF bf[kBellyF]; int nbf = 0; bool folWanted = false; float round = 0, bround = 0; bool cover = false, butt = false; const shape::Rounder* rounder = nullptr; const shape::BellyRounder* brounder = nullptr; const RingPoint (*skin)[kRingPoints] = nullptr; float skinAt[kRings + 1][kRingPoints][kRingShares][3] = {}; };
struct Life;
#include "span.inc"
// (0.73.12) the bones Tools > Probe Cloth Copies looks at (cloth.inc, cloth_tick.inc): the played body's alone. fol: its place in FollowBones (-1: none)
constexpr int kClothBones = 48;
struct ClothBones { int n = 0; int bone[kClothBones] = {}; int16_t fol[kClothBones] = {}; char name[kClothBones][32] = {}; };
// (0.73.13) the bones Clothes > Cloth Follows Body writes into the pose's copies: the played body's own BM_ and MH_ bones and the worn garments' (no SKEL_, hair or head)
// (0.73.14) the butt alone by default: its own skin bones (place, and size where the copies are seen to hold it) and the garments' bones Butt Follow
// moves (pushed straight back as far as the skin has come out). kFollowWholeBody: 0.73.13's every BM_/MH_/GM_ bone with turns (made the legs' cloth jumpy).
constexpr int kFollow = 768;
constexpr bool kFollowWholeBody = false;
// (0.73.15) the stutter: only the garments' push is written by default. kFollowSkin: the butt's own skin bones' change of place too (0.73.14); kFollowSizes:
// BM_L/R_Butt's size too (0.73.14; the game's size and ours fought). Both off.
constexpr bool kFollowSkin = false, kFollowSizes = false;
struct FollowBones { int n = 0; int16_t bone[kFollow] = {}, shp[kFollow] = {}; int8_t size[kFollow] = {}; };  // shp: Butt Follow's entry in x (-1: a skin bone; -2 - j: bf[j], the belly's, 0.73.18; cloth::kSternShp - i: x[i]'s Lower Sternum room, 0.73.24); size: 1, 2 the butt's two skin bones (their size may be written)
struct SkelSet : OwnShape { Span span; Join join; Front front; uint32_t rig = 0; Life* life = nullptr; float shoulder = 0, turn = 0, belly = 0, hz = 3, zeta = 0.3f; Swing* swing = nullptr; int anchor[2] = {-1, -1}, above[2] = {-1, -1}, nw = 0; Wob w[kWobs];
    float bAmt[kGroups] = {}, bHz[kGroups] = {4.f, 4.f, 3.2f, 3.6f}, bZeta[kGroups] = {0.3f, 0.3f, 0.14f, 0.14f};  // breasts, butt: how far, how fast, how soon at rest
    float part = 0;                            // how far along the stages (0-1)
    float behind = -1;                         // (0.73.3) the garment's own Clothes Room Behind, metres; -1: the menu's
    bool npc = false;                          // somebody in the street (npc_slots.inc): the springs alone
    bool played = false;                       // the played character's: feels g_motion
    bool fol = false;                          // (0.73.46) the body Cloth Follows Body works on: the played one, or the wardrobe's double (cloth::g_folPed)
    float bellyMom = 0, bellyGrav = 0, heavy = 0;  // the belly's; heavy: its weight at this stage (0-2)
    float mom = 0, grav = 0, sway = 0;         // the chest's share of the body's movement and of gravity (1: as it is)
    float headRest[7] = {0, 0, 0, 9};  // (0.51.0: the head as the skeleton rests; 9: not known)
    int head = -1, jaw = -1, jawUp = -1;       // (jaw: FB_Jaw and its parent FB_Root, for the hiccups, 0.50.3)
    int torso[2] = {-1, -1};                   // pelvis and neck: which way the torso points
    int feet[2] = {-1, -1}, legs[4] = {-1, -1, -1, -1}, legUp = -1, hipUp = -1;                    // left, right: the limp goes by them
    int armBone[2][10] = {{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1}};  // gestures (0.38.0), left and right: clavicle, upper arm, forearm, hand, three rolls of the wrist, three of the shoulder
    int whom = 1;                              // Jason 0, Lucia 1
    arms::TouchRig touch;                      // (0.43.0) the surface hands rest on
    int armSpot[2][4] = {{-1, -1, -1, -1}, {-1, -1, -1, -1}};  // where hands go: the belly's middle and side, the hip's front, the small of the back
    int fingerBone[2][kFingers];               // (0.42.0) their joints, each as it is at rest, the axis it bends about and the one it spreads about, how far it is bent at rest
    float fingerRest[2][kFingers][4] = {}, fingerAxis[2][kFingers][3] = {}, fingerOut[2][kFingers][3] = {}, fingerBent[2][kFingers] = {}; bool fingers[2] = {};
    float armOff[4] = {};                      // how far out of those bones the surface lies (metres): the body's own bones lie deeper than the clothes'
    int watch = -1, watchOn[2] = {-1, -1}, watchUp = -1;  // Watch_Root, the two wrists it can be on, its parent (watch.inc)
    int lean[4] = {-1, -1, -1, -1}, leanUp[4] = {-1, -1, -1, -1};  // the three lowest bones of the back, and the neck; their parents
    int bAnchor[kSprings] = {-1, -1, -1, -1, -1, -1, -1, -1}, bAbove[kSprings] = {-1, -1, -1, -1, -1, -1, -1, -1}, nb = 0;
    Bob b[kBobs];
    float gap = kNoGap;  // arms off the hips (metres); the bones for it, each side: upper arm, forearm, hand, clavicle; and the surface: its bones, each point as they see it
    struct Side { int arm[4] = {-1, -1, -1, -1}, by[kRingBones] = {}; bool ok = false; float at[kRings][kRingPoints][kRingShares][3] = {}; } hips[2];
    const RingPoint (*ring)[kRingPoints] = nullptr;
    uintptr_t skel = 0; uint64_t sig = 0; uint32_t count = 0; int n = 0; Ent e[kEnts]; ClothBones cloth; FollowBones follow; };
struct Set { bool wide = false; int ns = 0; SkelSet s[kSkels]; };
constexpr float kShrinkMost = 0.1f;        // nor one of the belly's skin further in
constexpr float kGrowMost = 0.05f;         // a garment bone is never moved further than this (metres)
Set g_sets[3];
int g_next = 0;
std::atomic<Set*> g_live{nullptr};
std::atomic<float> g_sunk{0.f};            // and a bone of its belly's skin in
std::atomic<float> g_moved{0.f};           // the furthest a garment bone of the played ped was moved, last pose (metres)

// The frame a skeleton is being posed from (the animation's values) and its bone -> value map: the game's pose job holds
// them in rsi and rdi across its call of the routine (game+48AB436); read back by unwinding out of our stub. Kerosene's
// method (hlJobFrame). False when something else called the routine.
constexpr uint32_t kPoseJobRet = 0x048AB43B;
std::atomic<int> g_inFrame{0};  // for the log: upper arms put into the frame, ever
bool jobFrame(uintptr_t skel, uintptr_t& frame, uintptr_t& map) {
    if (!g_hook) return false;
    const uintptr_t s0 = reinterpret_cast<uintptr_t>(g_hook->stub), s1 = s0 + sizeof g_hook->stub;
    CONTEXT c;
    RtlCaptureContext(&c);
    for (int i = 0; i < 10; ++i) {
        const bool inStub = c.Rip >= s0 && c.Rip < s1;
        DWORD64 base = 0, ef = 0;
        PRUNTIME_FUNCTION rf = RtlLookupFunctionEntry(c.Rip, &base, nullptr);
        if (!rf) return false;
        void* hd = nullptr;
        RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, c.Rip, rf, &c, &hd, &ef, nullptr);
        if (!inStub) continue;
        if (c.Rip != g_base + kPoseJobRet || c.Rbx != skel) return false;
        frame = uintptr_t(c.Rsi), map = uintptr_t(c.Rdi);
        return frame > 0x10000 && map > 0x10000 && (frame & 15) == 0;
    }
    return false;
}
// v in place of a bone's place in the frame; only where the frame holds what the routine has just read for that bone.
// The map: 12 bytes a bone, first the place's index (in floats; the high bit: the animation has none for it).
bool putFrame(uintptr_t frame, uintptr_t map, int bone, const float* was, const float* v) {
    if (bone < 0) return false;
    const uint16_t ix = *reinterpret_cast<const uint16_t*>(map + size_t(bone) * 12);
    if ((ix & 0x8000) || (ix & 3)) return false;
    float* f = reinterpret_cast<float*>(frame + size_t(ix) * 4);
    for (int a = 0; a < 3; ++a)
        if (!(std::fabs(f[a] - was[a]) < 1e-5f)) return false;
    memcpy(f, v, 12);
    return true;
}

// A rotation of ours carries a mark in its floats' lowest bits: frames are copied on, and what is done needn't be done again in each copy.
// (What the game takes back as its own pose loses it.)
constexpr uint32_t kMark[3] = {0xA5, 0x5A, 0x3C};
bool marked(const float* v) {
    uint32_t b[3];
    memcpy(b, v, 12);
    return (b[0] & 0xFF) == kMark[0] && (b[1] & 0xFF) == kMark[1] && (b[2] & 0xFF) == kMark[2];
}
// Arms Out: a hanging arm turned away from the body, in the clavicle's space, the same for both characters: x out along the
// shoulders, z down (left; up on the right), y back. Nothing in the game does that for a fat body (the same angle on Lucia from Low to our
// Max). Not so many degrees more but never closer than an angle: the game at times takes the pose it was given back as its own
// (blended and normalised anew, so no mark survives), and 0.16.0's degrees were added to it again: the arms jumped out. What is
// done here changes neither the arm's way forward nor the elbow's bend, on which the angle depends: done twice, it's the same.
// Bent, raised or reaching arms get less and then nothing: hands that hold or touch something stay.
// q: the upper arm's rotation, f: the forearm's; true: turned.
constexpr float kDeg = 0.01745329252f, kArmHangs = 14.f, kArmFades = 50.f;  // how far out a hanging arm is by itself
float fade(float v, float full, float none) {  // 1 up to full, 0 from none on
    const float t = std::min(1.f, std::max(0.f, (none - v) / (none - full)));
    return t * t * (3.f - 2.f * t);
}
bool unit(const float* q) {
    const float n = q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3];
    return n > 0.99f && n < 1.01f;  // (not a number: false)
}
std::atomic<int> g_turned{0};  // for the log
// hip: how far out the arm has to be to clear the hip (degrees), reached kHipEase before it touches. A least angle as well, and nothing
// added to it by nearness (0.24.0): given twice, that was 1.5 degrees more, and a frame now and then got it once. What makes the
// push soft is that the angle is evened out over time (hipAngles).
// A hand on the hip is meant to be there: the push goes as the elbow bends, sooner than Arms Out does.
constexpr float kHipEase = 1.5f, kHipBend = 35.f, kHipNoBend = 65.f;
// by: how much of it is shown (0.73.59: none while the gun is up, g_gunUp)
bool turnOut(float* q, const float* f, float side, float turn, float hip, float more = 0, float by = 1.f) {  // more: further out than all that, for a side that is wide (press.inc; 0.47.0)
    if ((turn <= 0 && hip <= -90.f && more <= 0) || !(by > 0.001f) || !unit(q) || !unit(f) || marked(q)) return false;
    const float ex[3] = {1.f, 0.f, 0.f};
    float d[3];
    rotate(q, ex, d);
    const float down = side * d[2];
    if (!(down > 0.05f)) return false;
    const float out = std::atan2(d[0], down) / kDeg, fwd = std::asin(std::min(1.f, std::fabs(d[1]))) / kDeg;
    const float bend = 2.f * std::acos(std::min(1.f, std::fabs(f[3]))) / kDeg;
    const float w = fade(fwd, 35.f, 75.f) * fade(bend, 45.f, 100.f);
    const float fades = (1.f - w) * kArmFades, least = std::max(out, turn > 0 && w > 0 ? kArmHangs + turn / kDeg - fades : -180.f);
    // The hip's angle is evened out over time and so lags behind the arm: raised to aim, the arm still got the push of the hanging
    // one for most of a second (0.27.3, issue 3). Turned about the axis it now points along, that only twisted it, and the gun
    // pointed at the ground. So it fades here as well, at once, by how far forward the arm points now (nothing pointing ahead),
    // from later on than in hipAngles. Not backwards: an arm swinging back in a walk keeps all of it, for the butt. (An arm far from
    // the hips altogether gets nothing at once anyway: hipAngles.)
    const float wh = d[1] < 0 ? fade(fwd, 50.f, 80.f) : 1.f;  // (y is back)
    const float to = (hip > -90.f && wh > 0 ? std::max(least, hip + kHipEase - (1.f - wh) * kArmFades) : least) + std::max(0.f, more) * (1.f - w) * fade(fwd, 30.f, 55.f);
    if (!(out < to - 0.01f)) return false;
    const float h = 0.5f * side * std::min(to - out, 60.f) * std::min(1.f, by) * kDeg, sn = std::sin(h), cs = std::cos(h);
    const float r[4] = {cs * q[0] + sn * q[2], cs * q[1] + sn * q[3], cs * q[2] - sn * q[0], cs * q[3] - sn * q[1]};  // (0, sn, 0, cs) * q
    memcpy(q, r, 16);
    uint32_t b[3];
    memcpy(b, q, 12);
    for (int a = 0; a < 3; ++a) b[a] = (b[a] & ~0xFFu) | kMark[a];
    memcpy(q, b, 12);
    return true;
}
// The same in a frame, where it holds both rotations. lim: its size in bytes.
bool turnFrame(uintptr_t frame, uintptr_t map, int bone, int fore, float side, float turn, float hip, size_t lim, float more = 0, float by = 1.f) {
    if (bone < 0 || fore < 0) return false;
    const uint16_t a = reinterpret_cast<const uint16_t*>(map + size_t(bone) * 12)[1], b = reinterpret_cast<const uint16_t*>(map + size_t(fore) * 12)[1];
    if (((a | b) & 0x8000) || ((a | b) & 3) || size_t(a) * 4 + 16 > lim || size_t(b) * 4 + 16 > lim) return false;
    return turnOut(reinterpret_cast<float*>(frame + size_t(a) * 4), reinterpret_cast<const float*>(frame + size_t(b) * 4), side, turn, hip, more, by);
}

std::atomic<float> g_swung{0.f};  // the belly's furthest swing since the last log line (metres)
std::atomic<float> g_swingSeen{0.f};  // (0.73.0) the played one's furthest since the script thread last looked: for the activity count
// The body's clock stands still while the game's does (0.52.0): the photo mode, the pause menu, a frozen world. Everything here goes by it, and the same moment again
// means "the same frame posed again": the pose stays as it is. g_stopAt: where it stopped (microseconds; 0: it goes), g_stopSum: how long it has stood altogether
std::atomic<int64_t> g_stopAt{0}, g_stopSum{0}, g_beat{0};  // (beat: the last update, by the real clock)
std::atomic<bool> g_photoStill{true};
std::atomic<bool> g_poseQuiet{false};  // (0.71.0) a scene, the wardrobe, a salon: no motion and no simulation in the pose, the shape stays
double realNow() {
    static const double f = [] { LARGE_INTEGER q; QueryPerformanceFrequency(&q); return 1.0 / double(q.QuadPart); }();
    LARGE_INTEGER q;
    QueryPerformanceCounter(&q);
    return double(q.QuadPart) * f;
}
void clockStop(double real) {
    int64_t none = 0;
    g_stopAt.compare_exchange_strong(none, std::max<int64_t>(1, int64_t(real * 1e6) - g_stopSum.load()));
}
void clockGo(double real) {
    if (const int64_t at = g_stopAt.load()) g_stopSum.store(int64_t(real * 1e6) - at), g_stopAt.store(0);
}
double clockNow() {
    if (const int64_t t = g_stopAt.load(std::memory_order_acquire)) return double(t) * 1e-6;
    const double real = realNow();
    // no update for a quarter of a second, but still posed: the game's scripts stand still
    // (0.73.63) Noticed after 0.12 s (was 0.25): until then the body went on breathing and swinging while the hair (the game's) had stopped,
    // so in the photo mode the hair stood a few cm off the head, any way the body had moved. (Set back to the last update instead, the springs
    // here take time going back as a fresh start and the body would jump.) A long frame of 0.12 s or more only stops the body's clock for it.
    if (const int64_t beat = g_beat.load(std::memory_order_relaxed); beat && g_photoStill.load(std::memory_order_relaxed) && real - double(beat) * 1e-6 > 0.12) {
        clockStop(real);
        if (const int64_t t = g_stopAt.load(std::memory_order_acquire)) return double(t) * 1e-6;
    }
    return real - double(g_stopSum.load(std::memory_order_relaxed)) * 1e-6;
}
// How the played body moves through the world (0.30.1). The pose only has where the bones are about the body's own middle, so its
// springs never felt it set off, stop, turn, jump, fall or land. Worked out on the tick from the character's place (the SDK has no
// velocity), evened out over some hundredths of a second, and read by the pose threads.
struct Motion {
    std::atomic<int> epoch{0};        // another one: nothing carries over (a teleport, another character, a ragdoll)
    std::atomic<bool> on{false};
    std::atomic<float> v[3] = {}, turn{0}, fwd[2] = {};  // metres a second in the world; the turning, radians a second to the left; ahead
} g_motion;
struct Feel {
    bool on = false;          // the body's movement is known
    float mom = 0, grav = 0, sway = 0;
    float up[3] = {0, 0, 1};  // the torso's own way up, in the skeleton's space (there the world's is z)
    float carries = 0;        // which foot carries: 1 the right, -1 the left, in between as they walk (0.42.0)
    float part = 0;           // how far along the stages (0-1)
    float side = 1;           // 1: x is the body's right, y ahead; -1 the other way round
};
// A knock (0.31.0): a hit, a landing, running into somebody. The push in the world, metres a second, as the flesh gets it; n counts them.
std::atomic<float> g_float{0.f}, g_stick{0.f};  // in water: how much of it floats (0-2); on a seat that won't let go: how hard it holds (0-2). World.inc, 0.49.0
struct Knock { std::atomic<int> n{0}; std::atomic<float> v[3] = {}, rest{1.f}; } g_knock;
void knock(float x, float y, float z, float rest = 1.f) {  // rest: how much of it gets past the belly (a laugh: a third)
    g_knock.rest.store(rest, std::memory_order_relaxed);
    if (!std::isfinite(x + y + z)) return;
    g_knock.v[0].store(x, std::memory_order_relaxed), g_knock.v[1].store(y, std::memory_order_relaxed), g_knock.v[2].store(z, std::memory_order_relaxed);
    g_knock.n.fetch_add(1, std::memory_order_release);
}
// A push in the world, as it is in the skeleton's space (Feel::side).
void toBody(const float* d, const Feel& feel, float* o) {
    const float fx = g_motion.fwd[0].load(std::memory_order_relaxed), fy = g_motion.fwd[1].load(std::memory_order_relaxed);
    o[0] = feel.side * (d[0] * fy - d[1] * fx), o[1] = feel.side * (d[0] * fx + d[1] * fy), o[2] = d[2];
}
// The knock since the last step, if there is one.
bool knocked(int& seen, const Feel& feel, float* o) {
    const int n = g_knock.n.load(std::memory_order_acquire);
    if (seen == n) return false;
    const bool first = seen < 0;
    seen = n;
    if (first || !feel.on) return false;
    const float d[3] = {g_knock.v[0].load(std::memory_order_relaxed), g_knock.v[1].load(std::memory_order_relaxed), g_knock.v[2].load(std::memory_order_relaxed)};
    toBody(d, feel, o);
    return std::isfinite(o[0] + o[1] + o[2]);
}
constexpr float kG = 9.81f;
// How hard a knock is, 0-1: a step's (0.36.0) doesn't let the body swing as far as a fall's.
float hardness(const float* hit) { const float l = std::sqrt(hit[0] * hit[0] + hit[1] * hit[1] + hit[2] * hit[2]); return std::isfinite(l) ? std::min(1.f, std::max(0.f, (l - 0.4f) / 0.6f)) : 0.f; }
// However strong the sliders: past `from` metres it gives less and less, never 8 cm more (the pose leaves out what is 0.3 off: it would snap back).
void holdIn(float* o, float from) {
    const float l = std::sqrt(o[0] * o[0] + o[1] * o[1] + o[2] * o[2]);
    if (!(l > from)) return;
    const float k = (from + 0.08f * std::tanh((l - from) / 0.08f)) / l;
    for (int a = 0; a < 3; ++a) o[a] = std::isfinite(k) ? o[a] * k : 0.f;
}
constexpr float kBellyFar = 0.22f;    // metres the belly's spring may stretch
constexpr float kFrontShare = 1.f;   // (0.73.20) Cloth Follows Belly: the share of the springs' swing the belly's front takes (BM_Stomach_low's)
constexpr float kSwingMost = 0.06f;  // metres the belly may leave its place at 100 %; nearing it, it gives less and less
// One step of a belly's springs. to: where the animation has the upper and the lower belly; hz, zeta: how fast it swings, how soon it rests.
// heavy (0-2): the belly is a mass of its own (0.31.0): slower, further, on for longer; it lags behind as the body sets off, stops and turns,
// hangs down as the body bends, and takes knocks. It goes less far into the body than out of it.
void swingStep(Swing& w, const float to[2][3], const bool has[2], float amount, float hz, float zeta, const Feel& feel, float heavy) {
    hz /= std::sqrt(1.f + 0.8f * heavy), zeta = zeta / (1.f + 0.25f * heavy) + 0.04f;
    const float mostNow = kSwingMost * (1.f + 0.5f * heavy);
    const double now = clockNow();
    const double gone = w.last ? now - double(w.last) * 1e-6 : 0;
    if (w.last && gone >= 0 && gone < 0.002) return;  // the same frame posed again: the same swing
    w.last = int64_t(now * 1e6);
    const bool fresh = gone <= 0 || gone > 0.25;       // the first time, or the game stood still
    // The pose comes earlier in one frame and later in the next: evened out, or that alone would shake it.
    const float g = std::min(float(gone), 1.f / 15);
    w.dt = fresh ? 0.f : w.dt <= 0 || g > 2.f * w.dt || g < 0.5f * w.dt ? g : w.dt + (g - w.dt) * 0.2f;
    float dV[3] = {}, dW = 0, hit[3] = {};
    if (feel.on) {
        const int epoch = g_motion.epoch.load(std::memory_order_relaxed);
        float V[3];
        for (int a = 0; a < 3; ++a) V[a] = g_motion.v[a].load(std::memory_order_relaxed);
        const float W = g_motion.turn.load(std::memory_order_relaxed);
        if (w.nEpoch == epoch && !fresh) {
            const float d[3] = {V[0] - w.nV[0], V[1] - w.nV[1], V[2] - w.nV[2]};
            toBody(d, feel, dV), dW = W - w.nW;
            if (!std::isfinite(dV[0] + dV[1] + dV[2] + dW)) dV[0] = dV[1] = dV[2] = dW = 0;
        }
        w.nEpoch = epoch, w.nW = W;
        for (int a = 0; a < 3; ++a) w.nV[a] = V[a];
    } else w.nEpoch = -1;
    const bool isHit = knocked(w.hitB, feel, hit);
    w.burstB = isHit ? std::max(w.burstB * std::exp(-w.dt / 0.45f), hardness(hit)) : w.burstB * std::exp(-w.dt / 0.45f);
    const float lim = mostNow * (1.f + 1.2f * w.burstB);
    // ahead of the torso, as it leans
    float out[3] = {-feel.up[1] * feel.up[0], 1.f - feel.up[1] * feel.up[1], -feel.up[1] * feel.up[2]};
    const float ol = std::sqrt(out[0] * out[0] + out[1] * out[1] + out[2] * out[2]);
    for (float& q : out) q = ol > 0.1f ? q * feel.side / ol : 0.f;
    for (int i = 0; i < 2; ++i) {
        float* x = w.x[i];
        float* v = w.v[i];
        const float* p = to[i];
        const float d2 = (x[0] - p[0]) * (x[0] - p[0]) + (x[1] - p[1]) * (x[1] - p[1]) + (x[2] - p[2]) * (x[2] - p[2]);
        if (!has[i] || !std::isfinite(p[0] + p[1] + p[2])) {
            w.on[i] = false;
            for (float& o : w.off[i]) o = 0;
            continue;
        }
        if (fresh || !w.on[i] || !(d2 < 0.16f)) {  // (another pose altogether: from rest)
            for (int a = 0; a < 3; ++a) x[a] = p[a], v[a] = 0;
            w.on[i] = true;
        }
        const float wet = feel.on ? std::min(1.f, g_float.load(std::memory_order_relaxed)) : 0.f;  // (the water goes along with it: slower, and soon at rest)
        const float om = 6.2831853f * hz * (i == 0 ? 1.2f : 1.f) * (1.f - 0.45f * wet), k = om * om, c = 2.f * (zeta + 0.35f * wet) * om;  // the upper belly is tighter
        const int steps = std::max(1, int(std::ceil(w.dt * 240.f)));
        const float h = w.dt / steps;
        const float body[3] = {dV[0] - dW * p[1], dV[1] + dW * p[0], dV[2]};
        const float bl = std::sqrt(body[0] * body[0] + body[1] * body[1] + body[2] * body[2]), part = i == 0 ? 0.7f : 1.f;
        const float less0 = feel.mom * part * (bl > 2.2f ? 2.2f / bl : 1.f) / steps;
        if (isHit) for (int a = 0; a < 3; ++a) v[a] += hit[a] * part;
        float pull[3];
        for (int a = 0; a < 3; ++a) pull[a] = kG * feel.grav * (1.f - wet) * (feel.up[a] - (a == 2 ? 1.f : 0.f));
        if (wet > 0) {  // it floats up (z is the world's) and drifts
            const float t = float(std::fmod(now, 6283.0)), by = g_float.load(std::memory_order_relaxed) * part;
            pull[0] += k * by * 0.014f * std::sin(0.83f * t), pull[1] += k * by * 0.011f * std::sin(0.61f * t + 1.f), pull[2] += k * by * (0.034f + 0.010f * std::sin(1.17f * t));
        }
        for (int n = 0; n < steps && h > 0; ++n)
            for (int a = 0; a < 3; ++a) v[a] += (k * (p[a] - x[a]) - c * v[a] + pull[a]) * h - body[a] * less0, x[a] += v[a] * h;
        // Limited first, then the stage's share of it: the other way round a tenth of a run's swing was still half of the most.
        float o[3] = {x[0] - p[0], x[1] - p[1], x[2] - p[2]};
        float len = std::sqrt(o[0] * o[0] + o[1] * o[1] + o[2] * o[2]);
        if (std::isfinite(len) && len > kBellyFar) {  // a fall doesn't leave it banging for seconds
            const float away = (v[0] * o[0] + v[1] * o[1] + v[2] * o[2]) / len;
            for (int a = 0; a < 3; ++a) {
                if (away > 0) v[a] -= away * o[a] / len;
                o[a] *= kBellyFar / len, x[a] = p[a] + o[a];
            }
            len = kBellyFar;
        }
        if (!std::isfinite(len)) { w.on[i] = false, o[0] = o[1] = o[2] = 0; }
        const float less = len > 1e-6f && std::isfinite(len) ? lim * std::tanh(len / lim) / len : 1.f;
        for (float& q : o) q *= less;
        const float in = o[0] * out[0] + o[1] * out[1] + o[2] * out[2];
        if (in < 0) for (int a = 0; a < 3; ++a) o[a] -= (0.55f - 0.3f * w.burstB) * in * out[a];
        for (int a = 0; a < 3; ++a) w.off[i][a] = o[a] * amount;
        holdIn(w.off[i], 0.18f);
    }
}

std::atomic<float> g_feelUp[3] = {}, g_feelSide[3] = {}, g_bobbed{0.f}, g_limbed[2] = {};  // (limbed: thighs, arms) for the log: the torso's way up, left to right breast, the furthest swing
struct MotionSum {
    bool have = false;
    float p[3] = {}, head = 0, v1[3] = {}, v2[3] = {}, w1 = 0, w2 = 0;
    // One tick: the place and the way ahead. False: it starts anew.
    bool step(const float* at, const float* fwd, float dt, bool scene = false) {
        const float h = std::atan2(fwd[1], fwd[0]);
        float v[3], far2 = 0;
        for (int a = 0; a < 3; ++a) v[a] = (at[a] - p[a]) / dt, far2 += v[a] * v[a];
        float far3 = 0;  // in a scene they are put in places: no push from that
        for (int a = 0; a < 3; ++a) far3 += (v[a] - v1[a]) * (v[a] - v1[a]);
        if (!have || !(far2 < 90.f * 90.f) || (scene && far3 > 8.f * 8.f)) {
            *this = MotionSum{};
            have = true, head = h;
            for (int a = 0; a < 3; ++a) p[a] = at[a];
            return false;
        }
        float w = h - head;
        while (w > 3.14159265f) w -= 6.2831853f;
        while (w < -3.14159265f) w += 6.2831853f;
        w = std::min(12.f, std::max(-12.f, w / dt));
        const float g = 1.f - std::exp(-dt / 0.025f);  // twice: no corners
        for (int a = 0; a < 3; ++a) p[a] = at[a], v1[a] += (v[a] - v1[a]) * g, v2[a] += (v1[a] - v2[a]) * g;
        head = h, w1 += (w - w1) * g, w2 += (w1 - w2) * g;
        return true;
    }
};
// How far the played character's right foot is ahead of the left (metres), and when the pose last said so (g_motion's neighbour, for the limp).
std::atomic<float> g_footGap{0.f};
std::atomic<int64_t> g_footAt{0};
// The limp's lean (0.30.3), radians: to the right, and forward. Shared out over the low back; the neck takes half of the sideways part back.
std::atomic<float> g_leanSide{0.f}, g_leanFwd{0.f};
// For the log: how often the torso jumped from one frame to the next, by what we add, and by what the game has; the largest of each (degrees).
struct Jumps { std::atomic<int> ours{0}, game{0}; std::atomic<float> most{0.f}, gameMost{0.f}; } g_jumps;
std::atomic<int> g_spineJumps[3] = {};  // (0.73.69) our part of each spine bone over 1.5 deg in a frame, in the bone's own space
std::atomic<float> g_spineMost{0.f};
struct LeanKeep { uintptr_t skel = 0; bool seen[4] = {}; float b[4][4] = {}, l[4][4] = {}; };  // the game's rotation, and ours, last written
// The lean in the pose's copies (0.31.1): hair (and loose cloth) is worked out from copies of the frame, so a lean that is only in the skeleton
// moved the head and left the hair's roots where the head would have been. The copies made from a frame the body was posed from get it as
// well, the frame the game goes on from never does (Kerosene's way with its standing height). Known by their exact numbers: what is ours.
std::atomic<bool> g_leanCopies{true};
std::atomic<int> g_leanIn[4] = {};  // for the log: put into a copy, there already, taken out; poses with their copies' lean
std::atomic<int> g_leakN{0};         // for the log: fades of the game's that had our lean in them, and the most of it taken out (degrees)
std::atomic<float> g_leakMost{0.f};
struct LeanShare {
    static constexpr int kKept = 64;
    std::atomic_flag lock = ATOMIC_FLAG_INIT;  // around this memory only, which can't fault
    bool on[4] = {};
    int bone[4] = {-1, -1, -1, -1}, next[4] = {}, works = 0;
    float turn[4][4] = {}, base[4][4] = {};    // the turn in the parent's space, and the game's rotation it was last put on
    float ours[4][kKept][4] = {}, was[4][kKept][4] = {};
    uintptr_t work[32] = {};
    // Which turn each frame got (0.32.0). The copies of a frame are made before it is posed: with the turn of the pose before, the hair was a
    // frame behind the head (small stutters). Now the first to come, copy or pose, settles a frame's turn and the other takes the same.
    // How long after a pose the same numbers are still its frame's: half of what lies between two frames (0.32.1; 8 ms before, too short at
    // 20 frames a second: a copy made late in a frame got another lean than the head).
    double lastPose = 0, frameGap = 0.016;
    double sameFrame() const { return std::min(0.04, std::max(0.006, frameGap * 0.5)); }
    struct Got { float q[4] = {}, d[4] = {}; double at = -1; bool posed = false; } got[4][32];
    int nextGot[4] = {};
    Got* find(int i, const float* q) {
        Got* best = nullptr;
        for (Got& g : got[i]) if (g.at >= 0 && memcmp(g.q, q, 16) == 0 && (!best || g.at > best->at)) best = &g;
        return best && clockNow() - best->at < 0.25 ? best : nullptr;
    }
    Got* add(int i, const float* q, const float* d, bool posed) {
        Got& g = got[i][nextGot[i]];
        nextGot[i] = (nextGot[i] + 1) % 32;
        memcpy(g.q, q, 16), memcpy(g.d, d, 16), g.at = clockNow(), g.posed = posed;
        return &g;
    }
    struct Hold { std::atomic_flag& f; Hold(std::atomic_flag& x) : f(x) { while (f.test_and_set(std::memory_order_acquire)) _mm_pause(); } ~Hold() { f.clear(std::memory_order_release); } };
    void keep(int i, const float* o, const float* b) { if (memcmp(o, b, 16) == 0) return; memcpy(ours[i][next[i]], o, 16), memcpy(was[i][next[i]], b, 16), next[i] = (next[i] + 1) % kKept; }
    static void mul(const float* a, const float* q, float* o) {  // a after q
        o[0] = a[3] * q[0] + a[0] * q[3] + a[1] * q[2] - a[2] * q[1], o[1] = a[3] * q[1] - a[0] * q[2] + a[1] * q[3] + a[2] * q[0];
        o[2] = a[3] * q[2] + a[0] * q[1] - a[1] * q[0] + a[2] * q[3], o[3] = a[3] * q[3] - a[0] * q[0] - a[1] * q[1] - a[2] * q[2];
    }
    // A pose: t is the turn it would have, g the game's rotation; o: what to show. t goes to the copies of the frames after.
    void posed(int i, int b, const float* t, const float* g, float* o) {
        Hold h(lock);
        on[i] = true, bone[i] = b, memcpy(turn[i], t, 16), memcpy(base[i], g, 16);
        Got* f = find(i, g);
        if (f && f->posed && clockNow() - f->at > sameFrame()) f = nullptr;  // the same numbers in a later frame: a body holding still
        if (i == 0) {
            const double now = clockNow(), gone = now - lastPose;
            if (gone > 0.004) { if (gone < 0.2) frameGap += (gone - frameGap) * 0.1; lastPose = now; }
        }
        if (f && !f->posed && i == 0) g_leanIn[3].fetch_add(1, std::memory_order_relaxed);
        if (!f) f = add(i, g, t, true);
        if (!f->posed) f->posed = true, f->at = clockNow();
        mul(f->d, g, o);
        const float l = std::sqrt(o[0] * o[0] + o[1] * o[1] + o[2] * o[2] + o[3] * o[3]);
        for (int a = 0; a < 4; ++a) o[a] /= l > 0.5f ? l : 1.f;
        keep(i, o, g);
    }
    // A fade of the game's (0.55.1). When it goes from one idle to the next, one of the copies is not the hair's but the frame it fades to, over a fifth of a second: our lean came
    // back in with the game's own pose, was put on once more, and was gone in one frame at the end; the head jerked and the hair whipped after it. Known by a copy made just before
    // the pose whose numbers aren't the pose's. How much of it is in there: where the pose lies between the last clean one and that copy; if that can't be told, by the time.
    // q: the game's rotation of each bone, has: which there are. Returns the share (0: nothing to take out)
    float leakW = 0, leakQ[4] = {}, clean[4][4] = {}, leakD[4][4] = {};
    double leakAt = -1, cleanAt = -1, leakFrom = -1;
    bool leakHas[4] = {}, cleanHas[4] = {};
    static void turnOf(const float* a, const float* b, float* v) {  // from b to a, radians
        const float w = a[3] * b[3] + a[0] * b[0] + a[1] * b[1] + a[2] * b[2], s = w < 0 ? -2.f : 2.f;
        v[0] = s * (-a[3] * b[0] + a[0] * b[3] - a[1] * b[2] + a[2] * b[1]), v[1] = s * (-a[3] * b[1] + a[0] * b[2] + a[1] * b[3] - a[2] * b[0]), v[2] = s * (-a[3] * b[2] - a[0] * b[1] + a[1] * b[0] + a[2] * b[3]);
    }
    float leak(const float (*q)[4], const bool* has) {
        Hold h(lock);
        const double now = clockNow();
        const int key = has[1] ? 1 : has[2] ? 2 : has[0] ? 0 : 3;
        if (leakAt >= 0 && now - leakAt < sameFrame() && memcmp(leakQ, q[key], 16) == 0) return leakW;  // the same frame posed again
        const double before = leakAt;
        bool odd = false;
        float ay = 0, aa = 0, yy = 0, turned = 0;
        for (int i = 0; i < 4; ++i) {
            leakHas[i] = false;
            if (!has[i] || !on[i]) continue;
            const Got* c = nullptr;
            for (const Got& g : got[i]) if (!g.posed && g.at > before && g.at <= now && now - g.at < 0.012 && (!c || g.at > c->at)) c = &g;
            if (!c) continue;
            if (memcmp(c->q, q[i], 16) == 0) continue;
            const float one[4] = {0, 0, 0, 1.f};
            float l[3];
            turnOf(c->d, one, l);
            const float much = l[0] * l[0] + l[1] * l[1] + l[2] * l[2];
            if (!(much > 1e-7f) || !(much < 0.25f)) continue;
            odd = true, leakHas[i] = true, memcpy(leakD[i], c->d, 16), turned = std::max(turned, much);
            if (i == 3 || !cleanHas[i]) continue;  // (the head turns by itself in these: it says nothing)
            float to[4], a[3], y[3];
            mul(c->d, c->q, to), turnOf(to, clean[i], a), turnOf(q[i], clean[i], y);
            for (int j = 0; j < 3; ++j) ay += a[j] * y[j], aa += a[j] * a[j], yy += y[j] * y[j];
        }
        leakAt = now, memcpy(leakQ, q[key], 16);
        if (!odd || cleanAt < 0 || now - cleanAt > 1.0) {
            for (int i = 0; i < 4; ++i) { cleanHas[i] = has[i]; if (has[i]) memcpy(clean[i], q[i], 16); }
            cleanAt = now, leakFrom = -1, leakW = 0;
            return 0;
        }
        if (leakFrom < 0) leakFrom = cleanAt, g_leakN.fetch_add(1, std::memory_order_relaxed);
        const float t = float(now - leakFrom), w = aa > 1e-8f ? ay / aa : -1.f, off2 = aa > 1e-8f ? (yy - 2.f * w * ay + w * w * aa) / aa : 1.f;
        if (w > 0 && w < 1.05f && off2 < 0.0144f) leakW = std::min(1.f, w);
        else leakW = std::sin(1.5707963f * std::min(1.f, t / 0.22f)) * std::max(0.f, 1.f - std::max(0.f, t - 0.35f) / 0.3f);  // (something else that goes on longer: left alone)
        if (!std::isfinite(leakW)) leakW = 0;
        const float deg = std::sqrt(turned) * leakW * 57.29578f;
        if (deg > g_leakMost.load(std::memory_order_relaxed)) g_leakMost.store(deg, std::memory_order_relaxed);
        return leakW;
    }
    void unleak(int i, float w, float* q) const {  // that share of the lean out of this bone again
        if (!(w > 0) || !leakHas[i]) return;
        const float s = leakD[i][3] < 0 ? -1.f : 1.f, v = std::sqrt(leakD[i][0] * leakD[i][0] + leakD[i][1] * leakD[i][1] + leakD[i][2] * leakD[i][2]);
        if (!(v > 1e-6f)) return;
        const float half = w * std::atan2(v, s * leakD[i][3]), k = -s * std::sin(half) / v, d[4] = {leakD[i][0] * k, leakD[i][1] * k, leakD[i][2] * k, std::cos(half)};
        float o[4];
        mul(d, q, o);
        const float l = std::sqrt(o[0] * o[0] + o[1] * o[1] + o[2] * o[2] + o[3] * o[3]);
        if (l > 0.9f && l < 1.1f) for (int a = 0; a < 4; ++a) q[a] = o[a] / l;
    }
    void off(int i) { Hold h(lock); on[i] = false; }
    void worked(uintptr_t f) {
        Hold h(lock);
        for (int i = 0; i < works; ++i) if (work[i] == f) return;
        if (works == 32) memmove(work, work + 1, 31 * sizeof work[0]), works = 31;
        work[works++] = f;
    }
    // What a copied rotation becomes: 0 as it is, 1 with the lean, 2 as it is as it has it, 3 without it.
    int copied(int i, uintptr_t from, uintptr_t to, const float* q, float* o) {
        Hold h(lock);
        bool in = false, out = false;
        for (int j = 0; j < works; ++j) in = in || work[j] == to, out = out || work[j] == from;
        int at = -1;
        for (int j = 0; j < kKept && at < 0; ++j) if (memcmp(ours[i][j], q, 16) == 0 && (q[0] != 0 || q[3] != 0)) at = j;
        if (in) { if (at < 0) return 0; memcpy(o, was[i][at], 16); return 3; }
        if (at >= 0) return 2;
        if (!out || !on[i]) return 0;
        const float near_ = std::fabs(q[0] * base[i][0] + q[1] * base[i][1] + q[2] * base[i][2] + q[3] * base[i][3]);
        if (!(near_ > 0.9f && near_ < 1.1f)) return 0;  // not this bone's
        Got* f = find(i, q);
        if (f && f->posed && clockNow() - f->at > sameFrame()) f = nullptr;
        if (!f) f = add(i, q, turn[i], false);
        mul(f->d, q, o);
        keep(i, o, q);
        return 1;
    }
    bool works_(uintptr_t f) { Hold h(lock); for (int i = 0; i < works; ++i) if (work[i] == f) return true; return false; }
    void dropped(uintptr_t f) {  // another body's frame lies there now
        Hold h(lock);
        for (int i = 0; i < works; ++i) if (work[i] == f) { work[i] = work[--works]; return; }
    }
    void anew() {
        Hold h(lock);
        for (int i = 0; i < 4; ++i) { on[i] = false, bone[i] = -1, next[i] = nextGot[i] = 0; for (Got& g : got[i]) g = Got{}; }
        memset(ours, 0, sizeof ours), works = 0, lastPose = 0, frameGap = 0.016;
        leakAt = cleanAt = leakFrom = -1, leakW = 0;
    }
};
#include "armshare.inc"
// Gestures and gaze of the played character (0.38.0), from the tick. g_gesture: what each hand is asked to do (arms::What; left, right), since when, and how
// much room is left between hand and belly (metres). g_gazeYaw, g_gazeDown: the head turned to the left and down (radians).
std::atomic<int> g_gesture[2];
std::atomic<int64_t> g_gestureAt{0};
std::atomic<float> g_gazeYaw{0.f}, g_gazeDown{0.f}, g_gestureNow{0.f};
// A hiccup (0.50.3): when it comes (clockNow, microseconds). The head jerks up and settles; the jaw drops a little and closes.
std::atomic<int64_t> g_hicAt{0};
float hicHead(double now) {
    const float t = float(now - double(g_hicAt.load(std::memory_order_relaxed)) * 1e-6);
    if (!(t >= 0.f && t < 0.9f)) return 0.f;
    return t < 0.10f ? std::sin(1.5707963f * t / 0.10f) : std::exp(-(t - 0.10f) / 0.16f);
}
// A burp (0.52.0): the mouth opens and stays open a moment
std::atomic<int64_t> g_burpAt{0};
float burpJaw(double now) {
    const float t = float(now - double(g_burpAt.load(std::memory_order_relaxed)) * 1e-6);
    if (!(t >= 0.f && t < 1.0f)) return 0.f;
    const float in = std::min(1.f, t / 0.09f);
    return in * in * (3.f - 2.f * in) * (t < 0.26f ? 1.f : std::exp(-(t - 0.26f) / 0.12f));
}
float hicJaw(double now) {
    const float t = float(now - double(g_hicAt.load(std::memory_order_relaxed)) * 1e-6);
    if (!(t >= 0.f && t < 0.7f)) return 0.f;
    return t < 0.06f ? t / 0.06f : std::exp(-(t - 0.06f) / 0.11f);
}
std::atomic<float> g_carry{0.f};  // how much a hanging arm is carried as somebody wide does (0-2)
std::atomic<bool> g_handsFree{false};  // nothing in the hands: the fingers may be moved
std::atomic<int> g_armHolds{0};        // (0.73.5) the pose saw a hand that holds something (counted; the script reads and clears it)
std::atomic<bool> g_armLetGo{false};   // (0.73.5) the phone or a weapon came out: the arms let go fast
// (0.73.59) The gun is up: aimed (free or locked on), fired, reloaded, from cover or a car (the tick, every frame; 1 at once, back to 0
// slowly from half a second after it went down). The game points the arms, the back, the head and the hips at the target itself, and
// whatever of ours is on them then turned the gun away from where it aims: the lean (limp, waddle, rocking, posture, breath), the turn
// in a doorway, Arms Out and the hip's push, the carried arm, a gesture. Shots didn't go. While it is up the played body's are left out.
std::atomic<float> g_gunUp{0.f};
std::atomic<int> g_armBusy{0}, g_armDone{0};  // for the log: not shown as the game uses the arm; shown
// Breathing, the waddle and the posture of the played character (0.31.0). From the tick: how much breath is used (0-1), how strong the
// breathing (1: usual), how far the waddle leans at most, and the posture's lean ahead (radians; below 0: back).
// Sitting (0.36.0): found by the body itself, the thighs no longer in line with the torso. g_sitAmt: how much the body spreads; g_sitNow: the played one sits (0-1).
std::atomic<float> g_sitAmt{0.f}, g_sitNow{0.f};
// (0.73.78) Sitting or lying, the played one (0-1): seated by the body itself (g_sitNow) or the torso laid back. The arms' angles are the
// game's alone then (the user: "While the character is sitting, laying on a bed, on a couch etc, I'd rather have the arm angle adjustments
// turned off... The arm is contorted into the leg"): turnOut, turnFrame and the gestures go by 1 - this.
std::atomic<float> g_armsAtRest{0.f};
std::atomic<bool> g_seatPose{false};                  // the game has them in an idle on a seat (0.49.3)
std::atomic<float> g_hipsLow{1.f}, g_sitPose{0.f};    // how high the hips are over the lower foot, in legs (standing about 1); what the thighs alone say: for the log
std::atomic<float> g_seatWide{0.f};  // for the log: the widest they have spread
std::atomic<float> g_fullFirm{0.f};  // how full the played one's belly feels: firmer, it swings less far and quicker
// (0.73.0) Belly Type, per character (Jason 0, Lucia 1): -1 soft and hanging, 1 firm and round, 0 off. g_bellyWant: the row's; g_bellyType: eased to it on the
// script thread (bellyTypeTick), read by the pose; g_bellyShape: the share of it in the shape at rest, stepped and bound again a few times over 2.5 s.
std::atomic<float> g_bellyWant[2]{}, g_bellyType[2]{}, g_bellyShape[2]{};
inline float bellyTypeOf(bool npc, int whom) { return npc ? 0.f : g_bellyType[whom ? 1 : 0].load(std::memory_order_relaxed); }
// How high the hips are over the lower foot, as a share of the legs' length: about 1 standing, half on a chair. (0.49.3)
float hipsOver(const float* const hip[2], const float* const knee[2], const float* const foot[2]) {
    float legs = 0, high = 0, low = 1e9f;
    for (int i = 0; i < 2; ++i) {
        if (!hip[i] || !knee[i] || !foot[i]) return 1.f;
        for (const float* const* p : {hip, knee}) {
            const float* a = p[i];
            const float* b = p == hip ? knee[i] : foot[i];
            legs += 0.5f * std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
        }
        high += 0.5f * hip[i][2], low = std::min(low, foot[i][2]);
    }
    return legs > 0.3f && std::isfinite(high - low) ? std::max(0.f, (high - low) / legs) : 1.f;
}
// 0 standing (or lying), 1 sitting: up, the way the torso points; thigh and knee, each side
float sitOf(const float* up, const float* const hip[2], const float* const knee[2]) {
    float least = 1.f;
    for (int i = 0; i < 2; ++i) {
        if (!hip[i] || !knee[i]) return 0.f;
        const float d[3] = {knee[i][0] - hip[i][0], knee[i][1] - hip[i][1], knee[i][2] - hip[i][2]}, l = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        if (!(l > 0.1f && l < 1.f)) return 0.f;
        least = std::min(least, ((d[0] * up[0] + d[1] * up[1] + d[2] * up[2]) / l + 0.80f) / 0.40f);
        least = std::min(least, (d[2] / l + 0.80f) / 0.35f);  // (0.37.0) and against straight down: bent over, the torso moves and not the thighs
    }
    return std::isfinite(least) ? std::max(0.f, least) : 0.f;
}
std::atomic<float> g_chestAmt{0.f};  // the chest's breathing (0.31.1), apart from the belly's
std::atomic<float> g_breathUsed{0.f}, g_breathAmt{0.f}, g_waddle{0.f}, g_posture{0.f};
struct Alive {
    double at = 0;
    float phase = 0, used = 0, gap = 0, env = 0, sig = 0;
    float air = 0, airLate = 0, side = 0;  // out: how full the lungs are (0-1), the same a little later for the belly, the waddle's lean
    void step(bool feet, float gapNow, float waddle) {
        const double now = clockNow(), gone = now - at;
        if (gone >= 0 && gone < 0.002) return;  // the same frame posed again
        at = now;
        const bool fresh = gone < 0 || gone > 0.3;
        const float dt = fresh ? 0.f : float(gone);
        used += (std::min(1.f, std::max(0.f, g_breathUsed.load(std::memory_order_relaxed))) - used) * (1.f - std::exp(-dt / 1.5f));
        phase += dt * (0.25f + 0.65f * used);  // 15 breaths a minute at rest, 54 out of breath
        phase -= std::floor(phase);
        auto fill = [](float p) {  // in a little quicker than out
            p -= std::floor(p);
            return 0.5f - 0.5f * std::cos(3.14159265f * (p < 0.42f ? p / 0.42f : 1.f + (p - 0.42f) / 0.58f));
        };
        air = fill(phase), airLate = fill(phase - 0.08f);
        if (!feet || fresh) { gap = gapNow, env *= 0.5f, sig *= 0.5f, side = waddle * sig; return; }
        // The foot going back under the body is the one that carries: the body leans over it.
        const float d = dt > 0 ? (gapNow - gap) / dt : 0.f;
        gap = gapNow;
        env = std::max(std::fabs(d), env * std::exp(-dt / 0.6f));
        if (!std::isfinite(env) || env > 40.f) env = 0;
        const float to = env > 0.4f ? -d / env * std::min(1.f, (env - 0.4f) / 0.6f) : 0.f;
        sig += (to - sig) * (1.f - std::exp(-dt / 0.08f));
        side = waddle * sig;
    }
};
// The lean as it is shown (0.32.1): eased into and out of, whatever the limp, the waddle and the posture ask for. Hair is simulated, so a
// sudden start, or a step after a slow frame, shook it. x: to the side, ahead; v: their speed.
struct Steady {
    float om = 14.f, cap = 0.013f;  // how quick, and the most in a frame (radians)
    double at = 0;
    float x[2] = {}, v[2] = {}, most = 0, slow = 0;  // most, slow: for the log, the largest step (radians) and the longest frame (seconds)
    void step(float side, float ahead) {
        const double now = clockNow(), gone = now - at;
        if (gone >= 0 && gone < 0.002) return;  // the same frame posed again
        at = now;
        const float to[2] = {side, ahead};
        if (gone < 0 || gone > 1.0) { for (int a = 0; a < 2; ++a) x[a] = to[a], v[a] = 0; return; }
        slow = std::max(slow, float(gone));
        const float dt = std::min(float(gone), 1.f / 15);  // a slow frame: no further than in a usual one
        for (int a = 0; a < 2; ++a) {
            const float far1 = x[a] - to[a], t = (v[a] + om * far1) * dt, e = std::exp(-om * dt), was = x[a];
            x[a] = to[a] + (far1 + t) * e, v[a] = (v[a] - om * t) * e;
            // never more than 0.75 degrees a frame: at 15 frames a second the hair was thrown about by every step of the waddle
            const float far3 = x[a] - was;
            if (std::fabs(far3) > cap) x[a] = was + (far3 > 0 ? cap : -cap), v[a] = std::min(60.f * cap, std::max(-60.f * cap, v[a]));
            if (!std::isfinite(x[a] + v[a])) x[a] = to[a], v[a] = 0;
            most = std::max(most, std::fabs(x[a] - was));
        }
    }
};
#include "seat.inc"
constexpr float kHipShare = 0.45f, kBackShare = 0.50f;  // of the waddle (0.41.0, from footage): the hips tilt, the back leans only half as far
std::atomic<float> g_rockSide{0.f}, g_rockFwd{0.f};  // momentum, stairs and sore feet: the torso rocking (0.38.0; move.inc), quicker than the lean's own pace
std::atomic<float> g_stance{0.f};                    // chafed: the legs further apart, each by this (radians)
// What a body lives by: breath, steps, the lean. One for the played body and one for each double of it (0.34.4): kept once, two bodies posed in
// turn took the lean's memory from each other and it went on twice. A new double starts as the played body is.
#include "steps.inc"
#include "shift.inc"
void quatMul(const float* a, const float* b, float* o);
float quatFar(const float* a, const float* b);
#include "watch.inc"
struct Life {
    Footfall falls;
    Shift shift;
    float legSig = 0;  // the weight over the left (-1) or right (1) leg: walking and shifting together
    Watch watch;
    uintptr_t skel = 0, ped = 0;
    Alive alive;
    Steady steady;
    LeanKeep keep;
    Steady rock;
    float shown[2] = {};   // the whole lean last shown: to the side, ahead
    Seat seat;
    Press press;
    int seatEpoch = -1; float seatV[3] = {};  // (the body's movement as the seat last felt it)
    int landSeen = -1; float chinDown = 0; double chinAt = -10;
    struct Leg { bool seen[5] = {}; float b[5][4] = {}, l[5][4] = {}, w = 0, roll = 0, yaw = 0; double at = -10; } leg;  // thighs, feet, pelvis
    LeanShare share;
    float by[4] = {0, 0, 0, 1}, base[4] = {0, 0, 0, 1}, gap = 0;  // (by, base, jumpAt: for Jumps)
    float upright = 1, sit = 0, spread = 0, rest = 0;  // (sit: 0-1; spread: as shown; rest: sitting or lying, for the arms, 0.73.78)
    double sitAt = -10;
    double jumpAt = 0, gapAt = -1, uprightAt = -10;
    std::atomic<float> waddle{0.f};  // a double's, by how it walks itself
    // gestures: what each arm does, how far into it, since when; and per bone the game's rotation and ours, last written
    struct Arm { float w = 0; int what = 0; double from = 0, began = 0, at = -10; bool seen[10] = {}; float b[10][4] = {}, l[10][4] = {};
        float sAt[3] = {}, sOut[3] = {}, sFin[3] = {}, sPole[3] = {}; int sWhat = -1;  // (0.50.3) the hand's place on the skin, eased, in the body's own frame
        float carry = 0; float shift = 0, out = 0, way = 0, lift = 0, bend[3] = {}, tugAt[3] = {}, tugOut[3] = {}, pole[3] = {}, shoulder[3] = {}; int fitWhat = 0; bool fits = false; bool fSeen[kFingers] = {}; float fb[kFingers][4] = {}, fl[kFingers][4] = {}; } arm[2];
    ArmShare worn[2];  // what is worn on each arm  // (carry: the walking arm's; f: the fingers)
};
constexpr int kLives = 8;
Life g_lives[kLives];
Life& mainLife() {  // the played body's
    for (Life& w : g_lives) if (w.skel && w.ped == g_main.ped) return w;
    static Life none;
    return none;
}
// Out of a resting idle (0.30.6): the played character's pose follows the game's with this lag (seconds; 0: none), so that an idle cut
// short goes over into standing instead of jumping there. What was last shown, by slot.
std::atomic<float> g_easeLag{0.f};
// The way into an idle (0.33.3). The game has none for some: the pose changes from one frame to the next. Such a jump, seen while
// g_wayIn is on, is shown as a movement of about a second. g_popMost: the largest change in a frame (degrees, the bones' average).
std::atomic<bool> g_wayIn{false};
std::atomic<float> g_popMost{0.f};
std::atomic<float> g_bodyTurn{1000.f};  // where the chest points, from where the game says the character faces (degrees, to the left); 1000: not known
constexpr float kPop = 14.f;
constexpr int kPopSlots = 256;
struct Pop { uintptr_t skel = 0; int n = 0; double at = 0, until = -1; float q[kPopSlots][4] = {}; } g_pop;
constexpr int kEaseSlots = 2048;
struct Ease { uintptr_t skel = 0; int n = 0; double at = 0; float p[kEaseSlots][7] = {}; } g_ease;
// One bone's rotation and place (d) brought from where it was shown (p) the share g of the way to where the game has it; kept in p.
// turnOnly: its place is left alone (bones whose place the physics and the clothes keep account of: eased as well, theirs would add up).
bool easeBone(float* d, float* p, float g, bool turnOnly) {
    const float n0 = d[0] * d[0] + d[1] * d[1] + d[2] * d[2] + d[3] * d[3];
    if (!(n0 > 0.98f && n0 < 1.02f) || !std::isfinite(d[4] + d[5] + d[6])) { memcpy(p, d, 28); return false; }
    const float same = d[0] * p[0] + d[1] * p[1] + d[2] * p[2] + d[3] * p[3] < 0 ? -1.f : 1.f;
    float v[7], len = 0;
    for (int a = 0; a < 4; ++a) v[a] = p[a] * same + (d[a] - p[a] * same) * g, len += v[a] * v[a];
    for (int a = 4; a < 7; ++a) v[a] = turnOnly ? d[a] : p[a] + (d[a] - p[a]) * g;
    len = std::sqrt(len);
    if (!(len > 0.05f) || !std::isfinite(v[4] + v[5] + v[6])) { memcpy(p, d, 28); return false; }
    for (int a = 0; a < 4; ++a) v[a] /= len;
    memcpy(d, v, 28), memcpy(p, v, 28);
    return true;
}
void quatMul(const float* a, const float* b, float* o) {  // a after b
    const float r[4] = {a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0],
                        a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3], a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2]};
    memcpy(o, r, 16);
}
float quatFar(const float* a, const float* b) {  // how far apart two rotations are (0: the same)
    return 1.f - std::fabs(a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3]);
}
// One step of the breasts' and butt's springs (as Kerosene's Body Shape bounce): to, where the animation has each. The chest (0, 1)
// also feels how the body moves and gravity (Feel).
constexpr float kBobMost = 0.05f;   // metres a breast or the butt may leave its place at 100 %
constexpr float kBobFar = 0.11f;    // and a chest's spring may stretch: a hard landing doesn't leave it banging for seconds
constexpr float kSwayGain = 2.5f;   // how much more of the torso's sideways speed a chest feels at Side Sway 100 %
void bobStep(Swing& w, const float to[kSprings][3], const bool has[kSprings], const float amt[kGroups], const float hz[kGroups], const float zeta[kGroups], const Feel& feel) {
    const double now = clockNow();
    const double gone = w.bLast ? now - double(w.bLast) * 1e-6 : 0;
    if (w.bLast && gone >= 0 && gone < 0.002) return;
    w.bLast = int64_t(now * 1e6);
    const bool fresh = gone <= 0 || gone > 0.25;
    const float g = std::min(float(gone), 1.f / 15);
    w.bDt = fresh ? 0.f : w.bDt <= 0 || g > 2.f * w.bDt || g < 0.5f * w.bDt ? g : w.bDt + (g - w.bDt) * 0.2f;
    // what the body's velocity and turning changed by since the last step, in the skeleton's space
    float dV[3] = {}, dW = 0;
    if (feel.on) {
        const int epoch = g_motion.epoch.load(std::memory_order_relaxed);
        float V[3];
        for (int a = 0; a < 3; ++a) V[a] = g_motion.v[a].load(std::memory_order_relaxed);
        const float W = g_motion.turn.load(std::memory_order_relaxed);
        if (w.mEpoch == epoch && !fresh) {
            const float d[3] = {V[0] - w.mV[0], V[1] - w.mV[1], V[2] - w.mV[2]};
            const float fx = g_motion.fwd[0].load(std::memory_order_relaxed), fy = g_motion.fwd[1].load(std::memory_order_relaxed);
            dV[0] = feel.side * (d[0] * fy - d[1] * fx), dV[1] = feel.side * (d[0] * fx + d[1] * fy), dV[2] = d[2], dW = W - w.mW;
            if (!std::isfinite(dV[0] + dV[1] + dV[2] + dW)) dV[0] = dV[1] = dV[2] = dW = 0;
        }
        w.mEpoch = epoch, w.mW = W;
        for (int a = 0; a < 3; ++a) w.mV[a] = V[a];
    } else w.mEpoch = -1;
    float hit[3] = {};
    const bool isHit = knocked(w.hitS, feel, hit);
    if (isHit) for (float& q : hit) q *= g_knock.rest.load(std::memory_order_relaxed);
    w.burstS = isHit ? std::max(w.burstS * std::exp(-w.bDt / 0.35f), hardness(hit)) : w.burstS * std::exp(-w.bDt / 0.35f);
    static const float kMom[kGroups] = {0, 0.5f, 0.35f, 0.3f}, kHit[kGroups] = {0.8f, 0.6f, 0.5f, 0.4f}, kMost[kGroups] = {kBobMost, kBobMost, 0.032f, 0.024f};
    for (int i = 0; i < kSprings; ++i) {
        float* x = w.bx[i];
        float* v = w.bv[i];
        const float* p = to[i];
        const int grp = i / 2;
        if (!has[i] || amt[grp] <= 0 || !std::isfinite(p[0] + p[1] + p[2])) {
            w.bOn[i] = false;
            for (float& o : w.bOff[i]) o = 0;
            continue;
        }
        const float d2 = (x[0] - p[0]) * (x[0] - p[0]) + (x[1] - p[1]) * (x[1] - p[1]) + (x[2] - p[2]) * (x[2] - p[2]);
        if (fresh || !w.bOn[i] || !(d2 < 0.09f)) {
            for (int a = 0; a < 3; ++a) x[a] = p[a], v[a] = 0, w.bp[i][a] = p[a], w.bpv[i][a] = 0;
            w.bOn[i] = true;
        }
        // More of it is heavier (0.42.0, from footage): slower to follow and sooner at rest, not bouncier.
        const float slow = grp < 2 ? 1.f / std::sqrt(1.f + (grp == 0 ? 0.45f : 0.30f) * feel.part) : 1.f, calm = grp < 2 ? 0.05f * feel.part : 0.f;
        // A buttock is firm while its leg carries and loose while it swings.
        const float load = grp == 1 ? (i % 2 ? 1.f : -1.f) * feel.carries : 0.f;
        const float wet = feel.on ? std::min(1.f, g_float.load(std::memory_order_relaxed)) : 0.f;
        const float om = 6.2831853f * hz[grp] * slow * (i % 2 ? 1.04f : 1.f) * (1.f + 0.15f * load) * (1.f - 0.50f * wet), k = om * om, c = 2.f * (zeta[grp] + calm + 0.04f * std::max(0.f, load) + 0.35f * wet) * om;  // the sides a little apart
        const int steps = std::max(1, int(std::ceil(w.bDt * 240.f)));
        const float h = w.bDt / steps;
        const bool chest = grp == 0;
        const float mom = chest ? feel.mom : feel.on ? kMom[grp] : 0.f, more = chest ? 1.f + 0.5f * mom : 1.f;  // momentum: more of the animation's own bounce too
        float kick[3] = {}, pull[3] = {};
        if (isHit) for (int a = 0; a < 3; ++a) v[a] += hit[a] * kHit[grp];
        {
            // left behind as the body speeds up, carried on as it stops; a turn moves a place off the middle sideways
            const float body[3] = {dV[0] - dW * p[1], dV[1] + dW * p[0], dV[2]};
            const float len = std::sqrt(body[0] * body[0] + body[1] * body[1] + body[2] * body[2]);
            const float less = mom / more * (len > 1.5f ? 1.5f / len : 1.f) / steps;
            for (int a = 0; a < 3; ++a) kick[a] = -body[a] * less;
        }
        if (grp == 1) {
            // Lifted as its leg takes the weight, sinking as it lets go; and the foot coming down goes through it.
            float& was = w.load[i % 2];
            for (int a = 0; a < 3; ++a) pull[a] += feel.up[a] * k * 0.009f * feel.part * load;
            if (!fresh && was < 0.f && load >= 0.f) for (int a = 0; a < 3; ++a) v[a] -= feel.up[a] * 0.20f * feel.part;
            was = load;
        }
        const float holds = feel.on && (grp == 1 || grp == 2) ? g_stick.load(std::memory_order_relaxed) : 0.f;
        if (holds > 0) for (int a = 0; a < 3; ++a) pull[a] -= k * holds * (grp == 1 ? 0.026f : 0.016f) * (a == 2 ? 1.f : 0.f);  // the seat doesn't let go yet
        if (chest) {
            // gravity: the shape is made for an upright torso, so only what a lean changes; above 100 % more of it at all times
            for (int a = 0; a < 3; ++a) pull[a] = kG / more * (1.f - wet) * (feel.grav * (feel.up[a] - (a == 2 ? 1.f : 0.f)) - (a == 2 ? std::max(0.f, feel.grav - 1.f) : 0.f));
            // the torso's twist and lean in the animation (0.30.2): what its place's speed changed by, across the torso, felt more than
            // the spring does by itself; up and down is left as it is
            if (w.bDt > 0) {
                float d[3], up = 0;
                for (int a = 0; a < 3; ++a) {
                    const float now = (p[a] - w.bp[i][a]) / w.bDt;
                    d[a] = now - w.bpv[i][a], w.bp[i][a] = p[a], w.bpv[i][a] = now, up += d[a] * feel.up[a];
                }
                float far2 = 0;
                for (int a = 0; a < 3; ++a) d[a] -= up * feel.up[a], far2 += d[a] * d[a];
                const float dl = std::sqrt(far2), part = std::isfinite(dl) ? kSwayGain * feel.sway / more * (dl > 1.f ? 1.f / dl : 1.f) / steps : 0.f;
                if (part > 0)
                    for (int a = 0; a < 3; ++a) kick[a] -= d[a] * part;
            }
        }
        if (wet > 0) {  // floating: each side on its own a little
            static const float kLift[kGroups] = {0.026f, 0.014f, 0.010f, 0.008f};
            const float t = float(std::fmod(now, 6283.0)) + 1.7f * float(i), by = k * g_float.load(std::memory_order_relaxed) * kLift[grp];
            pull[0] += by * 0.45f * std::sin(0.91f * t), pull[1] += by * 0.35f * std::sin(0.67f * t), pull[2] += by * (1.f + 0.35f * std::sin(1.23f * t));
        }
        for (int n = 0; n < steps && h > 0; ++n)
            for (int a = 0; a < 3; ++a) v[a] += (k * (p[a] - x[a]) - c * v[a] + pull[a]) * h + kick[a], x[a] += v[a] * h;
        float o[3] = {x[0] - p[0], x[1] - p[1], x[2] - p[2]};
        float len = std::sqrt(o[0] * o[0] + o[1] * o[1] + o[2] * o[2]);
        if (!std::isfinite(len)) { w.bOn[i] = false, o[0] = o[1] = o[2] = 0; }
        if (std::isfinite(len) && len > kBobFar) {
            const float out = (v[0] * o[0] + v[1] * o[1] + v[2] * o[2]) / len;
            for (int a = 0; a < 3; ++a) {
                if (out > 0) v[a] -= out * o[a] / len;
                o[a] *= kBobFar / len, x[a] = p[a] + o[a];
            }
            len = kBobFar;
        }
        if (grp < 2) {
            // Soft weight hangs: it goes down easier than up, and the body is behind it: not far into that (0.42.0).
            const float along = o[0] * feel.up[0] + o[1] * feel.up[1] + o[2] * feel.up[2], by = along * (along > 0 ? -0.25f : 0.12f);
            float out[3] = {-feel.up[1] * feel.up[0], 1.f - feel.up[1] * feel.up[1], -feel.up[1] * feel.up[2]};
            const float ol = std::sqrt(out[0] * out[0] + out[1] * out[1] + out[2] * out[2]), s = ol > 0.1f ? (chest ? 1.f : -1.f) * feel.side / ol : 0.f;
            const float in = std::min(0.f, (o[0] * out[0] + o[1] * out[1] + o[2] * out[2]) * s);
            for (int a = 0; a < 3; ++a) o[a] += feel.up[a] * by - 0.45f * in * out[a] * s;
            len = std::sqrt(o[0] * o[0] + o[1] * o[1] + o[2] * o[2]);
        }
        const float lim = (chest ? kBobMost * (1.f + 0.4f * mom) : kMost[grp]) * (1.f + 1.0f * w.burstS);
        auto soft = [&](float l, float most) { return l > 1e-6f && std::isfinite(l) ? most * std::tanh(l * more / most) / l : 1.f; };
        if (chest && feel.sway > 0) {
            // Along the torso and across it, each with a limit of its own: with one for both, the bounce of a run took all of it and
            // nothing was left to go sideways (0.30.1: 4.5 cm at every step).
            const float along = o[0] * feel.up[0] + o[1] * feel.up[1] + o[2] * feel.up[2];
            float q[3];
            for (int a = 0; a < 3; ++a) q[a] = o[a] - along * feel.up[a];
            const float l1 = soft(std::fabs(along), lim), l2 = soft(std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]), lim * (1.f + 0.3f * feel.sway));
            for (int a = 0; a < 3; ++a) w.bOff[i][a] = (along * feel.up[a] * l1 + q[a] * l2) * amt[grp];
            holdIn(w.bOff[i], 0.15f);
            continue;
        }
        const float less = soft(len, lim);
        for (int a = 0; a < 3; ++a) w.bOff[i][a] = o[a] * less * amt[grp];
        holdIn(w.bOff[i], 0.15f);
    }
    // Two large breasts lie against each other: where they would go into one another they push instead, and move as one (0.42.0).
    if (w.bOn[0] && w.bOn[1]) {
        float d[3] = {to[1][0] - to[0][0], to[1][1] - to[0][1], to[1][2] - to[0][2]};
        const float l = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        if (l > 0.03f && l < 0.6f) {
            float near_ = 0;
            for (int a = 0; a < 3; ++a) d[a] /= l, near_ += (w.bOff[1][a] - w.bOff[0][a]) * d[a];
            if (near_ < 0 && std::isfinite(near_)) for (int a = 0; a < 3; ++a) w.bOff[0][a] += 0.35f * near_ * d[a], w.bOff[1][a] -= 0.35f * near_ * d[a];
        }
    }
}

// How far out each upper arm has to be for the arm to clear hip, butt and thigh now, from the bones' places the routine has just made: in
// the clavicle's space, from the shoulder. The body's surface (kRing) is cut where the arm is, front to back, and the angle to the cut
// compared with the arm's own at the same distance. The upper arm's angle itself doesn't come into it, so an arm already pushed gives the same.
constexpr float kForeThick = 0.042f, kWristThick = 0.025f;  // half of the forearm below the elbow; half of the wrist, and of the hand (metres)
// An arm whose elbow, forearm and hand are all this much further from hip, butt and thigh than the push would keep them (metres) is far
// from them: as when aiming. Its push is dropped at once, not eased off, and nothing is done to it until it comes near again.
constexpr float kHipFar = 0.12f;
template <class At> void hipAngles(const SkelSet& k, const float* obj, At slotNow, Swing& w) {
    const double now = clockNow(), gone = w.hipLast ? now - double(w.hipLast) * 1e-6 : 1;
    if (gone >= 0 && gone < 0.002) return;
    w.hipLast = int64_t(now * 1e6);
    for (int s = 0; s < 2; ++s) {
        const SkelSet::Side& h = k.hips[s];
        const float g = s == 0 ? 1.f : -1.f;
        float want = -90.f;
        bool away = false;
        int at[4], by[kRingBones];
        bool ok = h.ok && k.ring;
        for (int i = 0; i < 4 && ok; ++i) at[i] = slotNow(h.arm[i]), ok = at[i] >= 0;
        for (int i = 0; i < kRingBones && ok; ++i) by[i] = h.by[i] < 0 ? -1 : slotNow(h.by[i]), ok = h.by[i] < 0 || by[i] >= 0;
        if (!ok && h.ok && gone <= 0.25) continue;  // (the light skeleton, far off: as it was)
        if (ok) {
            const float* S = obj + size_t(at[0]) * 12 + 4;
            const float* c = obj + size_t(at[3]) * 12;
            const float back[4] = {-c[0], -c[1], -c[2], c[3]};
            auto seen = [&](const float* p, float* v) { const float d[3] = {p[0] - S[0], p[1] - S[1], p[2] - S[2]}; rotate(back, d, v); };
            auto far_ = [](const float* v) { return std::sqrt(v[0] * v[0] + v[2] * v[2]); };
            auto angle = [&](const float* v) { return std::atan2(v[0], g * v[2]) / kDeg; };
            float E[3], H[3], P[kRings][kRingPoints][3];
            seen(obj + size_t(at[1]) * 12 + 4, E), seen(obj + size_t(at[2]) * 12 + 4, H);
            for (int r = 0; r < kRings; ++r)
                for (int i = 0; i < kRingPoints; ++i) {
                    float p[3] = {};
                    for (int b = 0; b < kRingShares; ++b) {
                        const auto& a = k.ring[r][i].by[b];
                        if (!a.share) continue;
                        const float* o = obj + size_t(by[a.bone]) * 12;
                        const float v[3] = {h.at[r][i][b][0] * o[8], h.at[r][i][b][1] * o[9], h.at[r][i][b][2] * o[10]};
                        float q[3];
                        rotate(o, v, q);
                        for (int x = 0; x < 3; ++x) p[x] += (q[x] + o[4 + x]) * a.share * 0.01f;
                    }
                    seen(p, P[r][i]);
                }
            const float up = angle(E), lu = std::sqrt(E[0] * E[0] + E[1] * E[1] + E[2] * E[2]), D[3] = {H[0] - E[0], H[1] - E[1], H[2] - E[2]}, lf = std::sqrt(D[0] * D[0] + D[1] * D[1] + D[2] * D[2]);
            const bool arm = lu > 0.05f && lf > 0.05f;
            if (arm) {  // the nearest the elbow, the forearm and the hand come to the surface
                float near2 = 1e9f;
                for (int j = -1; j < 8; ++j) {
                    const float t = j < 0 ? 0.f : 0.1f + j * 0.18f, A[3] = {E[0] + D[0] * t, E[1] + D[1] * t, E[2] + D[2] * t};
                    for (int r = 0; r < kRings; ++r)
                        for (int i = 0; i < kRingPoints; ++i) {
                            const float* p = P[r][i];
                            near2 = std::min(near2, (A[0] - p[0]) * (A[0] - p[0]) + (A[1] - p[1]) * (A[1] - p[1]) + (A[2] - p[2]) * (A[2] - p[2]));
                        }
                }
                away = std::isfinite(near2) && std::sqrt(near2) > kForeThick + std::max(0.f, k.gap) + kHipFar;
            }
            const float bend = arm ? std::acos(std::min(1.f, std::max(-1.f, (E[0] * D[0] + E[1] * D[1] + E[2] * D[2]) / (lu * lf)))) / kDeg : 0, fwd = arm ? std::asin(std::min(1.f, std::fabs(E[1]) / lu)) / kDeg : 0;
            for (int j = 0; j < 8 && arm && !away; ++j) {  // along the forearm and the hand, to the fingers
                const float t = 0.1f + j * 0.18f, A[3] = {E[0] + D[0] * t, E[1] + D[1] * t, E[2] + D[2] * t}, r = far_(A);
                if (!(r > 0.1f)) continue;
                const float own = angle(A) - up, thick = kForeThick + (kWristThick - kForeThick) * std::min(1.f, t);
                float side = 0, most = -90.f;  // where the side of the body is, front to back; what this place of the arm needs
                bool met = false;
                for (int n = -2; n <= 2; ++n) {  // the arm is thick: what's a little before and behind it counts as well, less
                    const float dy = n * 0.4f * thick, y = A[1] + dy, clear = std::sqrt(thick * thick - dy * dy) + k.gap;
                    float was[3] = {};
                    bool had = false;
                    for (int l = 0; l < kRings; ++l) {
                        float cut[3] = {-10.f, y, 0};
                        for (int i = 0; i + 1 < kRingPoints; ++i) {
                            const float *a = P[l][i], *b = P[l][i + 1], d = b[1] - a[1];
                            if ((a[1] - y) * (b[1] - y) > 0) continue;
                            const float m = std::fabs(d) > 1e-5f ? (y - a[1]) / d : 0.f, x = a[0] + (b[0] - a[0]) * m;
                            if (x > cut[0]) cut[0] = x, cut[2] = a[2] + (b[2] - a[2]) * m;
                        }
                        if (cut[0] < -9.f) { had = false; continue; }  // the body doesn't reach there
                        if (had) {
                            const float r0 = far_(was), r1 = far_(cut);
                            if ((r0 - r) * (r1 - r) <= 0) {
                                const float m = std::fabs(r1 - r0) > 1e-5f ? (r - r0) / (r1 - r0) : 0.f, X[3] = {was[0] + (cut[0] - was[0]) * m, y, was[2] + (cut[2] - was[2]) * m};
                                const float a = angle(X) + std::asin(std::min(1.f, std::max(-1.f, clear / r))) / kDeg - own;
                                if (std::isfinite(a) && a > most) most = a, side = 0.5f * (P[l][3][1] + P[l - 1][3][1]), met = true;
                            }
                        }
                        memcpy(was, cut, sizeof was), had = true;
                    }
                }
                if (!met) continue;
                // Reaching far forward or back: less, then nothing. Bent: the same, for a hand before the body (held, on the belly, in a pocket)
                // sooner than for one at its side or behind it, which has no business in the butt.
                const float behind = std::min(1.f, std::max(0.f, (A[1] - side + 0.06f) / 0.06f));
                const float f = fade(fwd, 35.f, 75.f) * fade(bend, kHipBend + 35.f * behind, kHipNoBend + 45.f * behind);
                want = std::max(want, std::max(-89.f, std::min(55.f, most) - (1.f - f) * kArmFades));
            }
        }
        // out at once when a hip comes, back more slowly
        const float slow = want > w.hip[s] ? 0.08f : 0.16f;
        if (away || gone > 0.25 || gone < 0) w.hip[s] = want;
        else if (w.hip[s] < want - kArmFades) w.hip[s] = want - kArmFades;  // (from nowhere near: eased in from there)
        else w.hip[s] += std::min(140.f * float(gone), std::max(-60.f * float(gone), (want - w.hip[s]) * (1.f - std::exp(-float(gone) / slow))));  // degrees a second at most
    }
}

// The mod's own shape onto the bones (0.34.0).
constexpr float kBallBase = 0.35f, kBallTip = 0.8f;  // how much of what the game has them ahead is drawn in: the whole breast, its tip
// (0.73.28) For the log: the played body's upper and lower breast bones (left top, left bottom, right top, right bottom), and what the last pose
// had there: the game's place and size, and what the mod wrote (the place, the size). The pose writes, the script thread reads.
std::atomic<int> g_brBone[4] = {-1, -1, -1, -1};
std::atomic<double> g_brAskAt{-1};  // (when what the mod asks of them changed: the tick tells what the pose had 3 s later)
std::atomic<float> g_brGame[4][6], g_brOurs[4][6];
std::atomic<uint32_t> g_brPoses[4];
template <class F> bool shapeBones(SkelSet& k, uintptr_t buf, F slotNow) {
    Swing* w = k.swing;
    if (w && ((k.round > 0 && k.rounder && k.rounder->ok) || (k.bround > 0 && k.brounder && k.brounder->ok) || ((k.cover || k.butt || k.nbf) && k.nr)) && k.skin) {
        const double now = clockNow(), gone = now - w->wayAt;
        if (gone < 0 || gone > 0.06) {
            // where the game's shape has the skin of the left hip now, as if she stood at rest: the bones' own places and sizes, not their turns
            float o[kChain][10], by[kRingBones][10], out[kRings][kRingPoints] = {}, above[kRingPoints] = {};
            bool ok = true;
            for (int i = 0; i < k.nr && ok; ++i) {
                const Rest& r = k.r[i];
                const int slot = slotNow(r.bone);
                if (slot < 0) { ok = false; break; }
                const float* d = reinterpret_cast<const float*>(buf + size_t(slot) * 48);
                const bool live = r.up >= 0;  // (the chain ends at the skeleton's own bones, which stay at rest)
                const float *t = live ? d + 4 : r.l + 4, *s = live ? d + 8 : r.l + 8;
                if (r.up < 0) { memcpy(o[i], r.l, 28), o[i][7] = o[i][8] = o[i][9] = 1.f; }
                else {
                    const float *p = o[r.up], *q = r.l;
                    o[i][0] = p[3] * q[0] + p[0] * q[3] + p[1] * q[2] - p[2] * q[1], o[i][1] = p[3] * q[1] - p[0] * q[2] + p[1] * q[3] + p[2] * q[0];
                    o[i][2] = p[3] * q[2] + p[0] * q[1] - p[1] * q[0] + p[2] * q[3], o[i][3] = p[3] * q[3] - p[0] * q[0] - p[1] * q[1] - p[2] * q[2];
                    const float in[3] = {t[0] * p[7], t[1] * p[8], t[2] * p[9]};
                    rotate(p, in, o[i] + 4);
                    for (int a = 0; a < 3; ++a) o[i][4 + a] += p[4 + a], o[i][7 + a] = p[7 + a] * s[a];
                }
                for (float f : o[i]) ok = ok && std::isfinite(f);
                if (r.ring >= 0) memcpy(by[r.ring], o[i], sizeof by[0]);
            }
            float to[shape::kNW] = {}, bto[shape::kBNW] = {};
            if (ok) {
                static const int kAbove[2] = {shape::ringBone("bm_l_spine0"), shape::ringBone("bm_l_spine1")};
                for (int r = 0; r <= kRings; ++r)
                    for (int c = 0; c < kRingPoints; ++c) {
                        const RingPoint& q = k.skin[r ? r - 1 : 0][c];
                        float p[3] = {};
                        for (int b = 0; b < (r ? kRingShares : 2); ++b) {
                            const int bone = r ? q.by[b].bone : kAbove[b];
                            const float share = r ? q.by[b].share * 0.01f : 0.5f;
                            if (share <= 0) continue;
                            const float *m = by[bone], *v = k.skinAt[r][c][b], in[3] = {v[0] * m[7], v[1] * m[8], v[2] * m[9]};
                            float g[3];
                            rotate(m, in, g);
                            for (int a = 0; a < 3; ++a) p[a] += (g[a] + m[4 + a]) * share;
                        }
                        float n[2];
                        shape::outward(q, n);
                        (r ? out[r - 1][c] : above[c]) = (p[0] - q.at[0] * 0.001f) * n[0] + (p[1] - q.at[1] * 0.001f) * n[1];
                    }
                memcpy(w->skinOut, out, sizeof out), w->skinSeen = true;
                if (k.round > 0 && k.rounder && k.rounder->ok) k.rounder->solve(out, above, to);
                if (k.bround > 0 && k.brounder && k.brounder->ok) k.brounder->solve(out, above, bto);
                // the helpers move a little with every step: the mean over a second is the shape
                const float part = w->wayAt == 0 || gone > 1.0 || gone < 0 ? 1.f : 1.f - std::exp(-float(gone) / 1.0f);
                for (int u = 0; u < shape::kNW; ++u) w->way[u] += (to[u] - w->way[u]) * part;
                for (int u = 0; u < shape::kBNW; ++u) w->bway[u] += (bto[u] - w->bway[u]) * part;
                w->wayAt = now;
                if (k.played) {
                    float edge = 0;
                    for (int r = 0; r < kRings; ++r) edge = std::max(edge, out[r][3]);
                    g_hipOut.store(edge, std::memory_order_relaxed), g_hipIn.store(w->way[0] * k.round, std::memory_order_relaxed);
                }
            }
        }
    }
    bool wrote = false;
    const float follow[2] = {g_followHips.load(std::memory_order_relaxed), g_followChest.load(std::memory_order_relaxed)};
    float size[kShps][kPulls][3], press[kShps][kPulls][3], drawn[kShps][kPulls];  // (the game's sizes, before ours are written)
    for (int i = 0; i < k.nx; ++i)
        for (int p = 0; p < k.x[i].np; ++p) {
            const int slot = slotNow(k.x[i].pull[p].bone);
            for (int a = 0; a < 3; ++a) {
                const float s = slot < 0 ? 1.f : reinterpret_cast<const float*>(buf + size_t(slot) * 48)[8 + a];
                size[i][p][a] = std::isfinite(s) ? std::min(2.5f, std::max(0.4f, s)) : 1.f;
            }
            const Pull& u = k.x[i].pull[p];
            drawn[i][p] = 0, press[i][p][0] = press[i][p][1] = press[i][p][2] = 1.f;
            if (u.ball > 0 && slot >= 0) {
                const float* d = reinterpret_cast<const float*>(buf + size_t(slot) * 48);
                shape::ballSize(size[i][p], u.ball, press[i][p]);
                drawn[i][p] = shape::ballIn((d[4] - u.rest[0]) * u.out[0] + (d[5] - u.rest[1]) * u.out[1] + (d[6] - u.rest[2]) * u.out[2], u.ball, kBallBase);
            }
        }
    const int probe = k.played ? g_probe.load(std::memory_order_relaxed) : -2;
    for (int i = 0; i < k.nx; ++i) {
        Shp& e = k.x[i];
        const int slot = slotNow(e.bone);
        if (slot < 0) continue;
        float* d = reinterpret_cast<float*>(buf + size_t(slot) * 48);
        const float much = e.own ? 1.f : follow[e.chest];
        float v[3] = {d[4] + e.T[0] * much + e.R[0], d[5] + e.T[1] * much + e.R[1], d[6] + e.T[2] * much + e.R[2]};
        if (e.rsUp >= 0) for (int a = 0; a < 3; ++a) v[a] += e.Rs[a] * e.rsK[a];  // (0.73.24) Lower Sternum, in the parent's own units (pose())
        for (int p = 0; p < e.np; ++p)
            for (int b = 0; b < 3; ++b)
                for (int a = 0; a < 3; ++a) v[a] += (e.pull[p].by[b][a] * press[i][p][b] + e.pull[p].raw[b][a] * (press[i][p][b] - 1.f)) * size[i][p][b] * much;
        for (int p = 0; p < e.np; ++p) if (drawn[i][p] > 0) for (int a = 0; a < 3; ++a) v[a] += e.pull[p].in[a] * drawn[i][p] * much;
        if (e.in > 0) {  // the ball: less far ahead than the game has it (y: the way back)
            const float in = shape::ballIn(-((d[4] - e.rest[0]) * e.y[0] + (d[5] - e.rest[1]) * e.y[1] + (d[6] - e.rest[2]) * e.y[2]), e.ball, e.in);
            for (int a = 0; a < 3; ++a) v[a] += e.y[a] * in;
        }
        if (e.nf && w && w->skinSeen && e.bt > 0) {  // (0.73.8) Butt Follow: out as far as the skin under it has come, and 4 mm (100 %); 200 %: 3 cm more
            float skin = 0, now = 0;
            for (int f = 0; f < e.nf; ++f) skin += e.fw[f] * w->skinOut[e.fr[f]][e.fc[f]];
            for (int a = 0; a < 3; ++a) now += (d[4 + a] - e.loc0[a]) * e.nOut[a];  // (0.73.9: from the game's own place, so Room in Clothes rows add on top of it)
            e.skin = std::isfinite(skin) ? std::max(0.f, skin) : 0.f;  // (0.73.14, for Cloth Follows Body)
            const float base = std::max(0.f, skin) + 0.004f, to = (e.bt <= 1.f ? e.bt * base : base + (e.bt - 1.f) * 0.03f) * e.bf;
            const float want = std::isfinite(skin + now + to) ? std::min(0.15f, std::max(0.f, to - now)) : 0.f;
            e.cov += (want - e.cov) * 0.25f;  // (eased: no jump in a frame)
            for (int a = 0; a < 3; ++a) v[a] += e.nOut[a] * e.cov;
            if (k.played) {
                if (skin > g_buttSkin.load(std::memory_order_relaxed)) g_buttSkin.store(skin, std::memory_order_relaxed);
                if (e.cov > g_buttOut.load(std::memory_order_relaxed)) g_buttOut.store(e.cov, std::memory_order_relaxed);
            }
        } else if (e.nf && w && w->skinSeen) {  // (0.71.9) Clothes Cover Belly: out as far as the skin below has come, and a little more
            float skin = 0, now = 0;
            for (int f = 0; f < e.nf; ++f) skin += e.fw[f] * w->skinOut[e.fr[f]][e.fc[f]];
            for (int a = 0; a < 3; ++a) now += (d[4 + a] - e.loc0[a]) * e.nOut[a];
            // (0.71.10) the slider: how far out they sit, against how far the skin has come out (100: as far, and 4 mm)
            const float want = std::isfinite(skin + now) ? std::min(0.08f, std::max(0.f, std::max(0.f, skin) * g_cover.load(std::memory_order_relaxed) + 0.004f - now)) : 0.f;
            e.cov += (want - e.cov) * 0.25f;
            for (int a = 0; a < 3; ++a) v[a] += e.nOut[a] * e.cov;
            if (k.played && e.cov > g_covered.load(std::memory_order_relaxed)) g_covered.store(e.cov, std::memory_order_relaxed), g_coverSkin.store(skin), g_coverNow.store(now);
        }
        if (e.round && w && (k.round > 0 || k.bround > 0)) {
            float go[2] = {};
            for (int u = 0; u < shape::kNW; ++u) go[shape::kWays[u].axis] += e.rc[u] * w->way[u] * k.round;
            for (int u = 0; u < shape::kBNW; ++u) go[shape::kBWays[u].axis] += e.brc[u] * w->bway[u] * k.bround;
            for (int a = 0; a < 3; ++a) v[a] += e.x[a] * go[0] + e.y[a] * go[1];
        }
        if (e.pn >= 0 && (probe == -1 || probe == e.pn)) for (int a = 0; a < 3; ++a) v[a] += e.pv[a] * 0.10f;  // (0.73.11) the test: 10 cm straight back
        float far2 = (v[0] - d[4]) * (v[0] - d[4]) + (v[1] - d[5]) * (v[1] - d[5]) + (v[2] - d[6]) * (v[2] - d[6]);
        if (far2 >= 0.0361f && std::isfinite(far2)) {  // (0.73.8) past 19 cm: held at 19, not dropped (it snapped back to the game's place)
            const float by = 0.19f / std::sqrt(far2);
            for (int a = 0; a < 3; ++a) v[a] = d[4 + a] + (v[a] - d[4 + a]) * by;
            far2 = 0.0361f * 0.999f;
        }
        int br = -1;  // (0.73.28) one of the breasts' upper or lower bones: the game's place and size, before ours
        if (k.played) for (int j = 0; j < 4 && br < 0; ++j) if (g_brBone[j].load(std::memory_order_relaxed) == e.bone) br = j;
        if (br >= 0) for (int a = 0; a < 6; ++a) g_brGame[br][a].store(d[a < 3 ? 4 + a : 5 + a], std::memory_order_relaxed);
        if (far2 < 0.04f && far2 > 1e-10f) memcpy(e.t.b, d + 4, 12), e.t.put(d + 4, v), wrote = true;
        if (e.larger || e.ball > 0) {
            float by[3];
            shape::ballSize(d + 8, e.ball, by);
            const float s[3] = {d[8] * by[0] * (1.f + e.ds[0] * much), d[9] * by[1] * (1.f + e.ds[1] * much), d[10] * by[2] * (1.f + e.ds[2] * much)};
            if (std::isfinite(s[0] + s[1] + s[2])) memcpy(e.s.b, d + 8, 12), e.s.put(d + 8, s), wrote = true;
        }
        if (br >= 0) {
            for (int a = 0; a < 6; ++a) g_brOurs[br][a].store(d[a < 3 ? 4 + a : 5 + a], std::memory_order_relaxed);
            g_brPoses[br].fetch_add(1, std::memory_order_relaxed);
        }
        if (e.turned) {
            const float *p = e.q, q[4] = {d[0], d[1], d[2], d[3]};
            const float o[4] = {p[3] * q[0] + p[0] * q[3] + p[1] * q[2] - p[2] * q[1], p[3] * q[1] - p[0] * q[2] + p[1] * q[3] + p[2] * q[0],
                                p[3] * q[2] + p[0] * q[1] - p[1] * q[0] + p[2] * q[3], p[3] * q[3] - p[0] * q[0] - p[1] * q[1] - p[2] * q[2]};
            if (std::isfinite(o[0] + o[1] + o[2] + o[3])) memcpy(e.qb, q, 16), memcpy(d, o, 16), memcpy(e.ql, o, 16), e.qseen = true, wrote = true;
        }
    }
    return wrote;
}
void quatMul(const float* a, const float* b, float* o);
std::atomic<bool> g_handsFit{true};  // hands lie on the surface as it is (touch.inc)
std::atomic<int> g_fitSays{0};       // for the log: which gesture was laid on it last, then (1/10 mm, degrees) what came of it
std::atomic<int> g_fitHow[6];
std::atomic<float> g_wrist{0.f};     // degrees
std::atomic<float> g_lapAmt{0.f}, g_giveAmt{0.f};    // soft parts pressing on each other (press.inc): the belly on the thighs, flesh under a hand (1: 100 %)
std::string g_roomChestLine;  // (0.73.76) for the log: the chest bones of the worn tops, their rest place and how far the rows move them
std::atomic<float> g_foreAmt{0.f}, g_foreMost[2] = {};  // (0.73.74) Arms Into the Belly; how deep the upper arm and the forearm were in, for the log
std::atomic<float> g_armChest{0.f}, g_armChestMost{0.f}, g_sideAmt{0.f}, g_chestOn{0.f}, g_legsAmt{0.f}, g_wallAmt{0.f};  // 0.46.0: arms at the sides, breasts on the belly, thighs together, the belly against things
std::atomic<float> g_wallGap3[3] = {9.f, 9.f, 9.f}; std::atomic<int64_t> g_wallSeen{0};       // what is straight ahead: how far, and when that was last looked at
std::atomic<bool> g_fallFeet{false};
std::atomic<float> g_bounce{1.f};  // (0.61.0) how far all of it swings, on top of the stage's own
// (0.65.0) Physics by Stage: how the swing grows from Chubby 1 to Max. 0: in a straight line (Chubby 4 had 40 % of Max's);
// above, the lower stages get more and Max stays as it is: the share is part^(1/(1+c)), so at 1 Chubby 4 has 63 %, at 2 74 %.
std::atomic<float> g_curve{1.f};
float curveBy(float part) {  // what the swing of a body this far along is multiplied by
    const float c = g_curve.load(std::memory_order_relaxed), p = std::min(1.f, part);
    if (!(p > 0.001f) || !(c > 0)) return 1.f;
    const float by = std::pow(p, 1.f / (1.f + c)) / p;
    return std::isfinite(by) ? by : 1.f;
}
std::atomic<float> g_fallAmt{0.f}, g_fallMost[2] = {}; // (0.60.0) falling with gravity: the slider; for the log: belly, chest
std::atomic<float> g_girth[2][4] = {};  // (0.60.0) Jason, Lucia: round the chest, the waist, the belly and the hips, standing (metres)
// A tape round a cross-section: it bridges hollows, so it is as long as the middle of how far the shape reaches, all round, times two pi.
constexpr int kTapeWays = 32;
struct TapeWay { float x[kTapeWays], y[kTapeWays], sx[arms::kTouchTurn], sy[arms::kTouchTurn]; TapeWay() { for (int i = 0; i < kTapeWays; ++i) x[i] = std::sin(6.28318531f * i / kTapeWays), y[i] = std::cos(6.28318531f * i / kTapeWays); for (int i = 0; i < arms::kTouchTurn; ++i) sx[i] = std::sin(6.28318531f * i / arms::kTouchTurn), sy[i] = std::cos(6.28318531f * i / arms::kTouchTurn); } };
const TapeWay& tapeWay() { static const TapeWay w; return w; }
float tapeRound(const arms::Surface& s, float h) {
    const TapeWay& w = tapeWay();
    float px[arms::kTouchTurn], py[arms::kTouchTurn], sum = 0;
    for (int i = 0; i < arms::kTouchTurn; ++i) { const float d = s.out(6.28318531f * i / arms::kTouchTurn, h); px[i] = d * w.sx[i], py[i] = d * w.sy[i]; }
    for (int t = 0; t < kTapeWays; ++t) { float far2 = -9.f; for (int i = 0; i < arms::kTouchTurn; ++i) far2 = std::max(far2, px[i] * w.x[t] + py[i] * w.y[t]); sum += far2; }
    return sum * 6.28318531f / kTapeWays;
}
// The chest: the ribs from the body just above the waist (no more of them is measured), and two round breasts. c: right, ahead; r: how large; none: r 0
float tapeChest(const arms::Surface& s, int who, const float c[2][2], const float* r) {
    const TapeWay& w = tapeWay();
    const float side = std::max(who ? 0.125f : 0.155f, 0.90f * 0.5f * (s.out(1.5708f, 0.115f) + s.out(-1.5708f, 0.115f))), back = std::max(who ? 0.090f : 0.110f, 0.90f * s.out(3.14159f, 0.115f)), front = std::max(who ? 0.090f : 0.115f, 0.80f * s.out(0.f, 0.115f));
    float sum = 0;
    for (int t = 0; t < kTapeWays; ++t) {
        const float deep = w.y[t] > 0 ? front : back;
        float far2 = std::sqrt(side * side * w.x[t] * w.x[t] + deep * deep * w.y[t] * w.y[t]);
        for (int i = 0; i < 2; ++i) if (r[i] > 0) far2 = std::max(far2, c[i][0] * w.x[t] + c[i][1] * w.y[t] + r[i]);
        sum += far2;
    }
    return sum * 6.28318531f / kTapeWays;
}
double g_tapeAt[2] = {-10, -10};  // when last (the pose's own)
void tapeKeep(int who, int what, float v) { std::atomic<float>& g = g_girth[who][what]; const float had = g.load(std::memory_order_relaxed); if (std::isfinite(v) && v > 0.3f && v < 4.f) g.store(had > 0 && std::fabs(v - had) < 0.15f ? had + (v - had) * 0.35f : v, std::memory_order_relaxed); }
std::atomic<float> g_backAmt{0.f}, g_lieAmt{0.f}, g_wheelAmt{0.f}, g_peopleAmt{0.f}, g_foldAmt{0.f};  // 0.47.0: seats and walls behind and beside, lying, the steering wheel, people, the crease
std::atomic<float> g_sideGap[3] = {9.f, 9.f, 9.f}; std::atomic<int64_t> g_sideSeen[3] = {};             // behind, left, right
std::atomic<int> g_rideKind{0};                                                                       // 0 none, 1 a seat with a back, 2 at its wheel
std::atomic<float> g_who[2][2] = {{9.f, 9.f}, {9.f, 9.f}}; std::atomic<int64_t> g_whoSeen{0};             // the two nearest people: right and ahead of her
std::atomic<float> g_pelvisUp{0.f}, g_frontReach{0.f}, g_frontGap{9.f};                               // for the rays and the log
std::atomic<float> g_shelfR{0.f}, g_shelfHalf{0.06f}, g_shelfAt[3] = {}, g_shelfTip{0.f}, g_sip{0.f}, g_grabbed{0.f}, g_grabAt[3] = {};  // the belly as a shelf (0.48.0): how thick the thing is (0: none), half its height;
std::atomic<float> g_shelfFall{0.f};  // how steep it is there
std::atomic<int> g_shelfNo{0}, g_shelfKind{0};  // (No: why there is no place: 1 no surface, 2 leans too far, 4 no belly that shows, 5 doesn't sit)
 std::atomic<int64_t> g_shelfSeen{0};  // its middle (the skeleton's space), how far it leans; 0-1 on its way to the mouth; how far the hand is there, and where it holds it
std::atomic<float> g_deskN[2] = {}, g_deskAt{9.f}, g_deskTop{0.f}, g_deskMost{0.f}, g_deskLeant{0.f}, g_backLean{0.f}, g_chestUp{0.40f}; std::atomic<int64_t> g_deskSeen{0};
// (0.52.0) a counter, table or wall near the chest: the level way into it, where it begins and how high it is, from the body's middle; how far it pressed; how far they lean back (radians)
std::atomic<float> g_hipTurn{0.f}, g_landHard{0.f}, g_hangAmt{0.f}, g_reachOut{0.f}, g_capNow{0.f}, g_chinDown{0.f};  // 0.51.0: the hips turned in a doorway; a landing; soft upper arms; the belly from the middle of the body; the body's radius we ask for (0: the game's); looking down
std::atomic<int> g_landings{0}, g_chinWho{-1};
std::atomic<bool> g_chinOn{false};
std::atomic<int> g_chinBy{100};  // (0.73.67) Double Chin Strength, percent (the user: "very subtle. And needs a slider"); 100 = as before
std::atomic<float> g_doorTuck{0.f}, g_torsoTurn{0.f};                  // a narrow way: how tight (0-1); the torso turned to the left (radians)
std::atomic<float> g_pressMore[6] = {};  // for the log: seat or wall behind, sides, ground, wheel, people, crease
std::atomic<float> g_pressMost[4] = {};  // for the log: the furthest of each (metres)
std::atomic<float> g_lapMost{0.f}, g_giveMost{0.f};  // for the log: the furthest (metres)
// The surface of now: the skin's bones worked out from what the game and the mod have just written, then every point of the rings.
template <class SlotNow> bool surfaceNow(const arms::TouchRig& t, uintptr_t buf, int n, SlotNow slotNow, const arms::Frame& f, const float* pelvis, arms::Surface& s, float (*points)[arms::kTouchCols][3] = nullptr) {
    s.ok = false;
    if (!t.ok) return false;
    float o[arms::kTouchBones][10];
    for (int i = 0; i < t.nb; ++i) {
        const int slot = slotNow(t.bone[i]);
        if (slot < 0) return false;
        if (t.up[i] < 0 && t.over[i] < 0) { memcpy(o[i], reinterpret_cast<const float*>(buf + size_t(n + 1 + slot) * 48), 28), memcpy(o[i] + 7, reinterpret_cast<const float*>(buf + size_t(n + 1 + slot) * 48) + 8, 12); if (!unit(o[i])) return false; continue; }
        const float* d = reinterpret_cast<const float*>(buf + size_t(slot) * 48);
        float P[10];
        if (t.up[i] >= 0) memcpy(P, o[t.up[i]], 40);
        else {
            const int us = slotNow(t.over[i]);
            if (us < 0) return false;
            const float* p = reinterpret_cast<const float*>(buf + size_t(n + 1 + us) * 48);
            memcpy(P, p, 28), memcpy(P + 7, p + 8, 12);
        }
        if (!unit(P) || !unit(d)) return false;
        const float in[3] = {d[4] * P[7], d[5] * P[8], d[6] * P[9]};
        quatMul(P, d, o[i]), rotate(P, in, o[i] + 4);
        for (int a = 0; a < 3; ++a) o[i][4 + a] += P[4 + a], o[i][7 + a] = P[7 + a] * d[8 + a];
    }
    float at[arms::kTouchRows][arms::kTouchCols][3];
    for (int r = 0; r < arms::kTouchRows; ++r)
        for (int c = 0; c < t.cols[r]; ++c) {
            const arms::TouchPoint& p = t.p[r][c];
            float sum[3] = {};
            for (int b = 0; b < p.n; ++b) {
                const float *m = o[p.bone[b]], in[3] = {p.at[b][0] * m[7], p.at[b][1] * m[8], p.at[b][2] * m[9]};
                float g[3];
                rotate(m, in, g);
                for (int a = 0; a < 3; ++a) sum[a] += (g[a] + m[4 + a]) * p.share[b];
            }
            memcpy(at[r][c], sum, 12);
        }
    if (points) { memcpy(points, at, sizeof at), s.make(f, pelvis, at, t.cols); return true; }
    return s.make(f, pelvis, at, t.cols);
}
// The gestures of the played character: each arm over to where arms::aimOf wants the hand, as far as it is faded in; only an arm that hangs or lies in the
// lap (one that holds a phone or a drink is the game's). Into the frame as well, where it holds what was just read, so that sleeves go along.
// (0.73.69) How far our part of her arm moves from one frame to the next, bone by bone (the bone's own space: the animation's own swing
// isn't counted), for the log: the user saw "small snaps in the animations, especially in her torso and arms" while she walks.
// (0.73.70: an offset of ours put on the bone's parent (wrist rolls, the lean) counted the animation's own swing as a jump in 0.73.69;
// now both ways are measured and the smaller taken, and every frame is counted, with and without a copy, so the shares can be told.)
struct ArmJumps { std::atomic<int> n{0}, copies{0}, frames{0}, copyFrames{0}, bone[10] = {}; std::atomic<float> most{0.f}; } g_armJumps;
// Our part of a bone from one frame to the next, both ways (on the bone, on its parent); the smaller, in degrees. last: 8 floats kept.
inline float ourStep(const float* shown, const float* game, float* last, bool have) {
    const float inv[4] = {-game[0], -game[1], -game[2], game[3]};
    float r[4], l[4];
    quatMul(inv, shown, r), quatMul(shown, inv, l);
    float deg = 0;
    if (have) {
        auto ang = [](const float* a, const float* b) { return 2.f * std::acos(std::min(1.f, std::fabs(a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3]))) / kDeg; };
        deg = std::min(ang(r, last), ang(l, last + 4));
    }
    memcpy(last, r, 16), memcpy(last + 4, l, 16);
    return deg;
}
void armJump(int side, int j, const float* shown, const float* game, bool byCopy, double now) {
    static float last[2][10][8] = {};
    static double at[2][10] = {};
    if (side < 0 || side > 1 || j < 0 || j > 9 || !unit(game) || !unit(shown)) return;
    const double gone = now - at[side][j];
    if (!(gone > 0.002 || gone < 0)) return;  // (the same frame again)
    const float deg = ourStep(shown, game, last[side][j], gone > 0 && gone < 0.1);
    at[side][j] = now;
    if (j == 3) g_armJumps.frames.fetch_add(1, std::memory_order_relaxed), g_armJumps.copyFrames.fetch_add(byCopy ? 1 : 0, std::memory_order_relaxed);
    if (deg > 2.5f) {
        g_armJumps.n.fetch_add(1, std::memory_order_relaxed), g_armJumps.bone[j].fetch_add(1, std::memory_order_relaxed);
        if (byCopy) g_armJumps.copies.fetch_add(1, std::memory_order_relaxed);
        if (deg > g_armJumps.most.load(std::memory_order_relaxed)) g_armJumps.most.store(deg, std::memory_order_relaxed);
    }
}
template <class SlotNow> bool poseArms(SkelSet& k, Life& L, uintptr_t skel, uintptr_t buf, int n, SlotNow slotNow, const Feel& feel, const float* ride, uintptr_t& frame, uintptr_t& map, int& asked) {
    bool wrote = false;
    const double now = clockNow();
    const double from = double(g_gestureAt.load(std::memory_order_relaxed)) * 1e-6;
    auto place = [&](int bone) { const int at = slotNow(bone); return at >= 0 ? reinterpret_cast<const float*>(buf + size_t(n + 1 + at) * 48) : nullptr; };
    arms::Frame f;
    memcpy(f.up, feel.up, 12);
    for (int a = 0; a < 3; ++a) f.ahead[a] = (a == 1 ? 1.f : 0.f) - feel.up[1] * feel.up[a];
    const bool stands = feel.side > 0 && arms::norm(f.ahead);
    arms::cross(f.ahead, f.up, f.right);
    float shown = 0;
    arms::Surface skin;
    bool looked = false;
    for (int i = 0; i < 2; ++i) {
        Life::Arm& m = L.arm[i];
        const int side = i == 0 ? 1 : -1;
        const int* bone = k.armBone[i];
        const double gone = now - m.at;
        const bool again = gone >= 0 && gone < 0.002;  // the same frame posed again
        const float dt = gone > 0 && gone < 0.25 ? float(gone) : 0.f;
        const float gun = k.played ? g_gunUp.load(std::memory_order_relaxed) : 0.f;  // (0.73.59)
        int want = gun > 0.f || (k.played && g_armsAtRest.load(std::memory_order_relaxed) > 0.5f) ? 0 : g_gesture[i].load(std::memory_order_relaxed);  // (0.73.78: none sitting or lying)
        if (want < 0 || want >= arms::WHATS) want = 0;
        if (!again) m.at = now;
        {
            const float to = stands && feel.up[2] > 0.75f && gun <= 0.f ? g_carry.load(std::memory_order_relaxed) : 0.f;
            if (!again) m.carry = gun > 0.f ? 0.f : m.carry + (to - m.carry) * (1.f - std::exp(-dt / 0.45f));
            if (!std::isfinite(m.carry) || (to == 0.f && m.carry < 0.004f)) m.carry = 0;
        }
        if (want == 0 && m.w < 0.8f) L.press.leave(i);
        if (m.w <= 0.f && want == 0 && m.carry <= 0.f && !m.seen[1] && !m.seen[2]) continue;
        float* d[10];
        bool all = stands;
        for (int j = 0; j < 10; ++j) {
            const int slot = slotNow(bone[j]);
            d[j] = slot >= 0 ? reinterpret_cast<float*>(buf + size_t(slot) * 48) : nullptr;
            if (j < 4) all = all && d[j] && unit(d[j]);
        }
        const float* C = place(bone[0]);
        const float* spot[4];
        for (int j = 0; j < 4; ++j) spot[j] = place(k.armSpot[i][j]), all = all && spot[j];
        if (!all || !C || !unit(C)) { L.worn[i].idle(), L.press.leave(i), m.w = m.carry = 0; for (bool& s : m.seen) s = false; for (bool& s : m.fSeen) s = false; continue; }
        float base[10][4], was[10][4];
        for (int j = 0; j < 10; ++j) {  // ours given back first: never on top of itself
            if (!d[j]) continue;
            memcpy(was[j], d[j], 16), memcpy(base[j], d[j], 16);
            if (m.seen[j] && (memcmp(d[j], m.l[j], 16) == 0 || (quatFar(m.l[j], m.b[j]) > 1e-5f && quatFar(d[j], m.l[j]) < 0.1f * quatFar(d[j], m.b[j])))) memcpy(base[j], m.b[j], 16);
            else memcpy(m.b[j], d[j], 16);
        }
        // what is worn on the arm (armshare.inc): shown as a copy of this frame has it already, if one was made first
        struct Worn {
            float had[ArmShare::kB][4], aim[ArmShare::kB][4], shown[ArmShare::kB][4], game[ArmShare::kB][4];
            int bone[ArmShare::kB];
            uint32_t has = 0, mask = 0;
            float way = 0;
            Life& L; Life::Arm& m; ArmShare& s; const uintptr_t& frame; const int& asked; const double now;
            bool on;
            Worn(Life& L_, Life::Arm& m_, ArmShare& s_, const uintptr_t& f_, const int& a_, double t) : L(L_), m(m_), s(s_), frame(f_), asked(a_), now(t), on(g_leanCopies.load(std::memory_order_relaxed)) {
                memset(aim, 0, sizeof aim), memset(shown, 0, sizeof shown), memset(game, 0, sizeof game);
            }
            void show(int j, float* t) {  // t as wanted in, as shown out
                memcpy(aim[j], t, 16), mask |= 1u << j;
                if (on && (has & (1u << j)) && unit(had[j])) memcpy(t, had[j], 16);
                memcpy(shown[j], t, 16);
            }
            ~Worn() {
                if (!on) return;
                for (int j = 0; j < 10; ++j) memcpy(game[j], m.b[j], 16);
                for (int j = 0; j < kFingers; ++j) memcpy(game[10 + j], m.fb[j], 16);
                s.ends(bone, shown, aim, game, mask, way, now);
                if (mask && asked > 0) {
                    for (Life& x : g_lives) if (&x != &L) x.share.dropped(frame);
                    L.share.worked(frame);
                }
            }
        } worn(L, m, L.worn[i], frame, asked, now);
        for (int j = 0; j < 10; ++j) worn.bone[j] = bone[j];
        for (int j = 0; j < kFingers; ++j) worn.bone[10 + j] = k.fingers[i] ? k.fingerBone[i][j] : -1;
        if (worn.on && L.worn[i].begins(m.b[2], m.b[3], worn.had, worn.has, now)) g_armIn[3].fetch_add(1, std::memory_order_relaxed);
        bool carried = false;
        if (m.carry > 0.f) {  // (only an arm that hangs, not one bent to something)
            const float bend = 2.f * std::acos(std::min(1.f, std::fabs(base[2][3]))) / kDeg, by = m.carry * fade(bend, 30.f, 60.f);
            if (by > 0.002f) {
                const float roll = arms::carry(base[2], base[3], by, side);
                static const float kRoll[3] = {0.85f, 0.55f, 0.28f};
                for (int j = 0; j < 3; ++j) {
                    if (!d[4 + j] || !unit(base[4 + j])) continue;
                    const float h = 0.5f * roll * kRoll[j], r[4] = {std::sin(h), 0.f, 0.f, std::cos(h)};
                    float o[4];
                    quatMul(r, base[4 + j], o), arms::one(o), memcpy(base[4 + j], o, 16);
                }
                carried = true;
            }
        }
        // the arm as the game has it
        float S[3], U[4], F[4], v[3], E[3], H[3], K[4], Q[4];
        {   // (the collarbone without our own turn, if that is still in it)
            const float un[4] = {-was[0][0], -was[0][1], -was[0][2], was[0][3]};
            quatMul(C, un, K), quatMul(K, base[0], K), arms::one(K);
        }
        const float in[3] = {d[1][4] * C[8], d[1][5] * C[9], d[1][6] * C[10]};
        rotate(K, in, S);
        for (int a = 0; a < 3; ++a) S[a] += C[4 + a];
        quatMul(K, base[1], U), quatMul(U, base[2], F), quatMul(F, base[3], Q);
        rotate(U, d[2] + 4, v);
        for (int a = 0; a < 3; ++a) E[a] = S[a] + v[a];
        rotate(F, d[3] + 4, v);
        for (int a = 0; a < 3; ++a) H[a] = E[a] + v[a];
        const float hangs = (S[0] - H[0]) * f.up[0] + (S[1] - H[1]) * f.up[1] + (S[2] - H[2]) * f.up[2];
        // (0.73.5) a hand the game closes round something: a second long gun carried at the side, a bag of spoils, the phone. None of them
        // counts as armed for the game, and a gesture took the arm and put what it held through the body. The game's own fingers (as read
        // before ours, m.fb) against the hand at rest: the knuckles bent past 40 degrees on average holds something.
        bool grips = false;
        if (k.fingers[i]) {
            float sum = 0;
            int nn = 0;
            for (int j = 3; j < kFingers; j += 3) {  // (the first joint of index to little finger)
                const int sl = slotNow(k.fingerBone[i][j]);
                const float* q = m.fSeen[j] ? m.fb[j] : sl >= 0 ? reinterpret_cast<const float*>(buf + size_t(sl) * 48) : nullptr;
                if (!q) continue;
                const float* r0 = k.fingerRest[i][j];
                const float dq = std::fabs(q[0] * r0[0] + q[1] * r0[1] + q[2] * r0[2] + q[3] * r0[3]);
                if (std::isfinite(dq)) sum += 2.f * std::acos(std::min(1.f, dq)) / kDeg, ++nn;
            }
            grips = nn >= 3 && sum / float(nn) > 40.f;
        }
        const bool is = want && !grips && (want == arms::GRAB ? feel.up[2] > 0.60f : hangs > 0.28f && feel.up[2] > 0.75f);  // (seated an arm never hangs: 0.48.0 left every grab to the game)
        if (want && !is) g_armBusy.fetch_add(1, std::memory_order_relaxed);
        if (grips) g_armHolds.fetch_add(1, std::memory_order_relaxed);
        if (is && (m.w <= 0.f || m.what == want)) m.began = m.w <= 0.f || m.what != want ? now : m.began, m.what = want, m.from = from;
        const float to = is && m.what == want ? 1.f : 0.f;
        if (!again) m.w += std::max(-dt / (grips || gun > 0.f || g_armLetGo.load(std::memory_order_relaxed) ? 0.15f : 0.80f), std::min(dt / 0.95f, to - m.w)), m.w = std::min(1.f, std::max(0.f, m.w));  // (0.73.5: a hand wanted by the game: let go in 0.15 s)
        const float w = m.w * m.w * m.w * (m.w * (6.f * m.w - 15.f) + 10.f);  // (starts and ends without a jerk)
        worn.way = w;
        auto put = [&](int j, const float* q) {
            float t[4];
            memcpy(t, q, 16);
            if (j == 1) {  // (marked, so that Arms Out leaves it alone in the copies)
                uint32_t b[3];
                memcpy(b, t, 12);
                for (int a = 0; a < 3; ++a) b[a] = (b[a] & ~0xFFu) | kMark[a];
                memcpy(t, b, 12);
            }
            const bool byCopy = worn.on && (worn.has & (1u << j)) != 0;
            worn.show(j, t);
            if (k.played) armJump(i, j, t, base[j], byCopy, now);  // (0.73.69: the user: "small snaps in the animations, especially in her torso and arms")
            memcpy(d[j], t, 16), memcpy(m.l[j], t, 16), m.seen[j] = true, wrote = true;
            if (asked == 0) asked = jobFrame(skel, frame, map) ? 1 : -1;
            const uint16_t ix = asked > 0 ? reinterpret_cast<const uint16_t*>(map + size_t(bone[j]) * 12)[1] : uint16_t(0x8000);
            if (!(ix & 0x8003) && memcmp(reinterpret_cast<const void*>(frame + size_t(ix) * 4), was[j], 16) == 0) memcpy(reinterpret_cast<void*>(frame + size_t(ix) * 4), t, 16);
        };
        // The fingers: by how much the arm is on its way or there. Each written as the arm's bones are.
        auto fingers = [&](float part, float there) {
            arms::Fingers own = arms::fingersOf(arms::What(m.what));
            const arms::Fingers loose;
            if (m.fits) for (int a = 0; a < 3; ++a) own.bend[a] = m.bend[a];
            const float ft = float(now - m.began);
            for (int j = 0; j < kFingers; ++j) {
                const int slot = k.fingers[i] ? slotNow(k.fingerBone[i][j]) : -1;
                if (slot < 0) { m.fSeen[j] = false; continue; }
                float* q = reinterpret_cast<float*>(buf + size_t(slot) * 48), had[4], game[4], o[4];
                memcpy(had, q, 16), memcpy(game, q, 16);
                if (m.fSeen[j] && (memcmp(q, m.fl[j], 16) == 0 || (quatFar(m.fl[j], m.fb[j]) > 1e-5f && quatFar(q, m.fl[j]) < 0.1f * quatFar(q, m.fb[j])))) memcpy(game, m.fb[j], 16);
                else memcpy(m.fb[j], q, 16);
                if (part <= 0.f || !unit(game)) {
                    if (m.fSeen[j]) memcpy(o, game, 16); else continue;
                    m.fSeen[j] = false;
                } else {
                    const int f2 = j / 3, at = j % 3;
                    static const float kMore[5] = {1.f, 0.90f, 1.f, 1.07f, 1.16f}, kFan[5] = {0.f, 1.f, 0.15f, -0.55f, -1.35f};
                    auto bent = [&](const arms::Fingers& x, int a) { return a < 0 ? 0.f : f2 == 0 ? x.thumb * (0.5f + 0.5f * a) : x.bend[a] * kMore[f2]; };
                    auto want2 = [&](int a) { return bent(loose, a) + (bent(own, a) - bent(loose, a)) * there; };
                    // (never quite still, each in its own time)
                    const float live = at == 0 && f2 ? 1.6f * std::sin(1.1f * ft + 1.3f * f2 + 2.f * i) : 0.f;
                    const float by = (want2(at) - want2(at - 1) + live) * kDeg - (f2 == 0 ? 0.f : k.fingerBent[i][j]), hb = 0.5f * std::min(1.6f, std::max(-0.6f, by));
                    const float fan = at == 0 ? 0.5f * kDeg * kFan[f2] * (loose.spread + (own.spread - loose.spread) * there) : 0.f;
                    const float *A = k.fingerAxis[i][j], *O = k.fingerOut[i][j], sb = std::sin(hb), sf = std::sin(fan);
                    const float bend[4] = {A[0] * sb, A[1] * sb, A[2] * sb, std::cos(hb)}, wide[4] = {O[0] * sf, O[1] * sf, O[2] * sf, std::cos(fan)};
                    float t1[4], t2[4];
                    quatMul(k.fingerRest[i][j], wide, t1), quatMul(t1, bend, t2), arms::one(t2);
                    arms::blend(game, t2, part, o);
                    if (!unit(o)) continue;
                    worn.show(10 + j, o);
                    memcpy(m.fl[j], o, 16), m.fSeen[j] = true;
                }
                memcpy(q, o, 16), wrote = true;
                if (asked == 0) asked = jobFrame(skel, frame, map) ? 1 : -1;
                const uint16_t ix = asked > 0 ? reinterpret_cast<const uint16_t*>(map + size_t(k.fingerBone[i][j]) * 12)[1] : uint16_t(0x8000);
                if (!(ix & 0x8003) && memcmp(reinterpret_cast<const void*>(frame + size_t(ix) * 4), had, 16) == 0) memcpy(reinterpret_cast<void*>(frame + size_t(ix) * 4), o, 16);
            }
        };
        auto leave = [&] {  // as the game has it (or as a walking arm is carried)
            fingers(0.f, 0.f);
            for (int j = 0; j < 10; ++j) {
                if (carried && j >= 2 && j <= 6) { if (d[j]) put(j, base[j]); continue; }
                if (d[j] && m.seen[j] && memcmp(d[j], base[j], 16) != 0) memcpy(d[j], base[j], 16), wrote = true;
                m.seen[j] = false;
            }
        };
        if (w <= 0.f) { leave(); continue; }
        float at[4][3];
        for (int j = 0; j < 4; ++j)
            for (int a = 0; a < 3; ++a) at[j][a] = spot[j][4 + a] + (j == 3 ? -1.f : 1.f) * f.ahead[a] * k.armOff[j] + (j < 2 ? ride[a] : 0.f);
        if (m.what == arms::THIGH) {  // the front of this leg's thigh, where it is now; the torso leans after this, and takes the arm along: taken back
            const float *A = place(k.legs[i]), *B = place(k.legs[2 + i]);
            if (!A || !B) { leave(), m.w = 0; continue; }
            float x[3], o3[3], g[3];
            for (int a = 0; a < 3; ++a) x[a] = B[4 + a] - A[4 + a];
            arms::norm(x);
            const float al = arms::dot(x, f.ahead);
            for (int a = 0; a < 3; ++a) o3[a] = f.ahead[a] - x[a] * al;
            if (!arms::norm(o3)) { leave(), m.w = 0; continue; }
            for (int a = 0; a < 3; ++a) g[a] = A[4 + a] + 0.62f * (B[4 + a] - A[4 + a]) + 0.085f * o3[a];
            memcpy(at[2], g, 12);
        }
        // The hand on the surface as it is now: belly, hip, butt or back (0.43.0).
        const bool rests = m.what == arms::REST || m.what == arms::PAT || m.what == arms::UNDER || m.what == arms::TUG || m.what == arms::HOLD || m.what == arms::STRETCH;
        if (rests && !looked && g_handsFit.load(std::memory_order_relaxed)) {
            looked = true;
            if (const float* O = place(k.torso[0])) surfaceNow(k.touch, buf, n, slotNow, f, O + 4, skin);
        }
        const bool fitted = rests && skin.ok;
        arms::Aim aim = arms::aimOf(arms::What(m.what), side, float(std::max(0.0, now - (m.what == arms::HOLD || m.what == arms::STRETCH || m.what == arms::REST || m.what == arms::UNDER ? m.began : m.from))), f, at[0], at[1], at[2], at[3], 0.f);
        if (m.what == arms::GRAB) {  // round the thing on the belly, and with it to the mouth (0.48.0)
            const float* N = place(k.head >= 0 ? k.head : k.torso[1]);
            if (!N) { leave(), m.w = 0; continue; }
            const float s = side > 0 ? -1.f : 1.f, sip = g_sip.load(std::memory_order_relaxed), r = std::max(0.02f, g_shelfR.load(std::memory_order_relaxed));
            const int kind = g_shelfKind.load(std::memory_order_relaxed);
            const float half = g_shelfHalf.load(std::memory_order_relaxed), arc = std::sin(3.14159265f * sip);
            float from2[3], mouth[3];
            for (int a = 0; a < 3; ++a) {
                from2[a] = g_shelfAt[a].load(std::memory_order_relaxed) + (a == 2 && kind == 2 ? 0.5f * half : 0.f);
                mouth[a] = N[4 + a] + f.ahead[a] * (k.head >= 0 ? 0.145f : 0.16f) + f.up[a] * ((k.head >= 0 ? 0.f : 0.13f) - (kind == 1 ? 0.6f * half : 0.f));
                aim.at[a] = from2[a] + (mouth[a] - from2[a]) * sip + f.ahead[a] * 0.05f * arc;
                aim.out[a] = f.right[a] * s * (1.01f + 0.01f * sip) + f.ahead[a] * (0.55f + 0.41f * sip) + f.up[a] * (-0.07f + 0.11f * sip);  // (looked for offline: the wrist stays within 5 degrees all the way)
                aim.fingers[a] = f.ahead[a] * (0.63f - 0.51f * sip) + f.right[a] * s * (0.20f - 0.08f * sip) + f.up[a] * (0.09f + 0.28f * sip);
                aim.pole[a] = f.right[a] * s * 0.20f - f.ahead[a] * 0.25f - f.up[a] * 0.75f;
                g_grabAt[a].store(aim.at[a], std::memory_order_relaxed);
            }
            arms::norm(aim.out), arms::norm(aim.fingers), arms::norm(aim.pole);
            aim.off = 0.026f + (kind == 3 ? 0.02f : r);
        }
        if (i == 1) g_grabbed.store(m.what == arms::GRAB ? m.w : 0.f, std::memory_order_relaxed);
        const float la = std::sqrt(arms::dot(d[2] + 4, d[2] + 4)), lb = std::sqrt(arms::dot(d[3] + 4, d[3] + 4));
        float lean[4] = {0, 0, 0, 1}, pivot[3] = {};
        // The back leans after this and takes the arm along, but not hip, belly and legs: the aim is turned back by it, or the hand rubs about with every step.
        if (const float* O = place(k.lean[1])) {
            const float by = m.what == arms::REST || m.what == arms::PAT || m.what == arms::UNDER ? 0.35f : 1.f;  // (the belly goes along most of the way)
            const float ax = L.shown[1] * by, ay = -L.shown[0] * by, an = std::sqrt(ax * ax + ay * ay), sn = an > 1e-4f ? std::sin(0.5f * an) / an : 0.5f, back[4] = {ax * sn, ay * sn, 0.f, std::cos(0.5f * an)};
            memcpy(lean, back, 16), memcpy(pivot, O + 4, 12);
        }
        auto leant = [&](arms::Aim& aim) {
            float g[3], o[3];
            const float* back = lean;
            for (int a = 0; a < 3; ++a) g[a] = aim.at[a] - pivot[a];
            rotate(back, g, o);
            for (int a = 0; a < 3; ++a) aim.at[a] = pivot[a] + o[a];
            rotate(back, aim.out, o), memcpy(aim.out, o, 12);
            rotate(back, aim.fingers, o), memcpy(aim.fingers, o, 12);
        };
        m.fits = false;
        bool pressed = again;
        if (fitted) {
            arms::Aim meant = aim;
            arms::onBody(arms::What(m.what), skin, f, side, float(now - m.began), meant);
            if (m.what == arms::PAT) meant.off = aim.off;
            arms::Fit fit;
            float wr[3], qq[4];
            // as far round to the front as the arm reaches without being straight
            auto reach = [&](float shift, arms::Aim& got, arms::Fit& how) {
                got = meant;
                if (!arms::lay(skin, got, side, shift, &how)) return -1.f;
                arms::Aim now2 = got;
                leant(now2);
                if (!arms::handOf(now2, side, wr, qq)) return -1.f;
                const float v2[3] = {wr[0] - S[0], wr[1] - S[1], wr[2] - S[2]};
                return std::sqrt(arms::dot(v2, v2));
            };
            arms::Aim got;
            const float most = 0.95f * (la + lb), l0 = reach(0.f, got, fit);
            float shift = 0;
            if (l0 > most) {
                const bool front = arms::dot(meant.out, f.ahead) > 0;
                float lo = 0, hi = front ? 0.9f : 0.f;
                for (int step = 0; step < 7 && hi > 0; ++step) { const float mid = 0.5f * (lo + hi); (reach(mid, got, fit) > most ? lo : hi) = mid; }
                shift = hi;
            }
            const bool fresh = m.w <= 0.02f || m.fitWhat != m.what;
            const float ease = again ? 0.f : fresh ? 1.f : 1.f - std::exp(-dt / 0.12f);
            m.shift += (shift - m.shift) * ease;
            if (l0 >= 0 && reach(m.shift, got, fit) >= 0) {
                if (m.what == arms::TUG) {  // (the fingers pinch: there they need the room; and not in a rush over the belly's fold)
                    got.off += 0.050f;
                    const float slow = again ? 0.f : fresh ? 1.f : 1.f - std::exp(-dt / 0.10f);
                    for (int a = 0; a < 3; ++a) m.tugAt[a] += (got.at[a] - m.tugAt[a]) * slow, m.tugOut[a] += (got.out[a] - m.tugOut[a]) * slow, got.at[a] = m.tugAt[a], got.out[a] = m.tugOut[a];
                    if (!arms::norm(got.out)) memcpy(got.out, meant.out, 12);
                    const float al = arms::dot(got.fingers, got.out);
                    for (int a = 0; a < 3; ++a) got.fingers[a] -= got.out[a] * al;
                    arms::norm(got.fingers);
                }
                // The easiest way for an arm to lie there (0.44.0): the fingers turned on the skin, the elbow swung about the line from shoulder to wrist, until the
                // wrist is nearly straight and the forearm clear of the body. All of it looked through as the hand sets off, then followed a little every frame.
                const float Sh[3] = {S[0] + m.shoulder[0], S[1] + m.shoulder[1], S[2] + m.shoulder[2]}, unlean[4] = {-lean[0], -lean[1], -lean[2], lean[3]};
                float bendNow = 0;
                auto swung = [&](const float* pole2, const float* W2, float swing, float* o) {  // the elbow's side, turned about that line
                    float dir[3] = {W2[0] - Sh[0], W2[1] - Sh[1], W2[2] - Sh[2]}, p[3], z[3];
                    if (!arms::norm(dir)) return false;
                    const float al = arms::dot(pole2, dir);
                    for (int a = 0; a < 3; ++a) p[a] = pole2[a] - dir[a] * al;
                    if (!arms::norm(p)) return false;
                    arms::cross(dir, p, z);
                    const float c = std::cos(swing), s2 = std::sin(swing) * float(side);
                    for (int a = 0; a < 3; ++a) o[a] = p[a] * c + z[a] * s2;
                    return true;
                };
                auto strain = [&](float way, float swing) {
                    arms::Aim on = got;
                    arms::swivel(on, way * float(side)), leant(on);
                    float W2[3], Q2[4], q2[2][4], p2[3], x2[3], rel[4], palm, thumb, roll;
                    const float ex[3] = {1, 0, 0};
                    if (!arms::handOf(on, side, W2, Q2) || !swung(on.pole, W2, swing, p2) || !arms::elbow(Sh, W2, p2, la, lb, q2, x2)) return 100.f;
                    const float un[4] = {-q2[1][0], -q2[1][1], -q2[1][2], q2[1][3]};
                    quatMul(un, Q2, rel), arms::wristOf(rel, side, &palm, &thumb, &roll);
                    bendNow = std::sqrt(palm * palm + thumb * thumb);
                    auto over = [](float x, float free) { const float o = std::max(0.f, x - free); return o * o; };
                    float all = over(palm, 0.26f) + over(-palm, 0.44f) + 1.6f * over(std::fabs(thumb), 0.14f) + 0.05f * (palm * palm + thumb * thumb) + 0.5f * over(std::fabs(roll), 1.0f) + 0.030f * way * way + 0.022f * swing * swing;
                    if (m.what == arms::HOLD || m.what == arms::STRETCH) {  // (0.50.1) a hand at the side or the back: the elbow out to the side, never folded in behind the back
                        const float outBy = la * (side > 0 ? -1.f : 1.f) * arms::dot(x2, f.right), backBy = -la * arms::dot(x2, f.ahead);
                        all += 220.f * over(0.13f - outBy, 0.f) + 160.f * over(backBy - 0.9f * outBy, 0.f);  // (0.50.2) well out, at least as far out as back
                    }
                    float dir2[3], least = 1.f;
                    rotate(q2[1], ex, dir2);
                    for (int j = 0; j < 5; ++j) {  // just above the elbow, then down the forearm; not the wrist, which lies there
                        const float t2 = j == 0 ? 0.f : 0.05f + 0.18f * float(j - 1), thick = 0.050f - 0.018f * t2;
                        float p[3], g[3], at3, h3, d3;
                        for (int a = 0; a < 3; ++a) p[a] = Sh[a] + x2[a] * la * (j == 0 ? 0.85f : 1.f) + dir2[a] * lb * t2 - pivot[a];
                        rotate(unlean, p, g);
                        for (int a = 0; a < 3; ++a) g[a] += pivot[a];
                        skin.where(g, &at3, &h3, &d3), least = std::min(least, 0.92f * (d3 - skin.out(at3, h3)) - thick);
                    }
                    if (least < 0) all += 260.f * least * least;
                    return std::isfinite(all) ? all : 100.f;
                };
                if (fresh && !again) {
                    float least = 1e9f;
                    for (int u = -6; u <= 6; ++u) for (int v = -5; v <= 5; ++v) if (const float c = strain(0.2f * float(u), 0.22f * float(v)); c < least) least = c, m.way = 0.2f * float(u), m.out = 0.22f * float(v);
                }
                for (int round = 0; round < (again ? 0 : fresh ? 12 : 2); ++round)
                    for (float* x : {&m.way, &m.out}) {  // down the slope: one after the other, by the curve through three places
                        const float step = 0.05f, x0 = *x, c1 = strain(m.way, m.out);
                        *x = x0 - step;
                        const float c0 = strain(m.way, m.out);
                        *x = x0 + step;
                        const float c2 = strain(m.way, m.out), curve = c0 - 2.f * c1 + c2, go = curve > 1e-6f ? 0.5f * step * (c0 - c2) / curve : c0 < c2 ? -0.1f : 0.1f, most2 = fresh ? 0.12f : std::min(0.05f, 0.9f * dt);
                        *x = std::min(1.5f, std::max(-1.5f, x0 + std::min(most2, std::max(-most2, go))));
                    }
                strain(m.way, m.out);
                arms::swivel(got, m.way * float(side));
                // what a wrist still can't do lifts the hand instead of pushing its heel or the finger tips in
                m.lift += (std::min(0.06f, 0.085f * std::sin(std::min(1.f, std::max(0.f, bendNow - 0.95f)))) - m.lift) * ease, got.off += m.lift;
                {
                    arms::Aim on = got;
                    leant(on);
                    float W2[3], Q2[4], p2[3];
                    if (arms::handOf(on, side, W2, Q2) && swung(on.pole, W2, m.out, p2)) memcpy(m.pole, p2, 12);
                    g_wrist.store(bendNow * 57.3f, std::memory_order_relaxed);
                }
                aim = got;
                if (!again) {  // the flesh gives way under it (press.inc)
                    static const float kDeep[arms::WHATS + 4] = {0, 0.048f, 0.042f, 0, 0.044f, 0.040f, 0, 0.052f};
                    const float *O2 = place(k.torso[0]) + 4, v[3] = {got.at[0] - O2[0], got.at[1] - O2[1], got.at[2] - O2[2]};
                    const float p[3] = {arms::dot(v, f.right), arms::dot(v, f.ahead), arms::dot(v, f.up)}, out[3] = {arms::dot(got.out, f.right), arms::dot(got.out, f.ahead), arms::dot(got.out, f.up)};
                    const float in = std::min(1.f, std::max(0.f, (m.w - 0.80f) / 0.20f)), hit = m.what == arms::PAT ? std::min(1.f, std::max(0.f, 1.f - meant.off / 0.030f)) : 1.f;
                    pressed = kDeep[m.what & 7] > 0 && std::isfinite(p[0] + p[1] + p[2] + out[0] + out[1] + out[2]);
                    // (0.73.0) Belly Type: only where the hand is on the belly
                    const float bt = m.what == arms::REST || m.what == arms::PAT || m.what == arms::UNDER || m.what == arms::HOLD ? bellyTypeOf(k.npc, k.whom) : 0.f;
                    if (pressed) L.press.touch(i, p, out, std::min(0.075f, kDeep[m.what & 7] * g_giveAmt.load(std::memory_order_relaxed) * Press::byType(bt, 0.55f, 1.40f)) * in * in * (3.f - 2.f * in) * hit, m.what == arms::UNDER ? 0.5f : 0.f, dt, bt);
                }
                for (int a = 0; a < 3; ++a) m.bend[a] += ((m.what == arms::PAT ? 0.6f : 1.f) * fit.bend[a] - m.bend[a]) * ease;
                m.fits = m.what != arms::TUG, m.fitWhat = m.what;
                if (w > 0.98f && i == 0 + (g_gesture[0].load(std::memory_order_relaxed) == 0)) {
                    float a1, h1, d1;
                    skin.where(aim.at, &a1, &h1, &d1);
                    const float old = skin.out(a1, h1);
                    float a0, h0, d0;
                    skin.where(meant.at, &a0, &h0, &d0);
                    g_fitHow[0] = int(old * 1000.f), g_fitHow[1] = int((skin.out(a0, h0) - d0) * 1000.f), g_fitHow[2] = int(fit.off * 1000.f), g_fitHow[3] = int(m.shift * 57.3f), g_fitHow[4] = int(g_wrist.load(std::memory_order_relaxed)), g_fitHow[5] = int(m.bend[1]);
                    g_fitSays.store(m.what, std::memory_order_relaxed);
                }
            }
        }
        if (!pressed) L.press.leave(i);
        const bool laid = fitted && m.fitWhat == m.what;
        if (!laid) m.shift = m.out = m.way = m.lift = 0;
        leant(aim);
        if (laid) memcpy(aim.pole, m.pole, 12);
        if (laid) {  // (0.50.3) the skin under the hand is read anew every frame and can jump a little: place and turn eased, measured from the body so it never lags
            const float* O3 = place(k.torso[0]);
            if (O3) {
                float* keep[4] = {m.sAt, m.sOut, m.sFin, m.sPole};
                float* now3[4] = {aim.at, aim.out, aim.fingers, aim.pole};
                const bool first = m.sWhat != m.what;
                const float tau = m.what == arms::PAT ? 0.035f : 0.09f, k3 = first ? 1.f : again ? 0.f : 1.f - std::exp(-dt / tau);
                for (int v = 0; v < 4; ++v) {
                    float g[3], loc[3];
                    for (int a = 0; a < 3; ++a) g[a] = now3[v][a] - (v == 0 ? O3[4 + a] : 0.f);
                    loc[0] = arms::dot(g, f.right), loc[1] = arms::dot(g, f.ahead), loc[2] = arms::dot(g, f.up);
                    for (int a = 0; a < 3; ++a) keep[v][a] += (loc[a] - keep[v][a]) * k3;
                    for (int a = 0; a < 3; ++a) now3[v][a] = f.right[a] * keep[v][0] + f.ahead[a] * keep[v][1] + f.up[a] * keep[v][2] + (v == 0 ? O3[4 + a] : 0.f);
                    if (v) arms::norm(now3[v]);
                }
                {   // (the fingers kept across the palm's normal)
                    const float al = arms::dot(aim.fingers, aim.out);
                    for (int a = 0; a < 3; ++a) aim.fingers[a] -= aim.out[a] * al;
                    arms::norm(aim.fingers);
                }
                m.sWhat = m.what;
            }
        } else m.sWhat = -1;
        // The whole arm moves as one (0.40.0): the hand travels from where the game has it to its place, a little around the body; shoulder, elbow and wrist
        // follow from that. What the game's arm has beyond such a plain arm (its turn about itself) fades out on the way.
        float W1[3], Q1[4], pole0[3], pole[3], wrist[3], plain[2][4], q[3][4], bent[4][4], x0[3], x1[3], turn[4], C2[4], S2[3], t[4], inv[4];
        auto undo = [&](const float* p) { inv[0] = -p[0], inv[1] = -p[1], inv[2] = -p[2], inv[3] = p[3]; return inv; };
        bool can = arms::handOf(aim, side, W1, Q1);
        {
            const float yAxis[3] = {0, 1, 0};
            float y[3], dir[3];
            rotate(U, yAxis, y);
            for (int a = 0; a < 3; ++a) dir[a] = H[a] - S[a], x0[a] = E[a] - S[a];
            can = can && arms::norm(dir);
            const float al = arms::dot(x0, dir);
            for (int a = 0; a < 3; ++a) pole0[a] = x0[a] - dir[a] * al - 0.05f * y[a];  // (a straight arm: where the elbow would go)
            can = can && arms::norm(pole0) && arms::norm(x0) && arms::elbow(S, H, pole0, la, lb, plain);
            const float arc = std::sin(3.14159265f * w) * (m.what == arms::HOLD || m.what == arms::STRETCH ? 0.07f : 0.03f), s = side > 0 ? -1.f : 1.f;
            for (int a = 0; a < 3; ++a) wrist[a] = H[a] + (W1[a] - H[a]) * w + (0.9f * s * f.right[a] + (m.what == arms::HOLD || m.what == arms::STRETCH ? 0.f : 0.6f) * f.ahead[a]) * arc, pole[a] = pole0[a] + (aim.pole[a] - pole0[a]) * w;
        }
        can = can && arms::norm(pole) && arms::elbow(S, wrist, pole, la, lb, q, x1);
        if (!can) { leave(), m.w = 0; continue; }
        {   // the shoulder goes along: a quarter of what the upper arm turns, 14 degrees at most
            float p0[3], ignored[2][4];
            arms::elbow(S, H, pole0, la, lb, ignored, p0);
            arms::turnTo(p0, x1, 0.25f, 0.245f, turn);
            const float arm[3] = {S[0] - C[4], S[1] - C[5], S[2] - C[6]};
            float o[3];
            rotate(turn, arm, o), quatMul(turn, K, C2), arms::one(C2);
            for (int a = 0; a < 3; ++a) S2[a] = C[4 + a] + o[a];
            if (!again) for (int a = 0; a < 3; ++a) m.shoulder[a] += ((S2[a] - S[a]) - m.shoulder[a]) * (1.f - std::exp(-dt / 0.10f));
        }
        if (!arms::elbow(S2, wrist, pole, la, lb, q, x1)) { leave(), m.w = 0; continue; }
        const float none[4] = {0, 0, 0, 1}, *game[2] = {U, F};
        for (int j = 0; j < 2; ++j) {
            quatMul(undo(plain[j]), game[j], t), arms::blend(t, none, w, t), quatMul(q[j], t, q[j]);
        }
        {  // the hand turns a little after the arm has set off
            const float l = std::min(1.f, std::max(0.f, (m.w - 0.08f) / 0.92f));
            arms::blend(Q, Q1, l * l * l * (l * (6.f * l - 15.f) + 10.f), q[2]);
        }
        quatMul(undo(K), C2, t), quatMul(base[0], t, bent[0]);
        quatMul(undo(C2), q[0], bent[1]), quatMul(undo(q[0]), q[1], bent[2]), quatMul(undo(q[1]), q[2], bent[3]);
        arms::wristHold(bent[3], 1.00f + 1.5f * (1.f - w), 1.40f + 1.7f * (1.f - w));
        for (int j = 0; j < 4; ++j) arms::one(bent[j]), can = can && unit(bent[j]);
        if (!can) { leave(), m.w = 0; continue; }
        // the rolls along forearm and upper arm: they share out the turn of the hand, and take back the shoulder's, or the skin wrings
        const float hand = std::remainder(arms::rollOf(bent[3]) - arms::rollOf(base[3]), 6.28318531f), upper = std::remainder(arms::rollOf(bent[1]) - arms::rollOf(base[1]), 6.28318531f);
        static const float kShare[6] = {0.85f, 0.55f, 0.28f, -0.85f, -0.55f, -0.25f};
        for (int j = 0; j < 4; ++j) put(j, bent[j]);
        for (int j = 0; j < 6; ++j) {
            if (!d[4 + j] || !unit(base[4 + j])) continue;
            const float h = 0.5f * (j < 3 ? hand : upper) * kShare[j], r[4] = {std::sin(h), 0.f, 0.f, std::cos(h)};
            float o[4];
            quatMul(r, base[4 + j], o);
            if (unit(o)) put(4 + j, o);
        }
        auto smooth = [](float x) { x = std::min(1.f, std::max(0.f, x)); return x * x * (3.f - 2.f * x); };
        fingers(g_handsFree.load(std::memory_order_relaxed) ? smooth(m.w / 0.45f) : 0.f, smooth((m.w - 0.50f) / 0.50f));
        shown = std::max(shown, w);
        g_armDone.fetch_add(1, std::memory_order_relaxed);
    }
    g_gestureNow.store(shown, std::memory_order_relaxed);
    return wrote;
}
// Chafed thighs (0.38.0): both legs a little further out from the hips, the feet kept flat. And the hips tilt with the steps (0.41.0): down on the side whose
// leg swings, the thighs staying as they are. Into the frame as well, as the arms.
template <class SlotNow> bool poseLegs(SkelSet& k, Life& L, uintptr_t skel, uintptr_t buf, int n, SlotNow slotNow, float side, uintptr_t& frame, uintptr_t& map, int& asked) {
    Life::Leg& m = L.leg;
    const double now = clockNow(), gone = now - m.at;
    const float dt = gone > 0 && gone < 0.25 ? float(gone) : 0.f, to = side > 0 ? g_stance.load(std::memory_order_relaxed) : 0.f;
    if (!(gone >= 0 && gone < 0.002)) m.at = now, m.w += (to - m.w) * (1.f - std::exp(-dt / 0.25f)),
        m.yaw += ((side > 0 && k.hipUp >= 0 ? g_hipTurn.load(std::memory_order_relaxed) : 0.f) * (1.f - g_gunUp.load(std::memory_order_relaxed)) - m.yaw) * (1.f - std::exp(-dt / 0.05f)),
        m.roll += ((side > 0 && k.hipUp >= 0 ? -0.080f * std::tanh(kHipShare * L.alive.side / 0.080f) : 0.f) * (1.f - g_gunUp.load(std::memory_order_relaxed)) - m.roll) * (1.f - std::exp(-dt / 0.05f));  // (0.73.59: the gun up, neither)
    if (!std::isfinite(m.w + m.roll + m.yaw)) m.w = m.roll = m.yaw = 0;
    bool wrote = false, any = m.w > 0.002f || std::fabs(m.roll) > 0.0005f || std::fabs(m.yaw) > 0.0005f;
    if (!any && !m.seen[0] && !m.seen[1] && !m.seen[2] && !m.seen[3] && !m.seen[4]) return false;
    const int bone[5] = {k.legs[0], k.legs[1], k.feet[0], k.feet[1], k.legUp}, up[5] = {k.legUp, k.legUp, k.legs[2], k.legs[3], k.hipUp};
    for (int i = 0; i < 4; ++i) any = any && slotNow(bone[i]) >= 0 && slotNow(up[i]) >= 0;
    for (int i = 0; i < 5; ++i) {
        const int slot = slotNow(bone[i]), us = slotNow(up[i]);
        if (slot < 0) { m.seen[i] = false; continue; }
        float* d = reinterpret_cast<float*>(buf + size_t(slot) * 48);
        float was[4], q[4], t[4];
        memcpy(was, d, 16), memcpy(q, d, 16);
        if (m.seen[i] && (memcmp(d, m.l[i], 16) == 0 || (quatFar(m.l[i], m.b[i]) > 1e-5f && quatFar(d, m.l[i]) < 0.1f * quatFar(d, m.b[i])))) memcpy(q, m.b[i], 16);
        else memcpy(m.b[i], d, 16);
        const float* P = us >= 0 ? reinterpret_cast<const float*>(buf + size_t(n + 1 + us) * 48) : nullptr;
        if (any && P && unit(P) && unit(q)) {
            const float out = m.w * (i % 2 ? -1.f : 1.f), h = 0.5f * (i == 4 ? m.roll : i < 2 ? out - m.roll : -out), tilt[4] = {0.f, std::sin(h), 0.f, std::cos(h)}, hz = i == 4 ? 0.5f * m.yaw : i < 2 ? -0.5f * m.yaw : 0.f, about[4] = {0.f, 0.f, std::sin(hz), std::cos(hz)}, back[4] = {-P[0], -P[1], -P[2], P[3]};
            float turn[4];
            quatMul(about, tilt, turn);  // (a doorway: the hips turn, the legs go on walking straight, 0.51.0)
            quatMul(turn, P, t), quatMul(back, t, t), quatMul(t, q, t);
            const float len = std::sqrt(t[0] * t[0] + t[1] * t[1] + t[2] * t[2] + t[3] * t[3]);
            if (!(len > 0.9f && len < 1.1f)) memcpy(t, q, 16); else for (float& x : t) x /= len;
            m.seen[i] = true;
        } else memcpy(t, q, 16), m.seen[i] = false;
        if (memcmp(d, t, 16) == 0) continue;
        memcpy(d, t, 16), memcpy(m.l[i], t, 16), wrote = true;
        if (asked == 0) asked = jobFrame(skel, frame, map) ? 1 : -1;
        const uint16_t ix = asked > 0 ? reinterpret_cast<const uint16_t*>(map + size_t(bone[i]) * 12)[1] : uint16_t(0x8000);
        if (!(ix & 0x8003) && memcmp(reinterpret_cast<const void*>(frame + size_t(ix) * 4), was, 16) == 0) memcpy(reinterpret_cast<void*>(frame + size_t(ix) * 4), t, 16);
    }
    return wrote;
}
#include "npc_slots.inc"
#include "cloth.inc"
void pose(uintptr_t skel) {
    Set* S = g_live.load(std::memory_order_acquire);
    SkelSet* k = nullptr;
    for (int i = 0; S && i < S->ns && !k; ++i)
        if (S->s[i].skel == skel) k = &S->s[i];
    struct Took {  // what the people nearby cost, for the log
        int64_t from = 0;
        ~Took() { if (from) g_npcPoseNs.fetch_add(int64_t(perf::msOf(perf::ticks() - from) * 1e6), std::memory_order_relaxed), g_npcPoses.fetch_add(1, std::memory_order_relaxed); }
    } took;
    if (!k && (k = npcSet(skel)) != nullptr) took.from = perf::ticks();
    if (!k) return;
    const uintptr_t buf = *reinterpret_cast<uintptr_t*>(skel);
    const int n = *reinterpret_cast<int32_t*>(skel + 0x1D8);
    const uint32_t parts = *reinterpret_cast<uint32_t*>(skel + 0x14);
    // other clothes since it was bound: the bones and rest places aren't theirs (bound again by the tick)
    if (!buf || n <= 0 || n > 2048 || *reinterpret_cast<uint32_t*>(skel + 0x1D4) != k->count || parts > 48 || partsSig(reinterpret_cast<const uint64_t*>(skel + 0x18), parts) != k->sig) return;
    // Where each bone lies now: the game goes between a full and a light skeleton (far off, out of view) many times a second
    // at times; bound by slots, everything here was left out until the tick had bound it again (the arms jumped).
    const int16_t* at = reinterpret_cast<const int16_t*>(buf + size_t(2 * n + 1) * 48);
    auto slotNow = [&](int bone) { return bone >= 0 && bone < int(k->count) && at[bone] < n ? int(at[bone]) : -1; };
    auto objectOf = [&](int bone) { const int s = slotNow(bone); return s >= 0 ? reinterpret_cast<const float*>(buf + size_t(n + 1 + s) * 48) : nullptr; };
    bool worn = false;
    if (k->life && k->watch >= 0) {  // where the watch lies on the wrist, before anything here is moved
        const float *const w = objectOf(k->watch), *const on[2] = {objectOf(k->watchOn[0]), objectOf(k->watchOn[1])};
        worn = w && k->life->watch.before(w, on, k->life->arm[0].w > 0.01f || k->life->arm[1].w > 0.01f);
    }
    auto localOf = [&](int bone) { const int s = slotNow(bone); return s >= 0 ? reinterpret_cast<float*>(buf + size_t(s) * 48) : nullptr; };
    frontBack(k->front, localOf), spanBack(k->span, localOf), joinBack(k->join, localOf);  // (they were put on last of all)
    for (int i = 0; i < k->nb; ++i) {  // (before the belly's: a bone in both got this one last)
        Bob& w = k->b[i];
        const int slot = w.t.seen ? slotNow(w.bone) : -1;
        float* d = slot >= 0 ? reinterpret_cast<float*>(buf + size_t(slot) * 48) + 4 : nullptr;
        if (d && d[0] == w.t.l[0] && d[1] == w.t.l[1] && d[2] == w.t.l[2]) memcpy(d, w.t.b, 12);
        if (const int at2 = w.s.seen ? slotNow(w.bone) : -1; at2 >= 0) {
            float* z = reinterpret_cast<float*>(buf + size_t(at2) * 48) + 8;
            if (!memcmp(z, w.s.l, 12)) memcpy(z, w.s.b, 12);
        }
    }
    for (int i = 0; i < k->nw; ++i) {  // a bone the game hasn't posed anew: without our swing first
        Wob& w = k->w[i];
        const int slot = w.t.seen ? slotNow(w.bone) : -1;
        float* d = slot >= 0 ? reinterpret_cast<float*>(buf + size_t(slot) * 48) + 4 : nullptr;
        if (d && d[0] == w.t.l[0] && d[1] == w.t.l[1] && d[2] == w.t.l[2]) memcpy(d, w.t.b, 12);
    }
    for (int i = 0; i < k->nx; ++i) {  // (and this before the clothes' and the skin's sizes, which take what is there now)
        Shp& w = k->x[i];
        const int slot = slotNow(w.bone);
        if (slot < 0) continue;
        float* d = reinterpret_cast<float*>(buf + size_t(slot) * 48);
        if (w.t.seen && !memcmp(d + 4, w.t.l, 12)) memcpy(d + 4, w.t.b, 12);
        if (w.s.seen && !memcmp(d + 8, w.s.l, 12)) memcpy(d + 8, w.s.b, 12);
        if (w.qseen && !memcmp(d, w.ql, 16)) memcpy(d, w.qb, 16);
    }
    // (0.73.14, review) after our last frame's values are taken back above: what is left is the game's own
    const bool clothNow = k->played && k->cloth.n > 0 && cloth::wanted();  // (0.73.12) the game's own place of the cloth probe's bones, before we move any
    if (clothNow) cloth::poseInGuarded(k->cloth, buf, n, at, k->count);
    const bool folNow = k->fol && k->follow.n > 0 && cloth::following() && !cloth::g_fault.load(std::memory_order_relaxed);  // (0.73.13) Cloth Follows Body: the game's own slots
    if (folNow) cloth::followInGuarded(k->follow, skel, buf, n, at, k->count);
    float joinWas[kJoins][3];
    bool joinSeen[kJoins];
    // (0.73.48) what the bobs below (a breath, the breasts' swing, a press) give the tops' middle, left and right at the breasts (Jacket Edges' bones to
    // read), in their own units: Jacket Edges leaves it out. It read it as the tops pushed out, and took the skin between the breasts back by as much:
    // a breath brought it out, Jacket Edges took it back in, and the shirt on that skin stood still while the jacket's edges came out (the user: "While
    // a jacket is worn, the breathing affects only the jacket. Any shirt below it is not affected").
    float frontOwn[3][3] = {};
    for (int i = 0; i < k->join.n; ++i) {  // the tops' bones without anything of ours: what they have more at the end is ours
        const float* d = localOf(k->join.j[i].b[0].bone);
        joinSeen[i] = d != nullptr;
        if (d) memcpy(joinWas[i], d + 4, 12);
    }
    const bool quiet = g_poseQuiet.load(std::memory_order_relaxed);  // (0.71.0) a scene, the wardrobe, a salon: none of our pose changes (the physics go on)
    Life* const L = k->life;
    if (L) {
        const int l = slotNow(k->feet[0]), r = slotNow(k->feet[1]);
        if (l >= 0 && r >= 0) {
            const float* o = reinterpret_cast<const float*>(buf + size_t(n + 1) * 48);
            const float gap = o[size_t(r) * 12 + 5] - o[size_t(l) * 12 + 5];
            if (std::isfinite(gap)) {
                L->gap = gap, L->gapAt = clockNow();
                if (k->played) g_footGap.store(gap, std::memory_order_relaxed), g_footAt.store(int64_t(L->gapAt * 1e6), std::memory_order_relaxed);
                const float fy[2] = {o[size_t(l) * 12 + 5], o[size_t(r) * 12 + 5]}, fz[2] = {o[size_t(l) * 12 + 6], o[size_t(r) * 12 + 6]};
                if (k->played && std::isfinite(fy[0] + fz[0] + fz[1]))
                    if (const int side = L->falls.step(L->gapAt, fy, fz, float(g_stepLead.load(std::memory_order_relaxed)) * 0.001f))
                        g_strikes.store(((g_strikes.load(std::memory_order_relaxed) >> 1) + 1) * 2 + (side > 0 ? 1 : 0), std::memory_order_relaxed);
                if (k->played && L->falls.landed) g_lands.store(((g_lands.load(std::memory_order_relaxed) >> 1) + 1) * 2 + (L->falls.landed > 0 ? 1 : 0), std::memory_order_relaxed);
            }
        }
        L->alive.step(clockNow() - L->gapAt < 0.05, L->gap, (k->played ? g_waddle : L->waddle).load(std::memory_order_relaxed));
        L->legSig = L->alive.sig;
        const int hl = slotNow(k->legs[0]), hr = slotNow(k->legs[1]);
        if (k->played && l >= 0 && r >= 0 && hl >= 0 && hr >= 0) {  // (0.50.9) shifting on the spot
            const float* o = reinterpret_cast<const float*>(buf + size_t(n + 1) * 48);
            const float sh = L->shift.step(clockNow(), 0.5f * (o[size_t(hl) * 12 + 4] + o[size_t(hr) * 12 + 4]), o[size_t(l) * 12 + 4], o[size_t(r) * 12 + 4],
                                           g_onSpot.load(std::memory_order_relaxed), g_tiredStand.load(std::memory_order_relaxed));
            g_shiftNow.store(sh, std::memory_order_relaxed);
            L->legSig = std::min(1.f, std::max(-1.f, L->alive.sig + sh));
            L->alive.side = g_waddle.load(std::memory_order_relaxed) * L->legSig;
        }
    }
    // which way the torso points and what it feels of the body's movement: for the belly, then the rest
    Feel feel;
    feel.on = k->played && g_motion.on.load(std::memory_order_relaxed);
    {
        auto placeOf = [&](int bone) { const int at = slotNow(bone); return at >= 0 ? reinterpret_cast<const float*>(buf + size_t(n + 1 + at) * 48) + 4 : nullptr; };
        const float *A = placeOf(k->torso[0]), *B = placeOf(k->torso[1]);
        if (A && B) {
            const float d[3] = {B[0] - A[0], B[1] - A[1], B[2] - A[2]}, len = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
            if (len > 0.1f && len < 2.f)
                for (int a = 0; a < 3; ++a) feel.up[a] = d[a] / len;
        }
        if (k->life) {
            Life& w = *k->life;
            const double now = clockNow(), gone = now - w.sitAt;
            if (gone < 0 || gone > 0.002) {
                const float *const hip[2] = {placeOf(k->legs[0]), placeOf(k->legs[1])}, *const knee[2] = {placeOf(k->legs[2]), placeOf(k->legs[3])};
                float to = sitOf(feel.up, hip, knee);
                if (k->played) {  // an idle on a seat, one leg stretched or sunk back: the thighs say standing, the hips don't
                    const float *const foot[2] = {placeOf(k->feet[0]), placeOf(k->feet[1])}, high = hipsOver(hip, knee, foot);
                    g_hipsLow.store(high, std::memory_order_relaxed), g_sitPose.store(to, std::memory_order_relaxed);
                    if (g_seatPose.load(std::memory_order_relaxed)) to = std::max(to, std::min(1.f, std::max(0.f, (0.88f - high) / 0.14f)));
                }
                const float dt = gone > 0 && gone < 0.25 ? float(gone) : 0.f;
                w.sit += (to - w.sit) * (1.f - std::exp(-dt / 0.15f)), w.spread += (w.sit * std::min(1.5f, 1.5f * g_sitAmt.load(std::memory_order_relaxed)) - w.spread) * (1.f - std::exp(-dt / 0.45f));
                if (!std::isfinite(w.sit + w.spread)) w.sit = w.spread = 0;
                {   // the flesh on the seat (seat.inc), with what it feels of the body's movement
                    float dV[3] = {};
                    const int epoch = g_motion.epoch.load(std::memory_order_relaxed);
                    float V[3];
                    for (int a = 0; a < 3; ++a) V[a] = g_motion.v[a].load(std::memory_order_relaxed);
                    if (feel.on && w.seatEpoch == epoch && dt > 0) {
                        const float d[3] = {V[0] - w.seatV[0], V[1] - w.seatV[1], V[2] - w.seatV[2]}, fx = g_motion.fwd[0].load(std::memory_order_relaxed), fy = g_motion.fwd[1].load(std::memory_order_relaxed);
                        dV[0] = d[0] * fy - d[1] * fx, dV[1] = d[0] * fx + d[1] * fy, dV[2] = d[2];
                    }
                    w.seatEpoch = feel.on ? epoch : -1, memcpy(w.seatV, V, 12);
                    w.seat.step(dt, w.sit, g_sitAmt.load(std::memory_order_relaxed), dV);
                }
                {   // (0.73.78) the arms at rest: seated, or the torso laid back (up[2] under 0.80: fully at 0.55, a bed or a couch's back)
                    const float lie = 1.f - std::min(1.f, std::max(0.f, (feel.up[2] - 0.55f) / 0.25f));
                    const float to2 = std::max(std::min(1.f, std::max(0.f, (w.sit - 0.25f) / 0.35f)), feel.up[2] > -2.f ? lie : 0.f);
                    w.rest += (to2 - w.rest) * (1.f - std::exp(-dt / (to2 > w.rest ? 0.12f : 0.45f)));
                    if (!std::isfinite(w.rest)) w.rest = 0;
                }
                w.sitAt = now;
            }
            if (k->played) g_sitNow.store(w.sit, std::memory_order_relaxed), g_armsAtRest.store(w.rest, std::memory_order_relaxed);
        }
        const float *L = placeOf(k->bAnchor[0]), *Rr = placeOf(k->bAnchor[1]);
        if (L && Rr) feel.side = Rr[0] >= L[0] ? 1.f : -1.f;
        if (k->played) {
            const float x = L && Rr ? Rr[0] - L[0] : 0.f, y = L && Rr ? Rr[1] - L[1] : 0.f;
            g_bodyTurn.store(x * x + y * y > 0.0025f ? std::atan2(y, x) / kDeg : 1000.f, std::memory_order_relaxed);
        }
    }
    // a breath: the belly's ahead of the torso; the chest's ahead, up and to the sides, each bone its share (metres)
    float airBelly[3] = {}, airOut[3] = {}, airUp[3] = {}, airLeft = 0;
    if (L) {
        const float used = L->alive.used;
        float out[3] = {-feel.up[1] * feel.up[0], 1.f - feel.up[1] * feel.up[1], -feel.up[1] * feel.up[2]};
        const float ol = std::sqrt(out[0] * out[0] + out[1] * out[1] + out[2] * out[2]);
        for (float& q : out) q = ol > 0.1f ? q * feel.side / ol : 0.f;
        const float b = g_breathAmt.load(std::memory_order_relaxed) * (0.009f + 0.015f * used) * L->alive.airLate;
        const float c = g_chestAmt.load(std::memory_order_relaxed) * (0.012f + 0.020f * used) * L->alive.air;
        for (int a = 0; a < 3; ++a) airBelly[a] = out[a] * (b + 0.014f * L->spread) + feel.up[a] * 0.006f * L->spread, airOut[a] = out[a] * c, airUp[a] = feel.up[a] * c;
        airLeft = -feel.side * c;
    }
    float behind[3] = {feel.up[1] * feel.up[0], feel.up[1] * feel.up[1] - 1.f, feel.up[1] * feel.up[2]};  // straight back from the torso
    {
        const float l = std::sqrt(behind[0] * behind[0] + behind[1] * behind[1] + behind[2] * behind[2]);
        for (float& q : behind) q = l > 0.1f && std::isfinite(l) ? q * feel.side / l : 0.f;
    }
    bool wrote = false;
    float most = 0, sunk = 0;
    uintptr_t frame = 0, map = 0;
    int asked = 0;  // the frame: 1 known, -1 not to be had
    const bool hips = k->gap > kNoGap && k->swing;
    if (hips) hipAngles(*k, reinterpret_cast<const float*>(buf + size_t(n + 1) * 48), slotNow, *k->swing);
    for (int i = 0; i < k->n; ++i) {
        Ent& e = k->e[i];
        const int slot = slotNow(e.bone);
        if (slot < 0) continue;
        float* d = reinterpret_cast<float*>(buf + size_t(slot) * 48);
        if (e.arm) {
            // The upper arm further out along its own line, from its rest place (the game never moves it from there): a
            // frame that still holds ours adds nothing. It goes into the frame too: clothes that are simulated (loose
            // sleeves) are worked out from copies of the frame, and stayed at the old width inside the arms.
            if (asked == 0) asked = jobFrame(skel, frame, map) ? 1 : -1;
            if (!quiet && (k->turn > 0 || hips || (L && k->played && L->press.elbow[e.side > 0 ? 0 : 1] > 0))) {  // (0.71.0: the arms' angles, gameplay only)
                const int fore = slotNow(e.fore);
                if (fore >= 0) {
                    const float* f = reinterpret_cast<const float*>(buf + size_t(fore) * 48);
                    float q[4];
                    memcpy(q, d, 16);
                    if (turnOut(d, f, e.side, k->turn, hips ? k->swing->hip[e.side > 0 ? 0 : 1] : -90.f, L && k->played ? L->press.elbow[e.side > 0 ? 0 : 1] : 0.f, k->played ? (1.f - g_gunUp.load(std::memory_order_relaxed)) * (1.f - g_armsAtRest.load(std::memory_order_relaxed)) : 1.f)) {  // (0.73.78: and sitting or lying)
                        wrote = true;
                        g_turned.fetch_add(1, std::memory_order_relaxed);
                        // the frame only where it holds what the routine has just read
                        const uint16_t ix = asked > 0 ? reinterpret_cast<const uint16_t*>(map + size_t(e.bone) * 12)[1] : uint16_t(0x8000);
                        if (!(ix & 0x8003) && memcmp(reinterpret_cast<const void*>(frame + size_t(ix) * 4), q, 16) == 0)
                            memcpy(reinterpret_cast<void*>(frame + size_t(ix) * 4), d, 16);
                    }
                }
            }
            if (k->shoulder == 0) continue;
            const float* b = e.t0;
            const float al = std::sqrt(b[0] * b[0] + b[1] * b[1] + b[2] * b[2]);
            if (!std::isfinite(al) || al < 0.01f) continue;
            const float kk = 1.f + k->shoulder / al;
            const float v[3] = {b[0] * kk, b[1] * kk, b[2] * kk};
            if (asked > 0 && putFrame(frame, map, e.bone, d + 4, v)) g_inFrame.fetch_add(1, std::memory_order_relaxed);
            memcpy(d + 4, v, 12);
            wrote = true;
            continue;
        }
        e.t.take(d + 4);
        const float* b = e.t.b;
        float m[3] = {(b[0] - e.t0[0]) * e.grow, (b[1] - e.t0[1]) * e.grow, (b[2] - e.t0[2]) * e.grow};
        const float len = std::sqrt(m[0] * m[0] + m[1] * m[1] + m[2] * m[2]);
        if (!std::isfinite(len)) continue;
        const float cap = e.grow < 0 ? kShrinkMost : kGrowMost;
        if (len > cap)
            for (float& x : m) x *= cap / len;
        float v[3] = {b[0] + m[0], b[1] + m[1], b[2] + m[2]};
        const int parent = e.follow > 0 && k->shoulder != 0 ? slotNow(e.parent) : -1, clav = parent >= 0 ? slotNow(e.clav) : -1;
        if (clav >= 0) {
            // along the clavicle's line (its x axis), in the parent's space; the routine has just made the object-space bones
            const float* p = reinterpret_cast<const float*>(buf + size_t(n + 1 + parent) * 48);
            const float* c = reinterpret_cast<const float*>(buf + size_t(n + 1 + clav) * 48);
            const float x[3] = {1.f, 0.f, 0.f}, back[4] = {-p[0], -p[1], -p[2], p[3]};
            float line[3], in[3];
            rotate(c, x, line), rotate(back, line, in);
            for (int a = 0; a < 3; ++a) {
                const float go = std::fabs(p[8 + a]) > 0.05f ? in[a] / p[8 + a] * k->shoulder * e.follow : 0.f;
                if (std::isfinite(go) && std::fabs(go) < 0.3f) v[a] += go;
            }
        }
        e.t.put(d + 4, v);
        if (e.skin) sunk = std::max(sunk, std::min(len, cap));
        else if (e.grow > 0) most = std::max(most, std::min(len, cap));
        e.s.take(d + 8);
        float sc[3];
        bool ok = true;
        for (int a = 0; a < 3; ++a) {
            sc[a] = e.s.b[a] + std::min(e.most, std::max(-e.most, (e.s.b[a] - e.s0[a]) * e.grow));
            ok = ok && std::isfinite(sc[a]);
        }
        if (ok) e.s.put(d + 8, sc);
        wrote = true;
    }
    if (k->nRs)  // (0.73.24) Room in Clothes' Lower Sternum is metres: the parent's size now turns it into the parent's own units (its place is
        // multiplied by that size), as the belly's live swing is. Kept as it was when the parent isn't had in this pose.
        for (int i = 0; i < k->nx; ++i) {
            Shp& e = k->x[i];
            if (e.rsUp < 0) continue;
            const int up = slotNow(e.rsUp);
            if (up < 0) continue;
            const float* P = reinterpret_cast<const float*>(buf + size_t(n + 1 + up) * 48);
            for (int a = 0; a < 3; ++a) {
                const float s = P[8 + a], m = std::isfinite(s) ? std::min(2.5f, std::max(0.4f, std::fabs(s))) : 1.f;
                e.rsK[a] = 1.f / m;  // (review: magnitude only, as the belly swing and 0.73.22 room do)
            }
        }
    if (k->nx) wrote = shapeBones(*k, buf, slotNow) || wrote;
    arms::Frame pf;
    arms::Surface pressSkin;
    bool pressNew = false;
    const float *pelvisNow = nullptr, *pelvisAt = nullptr;
    // (0.55.0) shoulder, elbow and wrist of an arm as the pose has them now: right, ahead and up from there
    auto armChain = [&](int i, const float* from, float J[3][3]) {
        const int c0 = k->armBone[i][0] >= 0 ? slotNow(k->armBone[i][0]) : -1;
        if (c0 < 0) return false;
        const float* C = reinterpret_cast<const float*>(buf + size_t(n + 1 + c0) * 48);
        float q[4], x[3];
        memcpy(q, C, 16), memcpy(x, C + 4, 12);
        for (int j = 1; j < 4; ++j) {
            const int s2 = k->armBone[i][j] >= 0 ? slotNow(k->armBone[i][j]) : -1;
            if (s2 < 0) return false;
            const float* d = reinterpret_cast<const float*>(buf + size_t(s2) * 48);
            float v[3], t[4];
            if (!unit(q) || !unit(d)) return false;
            rotate(q, d + 4, v);
            for (int a = 0; a < 3; ++a) x[a] += v[a];
            quatMul(q, d, t), memcpy(q, t, 16);
            const float g2[3] = {x[0] - from[0], x[1] - from[1], x[2] - from[2]};
            J[j - 1][0] = arms::dot(g2, pf.right), J[j - 1][1] = arms::dot(g2, pf.ahead), J[j - 1][2] = arms::dot(g2, pf.up);
            if (!std::isfinite(J[j - 1][0] + J[j - 1][1] + J[j - 1][2])) return false;
        }
        return true;
    };
    bool chained = false;  // (this pose has taken them)
    if (L && k->played && k->touch.ok && feel.side > 0) {  // what presses on what (press.inc)
        const int at = slotNow(k->torso[0]);
        Press& pr = L->press;
        memcpy(pf.up, feel.up, 12);
        for (int a = 0; a < 3; ++a) pf.ahead[a] = (a == 1 ? 1.f : 0.f) - feel.up[1] * feel.up[a];
        bool facing = arms::norm(pf.ahead);
        if (facing) arms::cross(pf.ahead, pf.up, pf.right);
        // Not upright: which way they face can't be told from the way up alone (on the back or the front, rolled over). The two hip joints say it (0.60.0)
        if (const float tilt = 1.f - Press::ease(feel.up[2], 0.60f, 0.85f); at >= 0 && (tilt > 0 || !facing)) {
            const int l = slotNow(k->legs[0]), r = slotNow(k->legs[1]);
            if (l >= 0 && r >= 0) {
                const float *A = reinterpret_cast<const float*>(buf + size_t(n + 1 + l) * 48) + 4, *B = reinterpret_cast<const float*>(buf + size_t(n + 1 + r) * 48) + 4;
                float R[3] = {B[0] - A[0], B[1] - A[1], B[2] - A[2]};
                const float along = arms::dot(R, pf.up);
                for (int a = 0; a < 3; ++a) R[a] -= along * pf.up[a];
                if (arms::norm(R)) {
                    const float w = facing ? tilt : 1.f;
                    for (int a = 0; a < 3; ++a) R[a] = R[a] * w + (facing ? pf.right[a] * (1.f - w) : 0.f);
                    if (arms::norm(R)) memcpy(pf.right, R, 12), arms::cross(pf.up, pf.right, pf.ahead), facing = arms::norm(pf.ahead);
                }
            }
        }
        if (at >= 0 && facing) {
            const float* O = reinterpret_cast<const float*>(buf + size_t(n + 1 + at) * 48) + 4;
            const double now = clockNow(), gone = now - pr.at;
            if (gone < 0 || gone > 0.002) {
                const float much = g_lapAmt.load(std::memory_order_relaxed), sits = Press::ease(L->sit, 0.2f, 0.9f);
                float lift[2] = {}, P[arms::kTouchRows][arms::kTouchCols][3];
                arms::Surface none;
                int leg[4];
                bool ok = much > 0 && sits > 0;
                for (int i = 0; i < 4 && ok; ++i) leg[i] = slotNow(k->legs[i]), ok = leg[i] >= 0;
                if (ok && surfaceNow(k->touch, buf, n, slotNow, pf, O, none, P)) {
                    auto own = [&](const float* g, float* o) { const float v[3] = {g[0] - O[0], g[1] - O[1], g[2] - O[2]}; o[0] = arms::dot(v, pf.right), o[1] = arms::dot(v, pf.ahead), o[2] = arms::dot(v, pf.up); };
                    float H[2][3], K[2][3], r[2], p[16][3];
                    int np = 0;
                    for (int i = 0; i < 2; ++i) {
                        own(reinterpret_cast<const float*>(buf + size_t(n + 1 + leg[i]) * 48) + 4, H[i]), own(reinterpret_cast<const float*>(buf + size_t(n + 1 + leg[i + 2]) * 48) + 4, K[i]);
                        float q[3], u[3], l2 = 0, t = 0, d2 = 0;  // how thick: the skin in front of the thigh, from the line hip to knee
                        own(P[7][i], q);
                        for (int a = 0; a < 3; ++a) u[a] = K[i][a] - H[i][a], l2 += u[a] * u[a], t += (q[a] - H[i][a]) * u[a];
                        for (int a = 0; a < 3; ++a) { const float x = q[a] - H[i][a] - u[a] * t / std::max(0.01f, l2); d2 += x * x; }
                        r[i] = std::min(0.20f, std::max(0.06f, std::sqrt(d2)));
                    }
                    for (int c = 0; c < 3; ++c) own(P[1][c], p[np++]);
                    for (int row = 2; row < 4; ++row) for (int c : {0, 1, 2, 3, 16}) own(P[row][c], p[np++]);
                    own(P[4][16], p[np++]);
                    Press::need(H, K, r, p, np, &lift[0], &lift[1]);
                }
                for (int i = 0; i < 2; ++i) pr.lapTo[i] = std::isfinite(lift[i]) ? std::min(0.060f + 0.035f * much, 0.95f * much * lift[i]) * sits : 0.f;
                const float dt = gone > 0 && gone < 0.25 ? float(gone) : 0.f;
                {   // 0.46.0: arms against the sides, what is ahead, how thick the thighs are
                    const float byFore = g_foreAmt.load(std::memory_order_relaxed);  // (0.73.74) Arms Into the Belly
                    const float bySide = g_sideAmt.load(std::memory_order_relaxed), byWall = g_wallAmt.load(std::memory_order_relaxed), g = 1.f - std::exp(-dt / 0.08f);
                    float Q[arms::kTouchRows][arms::kTouchCols][3];
                    pressSkin.ok = false;
                    const bool wants = bySide > 0 || byWall > 0 || g_chestOn.load(std::memory_order_relaxed) > 0 || g_legsAmt.load(std::memory_order_relaxed) > 0 ||
                                       g_backAmt.load(std::memory_order_relaxed) + g_lieAmt.load(std::memory_order_relaxed) + g_wheelAmt.load(std::memory_order_relaxed) + g_peopleAmt.load(std::memory_order_relaxed) + g_shelfR.load(std::memory_order_relaxed) + g_doorTuck.load(std::memory_order_relaxed) > 0;
                    if (wants && !surfaceNow(k->touch, buf, n, slotNow, pf, O, pressSkin, Q)) pressSkin.ok = false;
                    pressNew = true;
                    auto own = [&](const float* g2, float* o) { const float v[3] = {g2[0] - O[0], g2[1] - O[1], g2[2] - O[2]}; o[0] = arms::dot(v, pf.right), o[1] = arms::dot(v, pf.ahead), o[2] = arms::dot(v, pf.up); };
                    float wrist[2][3] = {};
                    bool wristOk[2] = {};
                    for (int i = 0; i < 2; ++i) {
                        pr.armOk[i] = false;
                        float deep = 0, upper = 0;
                        bool touches = false;
                        if (const int lg = slotNow(k->legs[i]), kn = slotNow(k->legs[i + 2]); pressSkin.ok && lg >= 0 && kn >= 0) {
                            const float *H = reinterpret_cast<const float*>(buf + size_t(n + 1 + lg) * 48) + 4, *K = reinterpret_cast<const float*>(buf + size_t(n + 1 + kn) * 48) + 4;
                            float u[3], l2 = 0, t = 0, d2 = 0;
                            for (int a = 0; a < 3; ++a) u[a] = K[a] - H[a], l2 += u[a] * u[a], t += (Q[7][i][a] - H[a]) * u[a];
                            for (int a = 0; a < 3; ++a) { const float x = Q[7][i][a] - H[a] - u[a] * t / std::max(0.01f, l2); d2 += x * x; }
                            if (std::isfinite(d2)) pr.thick[i] += (std::min(0.20f, std::max(0.06f, std::sqrt(d2))) - pr.thick[i]) * g;
                        }
                        int at4[4];
                        bool all = pressSkin.ok && L->arm[i].w < 0.30f && L->sit < 0.5f;
                        for (int j = 0; j < 4 && all; ++j) at4[j] = k->armBone[i][j] >= 0 ? slotNow(k->armBone[i][j]) : -1, all = at4[j] >= 0;
                        const bool arms_ = all;
                        all = pressSkin.ok;  // (seated the arms are still wanted, for the wheel)
                        for (int j = 0; j < 4 && all; ++j) at4[j] = k->armBone[i][j] >= 0 ? slotNow(k->armBone[i][j]) : -1, all = at4[j] >= 0;
                        wristOk[i] = false;
                        if (all) {
                            const float* C = reinterpret_cast<const float*>(buf + size_t(n + 1 + at4[0]) * 48);
                            float q[4], x[3], J[3][3];
                            memcpy(q, C, 16), memcpy(x, C + 4, 12);
                            for (int j = 1; j < 4 && all; ++j) {
                                const float* d = reinterpret_cast<const float*>(buf + size_t(at4[j]) * 48);
                                float v[3], t[4];
                                all = unit(q) && unit(d);
                                rotate(q, d + 4, v);
                                for (int a = 0; a < 3; ++a) x[a] += v[a];
                                quatMul(q, d, t), memcpy(q, t, 16), own(x, J[j - 1]);
                            }
                            if (all && std::isfinite(J[0][0] + J[1][0] + J[2][0] + J[0][2] + J[1][2] + J[2][2])) {
                                memcpy(wrist[i], J[2], 12), wristOk[i] = true;
                                if (arms_) memcpy(pr.armAt[i][0], J[0], 12), memcpy(pr.armAt[i][1], J[1], 12), pr.armOk[i] = true;
                                float p[3], out[3];
                                if (arms_ && bySide > 0 && Press::arm(pressSkin, J[0], J[1], J[2], k->part, p, out, &deep, &upper)) {
                                    touches = true;
                                    if (byFore <= 0) pr.touch(2 + i, p, out, std::min(0.035f, 0.60f * deep * bySide), 0.f, dt);  // (as before 0.73.74)
                                    for (int a = 0; a < 3; ++a) pr.armWay[i][a] += (out[a] - pr.armWay[i][a]) * g;
                                    if (k->played && deep * bySide > g_pressMost[0].load(std::memory_order_relaxed)) g_pressMost[0].store(deep * bySide, std::memory_order_relaxed);
                                }
                            }
                        }
                        // (0.73.74) Arms Into the Belly: the upper arm and the forearm each their own dent, all round the belly and the waist (the
                        // two were one, between them, and 3.5 cm deep at most: aiming, the upper arm was 8 cm and more into her side, the 0.73.71
                        // log). As deep as the arm is in, up to 3.5 cm at the first stages and 11 at Max, so the flesh takes the arm in
                        bool upIn = false, foreIn = false;
                        if (byFore > 0 && arms_ && wristOk[i] && pr.armOk[i]) {
                            const float fat = std::min(1.f, k->part), cap = 0.035f + 0.075f * fat, gain = 0.85f * std::min(2.f, byFore);
                            float p2[3], o2[3], d2 = 0;
                            if (Press::segment(pressSkin, pr.armAt[i][0], pr.armAt[i][1], 0.044f + 0.016f * fat, 0.040f + 0.008f * fat, 0.45f, p2, o2, &d2) && d2 > 0.002f) {
                                pr.touch(2 + i, p2, o2, std::min(cap, gain * d2), 0.f, dt), upIn = true;
                                if (k->played && d2 > g_foreMost[0].load(std::memory_order_relaxed)) g_foreMost[0].store(d2, std::memory_order_relaxed);
                            }
                            if (Press::segment(pressSkin, pr.armAt[i][1], wrist[i], 0.038f + 0.006f * fat, 0.028f, 0.08f, p2, o2, &d2) && d2 > 0.002f) {
                                pr.touch(6 + i, p2, o2, std::min(cap, gain * d2), 0.f, dt), foreIn = true;
                                if (k->played && d2 > g_foreMost[1].load(std::memory_order_relaxed)) g_foreMost[1].store(d2, std::memory_order_relaxed);
                            }
                            if (upIn || foreIn) touches = true;
                        }
                        if (byFore > 0 && !upIn) pr.leave(2 + i);
                        if (!foreIn) pr.leave(6 + i);
                        if (!touches) pr.leave(2 + i);
                        {   // more than flesh gives way: the arm itself goes further out, until it is only that deep (turnOut, next frame)
                            const float d = touches ? deep : 0.f, more = d > 0.030f ? (d - 0.030f) * 150.f * bySide : d < 0.020f ? -pr.elbow[i] : 0.f;
                            pr.elbow[i] = std::min(16.f, std::max(0.f, pr.elbow[i] + more * (1.f - std::exp(-dt / (more > 0 ? 0.30f : 1.2f)))));
                            if (k->swing) k->swing->more[i] = pr.elbow[i];
                        }
                        pr.armOut[i] += (std::min(0.018f, 0.35f * upper * bySide) - pr.armOut[i]) * g;
                    }
                    auto fresh = [&](const std::atomic<int64_t>& t, double most) { const double gone2 = now - double(t.load(std::memory_order_relaxed)) * 1e-6; return gone2 >= 0 && gone2 < most; };
                    auto note = [&](int i, float v) { if (v > g_pressMore[i].load(std::memory_order_relaxed)) g_pressMore[i].store(v, std::memory_order_relaxed); };
                    const float U[3] = {pf.right[2], pf.ahead[2], pf.up[2]};  // the world's way up, as the body sees it
                    const float stands = Press::ease(U[2], 0.55f, 0.85f), lies = 1.f - Press::ease(std::fabs(U[2]), 0.30f, 0.60f), part = std::min(1.f, k->part);
                    const int ride = g_rideKind.load(std::memory_order_relaxed);
                    g_pelvisUp.store(O[2], std::memory_order_relaxed);
                    // the steering wheel, from the two hands on it (no name of a bone or a part is needed): its lower edge, under their middle and nearer
                    const float byWheel = g_wheelAmt.load(std::memory_order_relaxed);
                    if (pressSkin.ok && ride == 2 && byWheel > 0 && wristOk[0] && wristOk[1] && L->sit > 0.5f) {
                        const float wide2 = wrist[1][0] - wrist[0][0], far2 = 0.5f * (wrist[0][1] + wrist[1][1]), off = std::fabs(wrist[0][1] - wrist[1][1]) + std::fabs(wrist[0][2] - wrist[1][2]);
                        if (wide2 > 0.14f && wide2 < 0.55f && far2 > 0.15f && far2 < 0.75f && off < 0.30f) {
                            float H[3], l2 = 0;  // the world's level ahead
                            for (int a = 0; a < 3; ++a) H[a] = (a == 1 ? 1.f : 0.f) - U[1] * U[a], l2 += H[a] * H[a];
                            for (int a = 0; a < 3; ++a) {
                                const float to2 = 0.5f * (wrist[0][a] + wrist[1][a]) - 0.17f * 0.91f * U[a] - 0.17f * 0.42f * H[a] / std::sqrt(std::max(0.01f, l2));
                                pr.wheel[a] = pr.wheelOk ? pr.wheel[a] + (to2 - pr.wheel[a]) * (1.f - std::exp(-dt / 0.4f)) : to2;
                            }
                            pr.wheelOk = true;
                        }
                    }
                    if (ride != 2) pr.wheelOk = false;
                    if (pressSkin.ok && byWheel > 0 && pr.wheelOk && ride == 2 && L->sit > 0.5f) {  // (a hand off it for a moment: it stays where it was)
                        float gap[3];
                        for (int i = 0; i < 3; ++i) gap[i] = pr.wheel[1] - 0.015f + 1.2f * std::max(0.f, std::fabs(Press::kWallUp[i] - pr.wheel[2]) - 0.05f);
                        pr.ahead(pressSkin, gap, byWheel, dt, 0.8f, 0.f, 0.055f);  // (0.47.0 pressed it in by up to 13 cm)
                        for (float q : pr.wall) note(3, q);
                    } else if (pressSkin.ok && byWall > 0 && fresh(g_wallSeen, 0.3) && L->sit < 0.2f && stands > 0.5f) {
                        float gap[3], least = 9.f;  // (seen from the middle of the skeleton, the pelvis is a little off that)
                        for (int i = 0; i < 3; ++i) gap[i] = g_wallGap3[i].load(std::memory_order_relaxed) - arms::dot(O, pf.ahead), least = std::min(least, gap[i]);
                        if (k->played) g_reachOut.store(Press::body(pressSkin, 0.f, 0.05f) + arms::dot(O, pf.ahead), std::memory_order_relaxed);
                        if (g_capNow.load(std::memory_order_relaxed) > 0) pr.ahead(pressSkin, gap, std::min(1.f, byWall), dt, 1.45f, 0.040f, 0.14f);  // (0.51.0: they really get there, so no more than what is in the way; 0.73.63: more, was 1.10, 0.018, 0.10)
                        else pr.ahead(pressSkin, gap, byWall, dt);
                        if (least < g_frontGap.load(std::memory_order_relaxed)) g_frontGap.store(least, std::memory_order_relaxed), g_frontReach.store(Press::body(pressSkin, 0.f, 0.05f), std::memory_order_relaxed);
                        for (float q : pr.wall) if (q > g_pressMost[3].load(std::memory_order_relaxed)) g_pressMost[3].store(q, std::memory_order_relaxed);
                    } else if (pressSkin.ok && byWall > 0 && fresh(g_deskSeen, 1.2) && L->sit >= 0.2f && stands > 0.5f && !ride && g_deskAt.load(std::memory_order_relaxed) < 2.f) {
                        // (0.52.0) seated at a counter or a table: its edge, as far as it is as high as each of the three heights
                        const float dn[2] = {g_deskN[0].load(std::memory_order_relaxed), g_deskN[1].load(std::memory_order_relaxed)}, dAt = g_deskAt.load(std::memory_order_relaxed), dTop = g_deskTop.load(std::memory_order_relaxed), go = pf.ahead[0] * dn[0] + pf.ahead[1] * dn[1];
                        float gap[3] = {9.f, 9.f, 9.f};
                        for (int i = 0; i < 3 && go > 0.5f; ++i) {
                            float q[3];
                            for (int a = 0; a < 3; ++a) q[a] = O[a] + pf.up[a] * Press::kWallUp[i];
                            const float t = (dAt - q[0] * dn[0] - q[1] * dn[1]) / go;
                            if (t > 0.05f && q[2] + pf.ahead[2] * t < dTop + 0.01f) gap[i] = t;
                        }
                        pr.ahead(pressSkin, gap, std::min(1.f, byWall), dt, 1.4f, 0.025f, 0.14f);  // (0.73.63: more, was 1.0, 0.010, 0.10)
                        for (float q : pr.wall) if (q > g_pressMost[3].load(std::memory_order_relaxed)) g_pressMost[3].store(q, std::memory_order_relaxed);
                    } else pr.noWall(dt);
                    // behind: the back of a vehicle's seat, where a slim back would be; on foot or on a chair what the ray has seen. Beside: the rays
                    const float byBack = g_backAmt.load(std::memory_order_relaxed), sits2 = Press::ease(L->sit, 0.3f, 0.8f);
                    for (int i = 0; i < 3; ++i) {
                        const float nn[3][3] = {{0, -1, 0}, {-1, 0, 0}, {1, 0, 0}};
                        float reach = 0.15f, gap2 = 9.f;
                        if (pressSkin.ok && byBack > 0) {
                            reach = i == 0 ? std::max(pressSkin.out(3.1415f, -0.10f), std::max(pressSkin.out(2.85f, -0.10f), pressSkin.out(-2.85f, -0.10f)) * 0.96f) : std::max(pressSkin.out(i == 1 ? -1.5708f : 1.5708f, -0.08f), pressSkin.out(i == 1 ? -1.5708f : 1.5708f, 0.04f));
                            if (ride) gap2 = i == 0 ? reach - sits2 * std::max(0.f, reach - 0.135f) : 9.f;
                            else if (stands > 0.5f && fresh(g_sideSeen[i], 0.8)) gap2 = g_sideGap[i].load(std::memory_order_relaxed) - (i == 0 ? -arms::dot(O, pf.ahead) : i == 1 ? -arms::dot(O, pf.right) : arms::dot(O, pf.right));
                        }
                        if (const float tuck = g_doorTuck.load(std::memory_order_relaxed); tuck > 0 && pressSkin.ok && !ride) gap2 = std::min(gap2, reach - (i == 0 ? 0.022f : 0.035f) * tuck);
                        pr.lean(i, nn[i], reach, gap2, pressSkin.ok && g_doorTuck.load(std::memory_order_relaxed) > 0 ? std::max(1.f, byBack) : byBack, 0.060f, dt), note(i == 0 ? 0 : 1, pr.flat[i].w);
                    }
                    if (const double ago = now - g_tapeAt[0]; pressSkin.ok && !ride && U[2] > 0.96f && L->sit < 0.05f && (ago > 0.5 || ago < 0)) {  // round the body, twice a second (0.60.0)
                        g_tapeAt[0] = now;
                        float waist = 9.f, belly = 0, hips = 0;
                        for (float h : {0.115f, 0.095f, 0.075f}) waist = std::min(waist, tapeRound(pressSkin, h));
                        for (float h : {0.050f, 0.020f, -0.015f}) belly = std::max(belly, tapeRound(pressSkin, h));
                        for (float h : {-0.080f, -0.110f, -0.140f}) hips = std::max(hips, tapeRound(pressSkin, h));
                        tapeKeep(k->whom ? 1 : 0, 1, waist), tapeKeep(k->whom ? 1 : 0, 2, belly), tapeKeep(k->whom ? 1 : 0, 3, hips);
                    }
                    {   // the ground or a bed under somebody lying: as far off as a slim body lies
                        const float byLie = g_lieAmt.load(std::memory_order_relaxed) * (pressSkin.ok && !ride ? lies : 0.f), g3 = 1.f - std::exp(-dt / 0.35f);
                        float dn[3] = {-U[0], -U[1], -U[2]}, reach = 0.15f, gap2 = 9.f;
                        if (byLie > 0) {
                            const float l = std::sqrt(std::max(0.01f, dn[0] * dn[0] + dn[1] * dn[1])), a = std::atan2(dn[0], dn[1]);
                            reach = std::max(pressSkin.out(a, -0.08f), pressSkin.out(a, 0.04f)), gap2 = dn[1] < 0 ? 0.125f : 0.12f, gap2 += 0.03f * std::fabs(dn[0]) / l;
                            for (int q = 0; q < 3; ++q) pr.down[q] = pr.settle < 0.001f ? dn[q] : pr.down[q] + (dn[q] - pr.down[q]) * g3;
                        } else memcpy(dn, pr.flat[3].n, 12);
                        pr.lean(3, dn, reach, gap2, byLie, 0.065f, dt), note(2, pr.flat[3].w);
                        const float byFall = k->belly > 0 ? g_fallAmt.load(std::memory_order_relaxed) : 0.f;
                        pr.settle += (0.038f * part * byLie * (1.f + 0.6f * std::min(2.f, byFall)) - pr.settle) * g3;
                        pr.fall(U, byFall, part, dt, g_fallFeet.load(std::memory_order_relaxed), bellyTypeOf(k->npc, k->whom));
                        if (byFall > 0) {
                            const float m[2] = {std::sqrt(arms::dot(pr.spill, pr.spill)), std::sqrt(std::max(arms::dot(pr.bust[0], pr.bust[0]), arms::dot(pr.bust[1], pr.bust[1])))};
                            for (int q = 0; q < 2; ++q) if (m[q] > g_fallMost[q].load(std::memory_order_relaxed)) g_fallMost[q].store(m[q], std::memory_order_relaxed);
                        }
                        if (pr.settle < 0.0002f) pr.settle = 0;
                        note(2, pr.settle);
                    }
                    if (k->played) {  // (0.52.0) how far back they lean, all in all: for the belly as a shelf
                        const float back = std::atan2(-pf.up[1], std::max(0.05f, pf.up[2])) - L->shown[1], had = g_backLean.load(std::memory_order_relaxed);
                        if (std::isfinite(back)) g_backLean.store(had + (back - had) * (1.f - std::exp(-dt / 0.35f)), std::memory_order_relaxed);
                    }
                    if (k->played) g_shelfNo.store(!pressSkin.ok ? 1 : U[2] <= 0.5f ? 2 : L->sit <= 0.5f ? 5 : 4, std::memory_order_relaxed);
                    if (const float r = g_shelfR.load(std::memory_order_relaxed); r > 0 && pressSkin.ok && U[2] > 0.5f && L->sit > 0.5f) {  // something stands on the belly, or is to
                        float H[3], l2 = 0, y, z, slope;
                        for (int a = 0; a < 3; ++a) H[a] = (a == 1 ? 1.f : 0.f) - U[1] * U[a], l2 += H[a] * H[a];
                        for (float& q : H) q /= std::sqrt(std::max(0.01f, l2));
                        if (Press::shelf(pressSkin, U, H, r, std::max(0.f, std::max(pr.wall[1], pr.wall[2])), &y, &z, &slope)) {
                            const double was = double(g_shelfSeen.load(std::memory_order_relaxed)) * 1e-6;
                            const float g4 = now - was > 0.3 || now < was ? 1.f : 1.f - std::exp(-dt / 0.18f), half = g_shelfHalf.load(std::memory_order_relaxed);
                            for (int a = 0; a < 3; ++a) {
                                const float to2 = O[a] + (pf.right[a] * H[0] + pf.ahead[a] * H[1] + pf.up[a] * H[2]) * y + (a == 2 ? z + half - 0.006f : 0.f), had = g_shelfAt[a].load(std::memory_order_relaxed);
                                g_shelfAt[a].store(had + (to2 - had) * g4, std::memory_order_relaxed);
                            }
                            const float lean2 = g_shelfTip.load(std::memory_order_relaxed), want2 = (g_shelfKind.load(std::memory_order_relaxed) == 3 ? 0.95f : 0.35f) * std::min(0.95f, slope);
                            g_shelfTip.store(lean2 + (want2 - lean2) * g4, std::memory_order_relaxed), g_shelfFall.store(g_shelfFall.load(std::memory_order_relaxed) + (slope - g_shelfFall.load(std::memory_order_relaxed)) * (g4 >= 1.f ? 1.f : 1.f - std::exp(-dt / 0.6f)), std::memory_order_relaxed), g_shelfSeen.store(int64_t(now * 1e6), std::memory_order_relaxed);
                        }
                    }
                    for (int i = 0; i < 2; ++i) {  // people: round, about 20 cm thick with the arms
                        const float byWho = g_peopleAmt.load(std::memory_order_relaxed), x = g_who[i][0].load(std::memory_order_relaxed) - arms::dot(O, pf.right), y = g_who[i][1].load(std::memory_order_relaxed) - arms::dot(O, pf.ahead), d = std::sqrt(x * x + y * y);
                        float deep = 0;
                        if (pressSkin.ok && byWho > 0 && !ride && stands > 0.5f && d > 0.1f && d < 1.f && fresh(g_whoSeen, 0.3)) {
                            const float a = std::atan2(x, y), b = Press::body(pressSkin, a, 0.03f);
                            deep = std::min(0.05f, 0.9f * byWho * std::max(0.f, b + 0.20f - d));
                            if (deep > 0.002f) {
                                const float q[3] = {b * x / d, b * y / d, 0.03f}, o[3] = {x / d, y / d, 0.f};
                                pr.touch(4 + i, q, o, deep, 0.f, dt), note(4, deep);
                            }
                        }
                        if (!(deep > 0.002f)) pr.leave(4 + i);
                    }
                    {   // the crease: sitting, or the torso bent ahead
                        const float bent = std::max(sits2, Press::ease(U[1] * -1.f, 0.25f, 0.70f) * (1.f - lies));
                        pr.fold += (0.050f * part * g_foldAmt.load(std::memory_order_relaxed) * bent - pr.fold) * (1.f - std::exp(-dt / 0.25f)), note(5, pr.fold);
                        if (pr.fold < 0.0002f) pr.fold = 0;
                    }
                }
                if (const int l = g_landings.load(std::memory_order_acquire); k->played && l != L->landSeen) {
                    if (L->landSeen >= 0) pr.land(g_landHard.load(std::memory_order_relaxed));
                    L->landSeen = l;
                }
                pr.step(dt), pr.at = now;
                if (const float m = std::max(pr.lap[0], pr.lap[1]); m > g_lapMost.load(std::memory_order_relaxed)) g_lapMost.store(m, std::memory_order_relaxed);
                if (const float m = std::max(pr.hand[0].d, pr.hand[1].d); m > g_giveMost.load(std::memory_order_relaxed)) g_giveMost.store(m, std::memory_order_relaxed);
            }
            if (pr.any()) pelvisNow = O;
            pelvisAt = O;
        }
    }
    // How far each point of the skin goes with all that, from the skin's own bones; clothes then go as far as the skin below them (pressUnder).
    float went[arms::kTouchRows][arms::kTouchCols][3];
    // how far a bone goes with all that (the skeleton's space). P, d: the bone above it, its own place; mid: where its skin lies; lap, hand: its shares
    auto pressOf = [&](const float* P, const float* d, const float* mid, float lap, float hand, float* o) {
        o[0] = o[1] = o[2] = 0;
        float in[3] = {d[4] * P[8], d[5] * P[9], d[6] * P[10]}, g[3], p[3], a1[3], a2[3];
        if (mid[0] != 0 || mid[1] != 0 || mid[2] != 0) {
            const float own[3] = {mid[0] * d[8], mid[1] * d[9], mid[2] * d[10]};
            float l[3];
            rotate(d, own, l);
            for (int a = 0; a < 3; ++a) in[a] += l[a] * P[8 + a];
        }
        rotate(P, in, g);
        for (int a = 0; a < 3; ++a) g[a] += P[4 + a] - pelvisNow[a];
        p[0] = arms::dot(g, pf.right), p[1] = arms::dot(g, pf.ahead), p[2] = arms::dot(g, pf.up);
        L->press.onLap(p, a1), L->press.underHands(p, a2);
        float a3[3], a4[3], a5[3], a6[3], a7[3];
        L->press.onSpill(p, a7);
        L->press.onWall(p, a3), L->press.onFlats(p, a4), L->press.onFold(p, a5), L->press.onSquash(p, a6);
        for (int a = 0; a < 3; ++a) a1[a] = (a1[a] + a3[a] + a5[a]) * lap + (a2[a] + a4[a] + a6[a] + a7[a]) * hand;
        for (int a = 0; a < 3; ++a) o[a] = pf.right[a] * a1[0] + pf.ahead[a] * a1[1] + pf.up[a] * a1[2];
        if (!std::isfinite(o[0] + o[1] + o[2])) o[0] = o[1] = o[2] = 0;
    };
    if (pelvisNow) {
        float by[arms::kTouchBones][3] = {};
        auto of = [&](int bone, int parent, const float* mid, float lap, float hand) {
            const int slot = slotNow(bone), up = slotNow(parent);
            if (slot < 0 || up < 0 || (mid[0] == 0 && mid[1] == 0 && mid[2] == 0)) return;
            for (int i = 0; i < k->touch.nb; ++i) if (k->touch.bone[i] == bone) { pressOf(reinterpret_cast<const float*>(buf + size_t(n + 1 + up) * 48), reinterpret_cast<const float*>(buf + size_t(slot) * 48), mid, lap, hand, by[i]); break; }
        };
        if (k->belly > 0 && k->swing) for (int i = 0; i < k->nw; ++i) if (k->w[i].press > 0) of(k->w[i].bone, k->w[i].parent, k->w[i].mid, k->w[i].press, 1.f);
        if (k->swing) for (int i = 0; i < k->nb; ++i) if (k->b[i].spring / 2 == 1) of(k->b[i].bone, k->b[i].parent, k->b[i].mid, 0.f, std::min(1.f, 1.2f * std::max(k->b[i].share, k->b[i].seat)));
        for (int r = 0; r < arms::kTouchRows; ++r) for (int c = 0; c < k->touch.cols[r]; ++c) {
            const arms::TouchPoint& p = k->touch.p[r][c];
            for (int a = 0; a < 3; ++a) { went[r][c][a] = 0; for (int b = 0; b < p.n; ++b) went[r][c][a] += by[p.bone[b]][a] * p.share[b]; }
        }
    }
    auto pressUnder = [&](const arms::TouchNear& s, float* o) { o[0] = o[1] = o[2] = 0; for (int j = 0; j < s.n; ++j) for (int a = 0; a < 3; ++a) o[a] += 0.95f * s.share[j] * went[s.row[j]][s.col[j]][a]; };
    auto bounced = [&](float amt0) { const float amt = amt0 * curveBy(k->part), by = k->played ? g_bounce.load(std::memory_order_relaxed) : 1.f; return by > 1.f ? std::max(amt, std::min(2.f, amt * by)) : amt * by; };
    if (k->played) for (int j = 0; j < k->nbf; ++j) k->bf[j].liveOn = false, k->bf[j].from = 0;  // (0.73.19) until the belly's springs say otherwise
    if (k->belly > 0 && k->swing && k->nw) {
        // The bones above the belly's aren't moved here, so their object-space places, just made by the routine, hold.
        float to[2][3] = {};
        bool has[2] = {};
        for (int i = 0; i < 2; ++i) {
            const int a = slotNow(k->anchor[i]), up = slotNow(k->above[i]);
            if (a < 0 || up < 0) continue;
            const float* d = reinterpret_cast<const float*>(buf + size_t(a) * 48);
            const float* P = reinterpret_cast<const float*>(buf + size_t(n + 1 + up) * 48);
            const float in[3] = {d[4] * P[8], d[5] * P[9], d[6] * P[10]};
            rotate(P, in, to[i]);
            for (int c = 0; c < 3; ++c) to[i][c] += P[4 + c];
            has[i] = true;
        }
        Swing& w = *k->swing;
        Feel own = feel;
        own.mom = k->bellyMom, own.grav = k->bellyGrav;
        const float firm = k->played ? g_fullFirm.load(std::memory_order_relaxed) : 0.f, bt = bellyTypeOf(k->npc, k->whom);
        if (bt == 0) swingStep(w, to, has, bounced(k->belly) * (1.f - 0.2f * firm), k->hz * (1.f + 0.25f * firm), k->zeta * (1.f + 0.4f * firm), own, k->heavy);
        else {  // (0.73.0) Belly Type on top of the firmness of a full belly, within limits, whatever the mix
            own.grav *= Press::byType(bt, 0.70f, 0.85f);
            const float amt = std::min(1.35f, std::max(0.5f, (1.f - 0.2f * firm) * Press::byType(bt, 0.80f, 1.10f))), hz = std::min(1.8f, std::max(0.7f, (1.f + 0.25f * firm) * Press::byType(bt, 1.30f, 0.82f))),
                        ze = std::min(2.2f, std::max(0.6f, (1.f + 0.4f * firm) * Press::byType(bt, 1.55f, 0.70f)));
            swingStep(w, to, has, bounced(k->belly) * amt, k->hz * hz, k->zeta * ze, own, k->heavy * Press::byType(bt, 0.75f, 1.20f));
        }
        float gave[kWobs][3];
        const float swingFollow = g_followSwing.load(std::memory_order_relaxed);
        float ahead[3] = {-feel.up[1] * feel.up[0], 1.f - feel.up[1] * feel.up[1], -feel.up[1] * feel.up[2]};  // the belly's way out, as a breath's
        {
            const float l = std::sqrt(ahead[0] * ahead[0] + ahead[1] * ahead[1] + ahead[2] * ahead[2]);
            for (float& q : ahead) q = l > 0.1f && std::isfinite(l) ? q * feel.side / l : 0.f;
        }
        if (pelvisNow) memset(gave, 0, sizeof(float) * 3 * size_t(k->nw));
        for (int i = 0; i < k->nw; ++i) {
            Wob& b = k->w[i];
            b.nowOk = false;
            const int slot = slotNow(b.bone), up = slotNow(b.parent);
            if (slot < 0 || up < 0) continue;
            const float* P = reinterpret_cast<const float*>(buf + size_t(n + 1 + up) * 48);
            float o[3], in[3];
            const float share = b.share * (b.cloth ? swingFollow : 1.f);
            for (int a = 0; a < 3; ++a) o[a] = (w.off[0][a] * (1.f - b.mix) + w.off[1][a] * b.mix + airBelly[a]) * share;
            if (b.cloth && b.lag < 1.f) {  // (0.71.8) swinging back in: the clothes lag behind as before
                const float in = o[0] * ahead[0] + o[1] * ahead[1] + o[2] * ahead[2];
                if (in < 0) for (int a = 0; a < 3; ++a) o[a] -= (1.f - b.lag) * in * ahead[a];
            }
            if (pelvisNow) {
                if (b.press > 0) pressOf(P, reinterpret_cast<const float*>(buf + size_t(slot) * 48), b.mid, b.press, 1.f, gave[i]);
                else pressUnder(b.skin, gave[i]);
                for (int a = 0; a < 3; ++a) o[a] += gave[i][a] - (b.over >= 0 ? gave[b.over][a] : 0.f);
            }
            const float back[4] = {-P[0], -P[1], -P[2], P[3]};
            rotate(back, o, in);
            float* d = reinterpret_cast<float*>(buf + size_t(slot) * 48) + 4;
            float v[3];
            bool ok = true;
            for (int a = 0; a < 3; ++a) v[a] = d[a] + (std::fabs(P[8 + a]) > 0.05f ? in[a] / P[8 + a] : 0.f), ok = ok && std::isfinite(v[a]) && std::fabs(v[a] - d[a]) < 0.45f;
            if (!ok) continue;
            for (int a = 0; a < 3; ++a) b.now[a] = v[a] - d[a];
            b.nowOk = true;
            memcpy(b.t.b, d, 12);
            b.t.put(d, v);
            wrote = true;
        }
        // (0.73.19) Cloth Follows Belly: the belly's swing at each of its bones, now, local. The game's cloth is worked out from its copies of the
        // animation, which never get this: the hem's anchors stood still while the belly bobbed with every step. A bone the belly physics moves
        // itself (a garment's GM_*_C_Spine0/Pelvis_*) takes exactly what it got just now, so its skinned and its simulated cloth go together; any
        // other one the skin's swing near it (the belly's skin bones' shares, as at rest around it), turned into its parent's frame.
        // (0.73.20) Not the garment bone's own swing any more: those bones lie at the belly's sides and edges and took a fifth of the swing (at most
        // ~19 mm while the belly swung 75 mm and more), so the hem lagged and the belly came through it on every step. Now each takes the belly's
        // front: the springs at full share (as the front skin, BM_Stomach_low, takes them; the point "belly swung by up to" measures), mixed upper
        // and lower as the skin near it is (its nearest skin bones, weighed by how near), and at least that in the two ways the hem has to clear:
        // forward, as it swings out (swinging back in, only the skin near it: the cloth may stand off a little), and up and down, the bob. To the
        // sides, the skin near it. The breath (airBelly) is in both.
        if (k->played && k->nbf) {
            float upU[3] = {feel.up[0], feel.up[1], feel.up[2]};
            {
                const float l = std::sqrt(upU[0] * upU[0] + upU[1] * upU[1] + upU[2] * upU[2]);
                if (l > 0.1f && std::isfinite(l)) for (float& q : upU) q /= l;
                else upU[0] = upU[1] = 0, upU[2] = 1;
            }
            for (int j = 0; j < k->nbf; ++j) {
                BellyF& e = k->bf[j];
                const int up = slotNow(e.up);
                if (up < 0) continue;
                const float* P = reinterpret_cast<const float*>(buf + size_t(n + 1 + up) * 48);
                const float mix = e.share > 0 ? e.mix : 1.f, share = std::max(0.f, std::min(kFrontShare, e.share));  // (no skin bone near it known: the lower belly, as a hem's)
                float F[3], o[3], in[3];
                for (int a = 0; a < 3; ++a) F[a] = (w.off[0][a] * (1.f - mix) + w.off[1][a] * mix + airBelly[a]) * kFrontShare, o[a] = F[a] * share / kFrontShare;
                const float fF = F[0] * ahead[0] + F[1] * ahead[1] + F[2] * ahead[2], fN = o[0] * ahead[0] + o[1] * ahead[1] + o[2] * ahead[2];
                const float vF = F[0] * upU[0] + F[1] * upU[1] + F[2] * upU[2], vN = o[0] * upU[0] + o[1] * upU[1] + o[2] * upU[2];
                const float fwd = std::max(fF, fN), vert = std::fabs(vF) >= std::fabs(vN) ? vF : vN;  // (ahead is square to the torso's up: the two add up cleanly)
                for (int a = 0; a < 3; ++a) o[a] += (fwd - fN) * ahead[a] + (vert - vN) * upU[a];
                const float back[4] = {-P[0], -P[1], -P[2], P[3]};
                rotate(back, o, in);
                for (int a = 0; a < 3; ++a) e.live[a] = std::fabs(P[8 + a]) > 0.05f ? in[a] / P[8 + a] : 0.f;
                e.front = std::sqrt(F[0] * F[0] + F[1] * F[1] + F[2] * F[2]), e.scale = (std::fabs(P[8]) + std::fabs(P[9]) + std::fabs(P[10])) / 3.f;
                e.from = 3;
                bool fine = true;
                for (int a = 0; a < 3; ++a) fine = fine && std::isfinite(e.live[a]) && std::fabs(e.live[a]) < 0.3f;
                e.liveOn = fine;
                if (!fine) e.live[0] = e.live[1] = e.live[2] = 0, e.from = 0, e.front = 0;
            }
        }
        float far2 = 0;
        for (const float* o : {w.off[0], w.off[1]}) far2 = std::max(far2, o[0] * o[0] + o[1] * o[1] + o[2] * o[2]);
        const float now = std::sqrt(far2);
        if (now > g_swung.load(std::memory_order_relaxed)) g_swung.store(now, std::memory_order_relaxed);
        if (k->played && now > g_swingSeen.load(std::memory_order_relaxed)) g_swingSeen.store(now, std::memory_order_relaxed);
    }
    if (k->nb && k->swing) {
        // breasts and butt: where the animation has each (their parents aren't moved here), the springs, then every bone that
        // takes a share of one: the breast or butt bone itself (the skin over it follows) and the clothes over it
        float to[kSprings][3] = {};
        bool has[kSprings] = {};
        for (int i = 0; i < kSprings; ++i) {
            const int a = slotNow(k->bAnchor[i]), up = slotNow(k->bAbove[i]);
            if (a < 0 || up < 0) continue;
            const float* d = reinterpret_cast<const float*>(buf + size_t(a) * 48);
            const float* P = reinterpret_cast<const float*>(buf + size_t(n + 1 + up) * 48);
            float in[3] = {d[4] * P[8], d[5] * P[9], d[6] * P[10]};
            // The thigh's bone lies in the hip joint, which hardly moves as they walk, so nothing jiggled (0.31.0 to 0.31.2): taken from
            // its middle, down the leg, where it swings and comes down with each step.
            if (i / 2 == 2) in[0] += 0.18f;
            rotate(P, in, to[i]);
            for (int c = 0; c < 3; ++c) to[i][c] += P[4 + c];
            has[i] = true;
        }
        Swing& w = *k->swing;
        feel.mom = k->mom, feel.grav = k->grav, feel.sway = k->sway, feel.part = k->part, feel.carries = L && std::isfinite(L->legSig) ? std::min(1.f, std::max(-1.f, L->legSig)) : 0.f;
        float amt[kGroups];
        for (int g = 0; g < kGroups; ++g) amt[g] = bounced(k->bAmt[g]);
        bobStep(w, to, has, amt, k->bHz, k->bZeta, feel);
        // Breasts on the belly and against the arms, thighs against each other (press.inc, 0.46.0): after the springs, so that a swing ends there too
        float pushed[kSprings][3] = {};
        if (pelvisAt) {
            Press& pr = L->press;
            const float dt = w.bDt, byChest = g_chestOn.load(std::memory_order_relaxed), byLegs = g_legsAmt.load(std::memory_order_relaxed);
            const bool first = pressNew;  // (made anew once a frame; the same frame posed again: as it was)
            auto back = [&](const float* a1, float* o) { for (int a = 0; a < 3; ++a) o[a] = pf.right[a] * a1[0] + pf.ahead[a] * a1[1] + pf.up[a] * a1[2]; };
            // a counter, a table or a wall (0.52.0): each breast is a ball that stays out of it: up onto it or back off it, a little flatter; what is left the torso keeps back
            const double deskOld = clockNow() - double(g_deskSeen.load(std::memory_order_relaxed)) * 1e-6;
            const bool desk = k->played && byChest > 0 && g_deskAt.load(std::memory_order_relaxed) < 2.f && deskOld >= 0 && deskOld < 1.2;
            const float byArms = g_armChest.load(std::memory_order_relaxed);
            chained = first;
            if (first) for (int i = 0; i < 2; ++i) pr.limbOk[i] = k->played && byArms > 0 && armChain(i, pelvisAt, pr.limb[i]);
            float leanTo = 0;
            if (const double nowT = clockNow(), ago = nowT - g_tapeAt[1]; first && k->played && pressSkin.ok && pf.up[2] > 0.96f && (ago > 0.5 || ago < 0)) {  // round the chest (0.60.0)
                g_tapeAt[1] = nowT;
                float c[2][2] = {}, r[2] = {};
                for (int i = 0; i < 2 && k->whom; ++i) {
                    const int up = slotNow(k->bAbove[i]), at = slotNow(k->bAnchor[i]);
                    if (!has[i] || up < 0 || at < 0) continue;
                    const float *P = reinterpret_cast<const float*>(buf + size_t(n + 1 + up) * 48), *pl = reinterpret_cast<const float*>(buf + size_t(up) * 48), *dl = reinterpret_cast<const float*>(buf + size_t(at) * 48);
                    const float big = std::min(2.2f, std::max(0.8f, (pl[8] * dl[8] + pl[9] * dl[9] + pl[10] * dl[10]) / 3.f)), in[3] = {-0.015f * big, 0.045f * big, 0.f};
                    float q[3], v[3];
                    rotate(P, in, q);
                    for (int a = 0; a < 3; ++a) v[a] = to[i][a] + q[a] - pelvisAt[a];
                    c[i][0] = arms::dot(v, pf.right), c[i][1] = arms::dot(v, pf.ahead), r[i] = 0.058f * big;
                }
                tapeKeep(k->whom ? 1 : 0, 0, tapeChest(pressSkin, k->whom ? 1 : 0, c, r));
            }
            for (int i = 0; i < 2; ++i) {
                const int up = slotNow(k->bAbove[i]), at = slotNow(k->bAnchor[i]);
                if (first) {
                    float off[3] = {}, flatTo = 0;
                    if (k->played && has[i] && up >= 0 && at >= 0) {
                        const float *P = reinterpret_cast<const float*>(buf + size_t(n + 1 + up) * 48), *pl = reinterpret_cast<const float*>(buf + size_t(up) * 48), *dl = reinterpret_cast<const float*>(buf + size_t(at) * 48);
                        const float big = std::min(2.2f, std::max(0.8f, (pl[8] * dl[8] + pl[9] * dl[9] + pl[10] * dl[10]) / 3.f)), in[3] = {-0.015f * big, 0.045f * big, 0.f}, r = 0.058f * big;
                        float q[3], c[3], n2[2], way[3];
                        rotate(P, in, q);
                        for (int a = 0; a < 3; ++a) c[a] = to[i][a] + q[a] + w.bOff[i][a] + pr.chest[i][0] * pf.right[a] + pr.chest[i][1] * pf.ahead[a] + pr.chest[i][2] * pf.up[a] + pr.bust[i][0] * pf.right[a] + pr.bust[i][1] * pf.ahead[a] + pr.bust[i][2] * pf.up[a];
                        const float high = (c[0] - pelvisAt[0]) * pf.up[0] + (c[1] - pelvisAt[1]) * pf.up[1] + (c[2] - pelvisAt[2]) * pf.up[2], lever = 0.6f * std::min(0.7f, std::max(0.f, high)), leant = L->shown[1] + pr.deskLean;
                        for (int a = 0; a < 3; ++a) c[a] += pf.ahead[a] * lever * leant;  // (where the lean that is put on afterwards takes it)
                        if (i == 0 && std::isfinite(c[2])) g_chestUp.store(c[2], std::memory_order_relaxed);
                        if (desk && std::isfinite(c[0] + c[1] + c[2])) {
                            for (int a = 0; a < 2; ++a) n2[a] = g_deskN[a].load(std::memory_order_relaxed);
                            const float dAt = g_deskAt.load(std::memory_order_relaxed), dTop = g_deskTop.load(std::memory_order_relaxed), much = std::min(1.f, byChest);
                            float deep = Press::offEdge(n2, dAt, dTop, c, r + 0.012f, way);
                            if (deep > g_deskMost.load(std::memory_order_relaxed)) g_deskMost.store(deep, std::memory_order_relaxed);
                            const float gain = -lever * (pf.ahead[0] * way[0] + pf.ahead[1] * way[1] + pf.ahead[2] * way[2]);  // (what a radian further back is worth)
                            if (deep > 0.055f && gain > 0.06f) leanTo = std::max(leanTo, std::min(0.11f, (deep - 0.055f) / gain) * much);
                            for (int a = 0; a < 3; ++a) c[a] -= pf.ahead[a] * lever * pr.deskLean;
                            deep = Press::offEdge(n2, dAt, dTop, c, r + 0.012f, way);
                            flatTo = Press::ease(deep, 0.004f, 0.060f) * much;
                            const float go = std::min(0.10f, 0.85f * deep) * much;
                            for (int a = 0; a < 3; ++a) off[a] = go * way[a];
                        } else if (const float lay = pressSkin.ok && !g_rideKind.load(std::memory_order_relaxed) ? std::min(1.f, g_lieAmt.load(std::memory_order_relaxed) * g_fallAmt.load(std::memory_order_relaxed)) * (1.f - Press::ease(std::fabs(pf.up[2]), 0.30f, 0.60f)) : 0.f; lay > 0) {
                            // (0.60.0) lying: the ground is as far under the spine's line as a slim body is thick; a breast between the two is pushed up and flat
                            const float deep = pelvisAt[2] + high * pf.up[2] - 0.115f + r - c[2];
                            if (std::isfinite(deep) && deep > 0) flatTo = Press::ease(deep, 0.004f, 0.070f) * lay, off[2] = std::min(0.08f, 0.80f * deep) * lay;
                        }
                    }
                    const float g = 1.f - std::exp(-dt / 0.08f);
                    for (int a = 0; a < 3; ++a) pr.desk[i][a] += std::min(0.6f * dt, std::max(-0.6f * dt, (off[a] - pr.desk[i][a]) * g)), pr.desk[i][a] = std::isfinite(pr.desk[i][a]) ? pr.desk[i][a] : 0.f;
                    pr.flat2[i] += (flatTo - pr.flat2[i]) * g;
                    if (!std::isfinite(pr.flat2[i]) || pr.flat2[i] < 0.001f) pr.flat2[i] = 0;
                }
                if (first) {
                    float want[3] = {};
                    if (pressSkin.ok && has[i] && up >= 0 && at >= 0 && byChest > 0) {
                        const float *P = reinterpret_cast<const float*>(buf + size_t(n + 1 + up) * 48), *pl = reinterpret_cast<const float*>(buf + size_t(up) * 48), *dl = reinterpret_cast<const float*>(buf + size_t(at) * 48);
                        const float big = std::min(2.2f, std::max(0.8f, (pl[8] * dl[8] + pl[9] * dl[9] + pl[10] * dl[10]) / 3.f)), in[3] = {-0.015f * big, 0.045f * big, 0.f}, r = 0.058f * big;
                        float q[3], v[3], c[3];
                        rotate(P, in, q);
                        for (int a = 0; a < 3; ++a) v[a] = to[i][a] + q[a] + w.bOff[i][a] - pelvisAt[a];
                        c[0] = arms::dot(v, pf.right), c[1] = arms::dot(v, pf.ahead), c[2] = arms::dot(v, pf.up);
                        const float lift = std::isfinite(c[0] + c[1] + c[2]) && feel.up[2] > 0.5f ? pr.lifted(i, Press::onBelly(pressSkin, c, r), pf.up[2] > 0.93f && L->sit < 0.1f, dt) * byChest : 0.f, g = c[0] < 0 ? -1.f : 1.f;
                        want[0] = 0.15f * lift * g, want[1] = 0.20f * lift, want[2] = lift;
                        if (k->played && lift > g_pressMost[1].load(std::memory_order_relaxed)) g_pressMost[1].store(lift, std::memory_order_relaxed);
                    }
                    const float g = 1.f - std::exp(-dt / 0.07f);
                    for (int a = 0; a < 3; ++a) pr.chest[i][a] += (std::min(0.07f, std::max(-0.07f, want[a])) - pr.chest[i][a]) * g, pr.chest[i][a] = std::isfinite(pr.chest[i][a]) ? pr.chest[i][a] : 0.f;
                }
                if (first) {  // (0.55.0) and off both arms: upper arm, forearm and hand, whatever they do
                    float c[3] = {NAN, 0, 0}, r = 0.06f;
                    if (k->played && byArms > 0 && has[i] && up >= 0 && at >= 0) {
                        const float *P = reinterpret_cast<const float*>(buf + size_t(n + 1 + up) * 48), *pl = reinterpret_cast<const float*>(buf + size_t(up) * 48), *dl = reinterpret_cast<const float*>(buf + size_t(at) * 48);
                        const float big = std::min(2.2f, std::max(0.8f, (pl[8] * dl[8] + pl[9] * dl[9] + pl[10] * dl[10]) / 3.f)), in[3] = {-0.015f * big, 0.045f * big, 0.f};
                        float q[3], v[3];
                        rotate(P, in, q);
                        for (int a = 0; a < 3; ++a) v[a] = to[i][a] + q[a] + w.bOff[i][a] - pelvisAt[a];
                        c[0] = arms::dot(v, pf.right) + pr.chest[i][0], c[1] = arms::dot(v, pf.ahead) + pr.chest[i][1], c[2] = arms::dot(v, pf.up) + pr.chest[i][2], r = 0.058f * big;
                        for (int a = 0; a < 3; ++a) c[a] += k->bustC[i][a];  // (0.73.78) the ellipsoid's middle
                    }
                    // (0.73.78) the breast's own shape, and last frame's gesture only as far as ours is still allowed on the arm
                    const float rad[3] = {r + k->bustR[i][0], r + k->bustR[i][1], r + k->bustR[i][2]};
                    const float byNow = (1.f - g_gunUp.load(std::memory_order_relaxed)) * (1.f - g_armsAtRest.load(std::memory_order_relaxed));
                    pr.arms2(i, c, r, std::min(1.f, k->part), byArms, dt, rad, pr.limbBy > 0.02f ? byNow / pr.limbBy : 0.f);
                    back(pr.onArm[i], pr.onArmW[i]);
                    const float far3 = std::sqrt(arms::dot(pr.onArm[i], pr.onArm[i]));
                    if (k->played && far3 > g_armChestMost.load(std::memory_order_relaxed)) g_armChestMost.store(far3, std::memory_order_relaxed);
                }
                back(pr.chest[i], pushed[i]);
                {
                    float falls[3];
                    back(pr.bust[i], falls);
                    for (int a = 0; a < 3; ++a) pushed[i][a] += falls[a];
                }
                for (int a = 0; a < 3; ++a) pushed[i][a] += pr.onArmW[i][a];
                for (int a = 0; a < 3; ++a) pushed[i][a] += pr.desk[i][a];
                const float o[3] = {pr.armWay[i][0] * pr.armOut[i], pr.armWay[i][1] * pr.armOut[i], 0.f};
                back(o, pushed[6 + i]);
                {   // (0.51.0) a raised arm: its soft part hangs
                    const int sh = slotNow(k->armBone[i][1]), el = slotNow(k->armBone[i][2]);
                    const float much = g_hangAmt.load(std::memory_order_relaxed) * std::min(1.f, k->part);
                    if (first) {
                        const float to2 = k->played && much > 0 && sh >= 0 && el >= 0 ? Press::hangs(reinterpret_cast<const float*>(buf + size_t(n + 1 + sh) * 48) + 4, reinterpret_cast<const float*>(buf + size_t(n + 1 + el) * 48) + 4, much) : 0.f;
                        pr.hang[i] += (to2 - pr.hang[i]) * (1.f - std::exp(-dt / 0.10f));
                        if (!std::isfinite(pr.hang[i])) pr.hang[i] = 0;
                    }
                    pushed[6 + i][2] -= pr.hang[i];
                }
            }
            if (first) {
                pr.deskLean += (leanTo - pr.deskLean) * (1.f - std::exp(-dt / 0.22f));
                if (!std::isfinite(pr.deskLean) || pr.deskLean < 0.0003f) pr.deskLean = 0;
                if (k->played && pr.deskLean > g_deskLeant.load(std::memory_order_relaxed)) g_deskLeant.store(pr.deskLean, std::memory_order_relaxed);
            }
            if (has[4] && has[5]) {
                const float d[3] = {to[5][0] - to[4][0], to[5][1] - to[4][1], to[5][2] - to[4][2]};
                if (first) pr.thighs(std::sqrt(arms::dot(d, d)), byLegs, dt);
                for (int a = 0; a < 3; ++a) pushed[4][a] = -pf.right[a] * pr.legs, pushed[5][a] = pf.right[a] * pr.legs;
                if (k->played && pr.legs > g_pressMost[2].load(std::memory_order_relaxed)) g_pressMost[2].store(pr.legs, std::memory_order_relaxed);
            } else pr.legsOk = false, pr.legs = 0;
        }
        float seatMid[3] = {};
        bool seatAt = false;
        if (L && L->seat.any()) {
            const int a = slotNow(k->legs[0]), b = slotNow(k->legs[1]);
            if (a >= 0 && b >= 0) {
                const float *A = reinterpret_cast<const float*>(buf + size_t(n + 1 + a) * 48) + 4, *B = reinterpret_cast<const float*>(buf + size_t(n + 1 + b) * 48) + 4;
                for (int q = 0; q < 3; ++q) seatMid[q] = 0.5f * (A[q] + B[q]);
                seatAt = std::isfinite(seatMid[0] + seatMid[1] + seatMid[2]);
            }
            if (k->played) g_seatWide.store(std::max(g_seatWide.load(std::memory_order_relaxed), std::max(L->seat.s[0], L->seat.s[1])), std::memory_order_relaxed);
        }
        if (k->played && has[0] && has[1] && k->bAmt[0] > 0) {  // for the log, now and then
            for (int a = 0; a < 3; ++a) g_feelUp[a].store(feel.up[a], std::memory_order_relaxed), g_feelSide[a].store(to[1][a] - to[0][a], std::memory_order_relaxed);
            float far2 = 0;
            for (int i = 0; i < 2; ++i) far2 = std::max(far2, w.bOff[i][0] * w.bOff[i][0] + w.bOff[i][1] * w.bOff[i][1] + w.bOff[i][2] * w.bOff[i][2]);
            const float now = std::sqrt(far2);
            if (now > g_bobbed.load(std::memory_order_relaxed)) g_bobbed.store(now, std::memory_order_relaxed);
        }
        if (k->played) {
            auto howFar = [&](int i) { const float* o = w.bOff[i]; return std::sqrt(o[0] * o[0] + o[1] * o[1] + o[2] * o[2]); };
            for (int g = 0; g < 2; ++g) if (const float l = std::max(howFar(4 + g * 2), howFar(5 + g * 2)); l > g_limbed[g].load(std::memory_order_relaxed)) g_limbed[g].store(l, std::memory_order_relaxed);
        }
        for (int i = 0; i < k->nb; ++i) {
            Bob& b = k->b[i];
            const int slot = slotNow(b.bone), up = slotNow(b.parent);
            if (slot < 0 || up < 0) continue;
            const float* P = reinterpret_cast<const float*>(buf + size_t(n + 1 + up) * 48);
            float o[3], in[3];
            for (int a = 0; a < 3; ++a) o[a] = w.bOff[b.spring & 7][a] * b.share + (b.also >= 0 ? w.bOff[b.also & 7][a] * b.alsoShare : 0.f) + airOut[a] * b.air[0] + airUp[a] * b.air[1] + (a == 0 ? airLeft * b.air[2] : 0.f) + (b.spring / 2 == 1 ? 0.f : pushed[b.spring & 7][a] * b.share);
            if (pelvisNow && b.spring / 2 == 1) {  // hips and butt under a hand
                float g[3];
                if (b.skin.n) pressUnder(b.skin, g);
                else pressOf(P, reinterpret_cast<const float*>(buf + size_t(slot) * 48), b.mid, 0.f, std::min(1.f, 1.2f * std::max(b.share, b.seat)), g);
                for (int a = 0; a < 3; ++a) o[a] += g[a];
            } else if (pelvisNow && b.spring / 2 == 2) {  // the belly on them: the thighs go a little to the sides
                const float go = 0.22f * L->press.lap[b.spring & 1] * b.share * (b.spring & 1 ? 1.f : -1.f);
                for (int a = 0; a < 3; ++a) o[a] += pf.right[a] * go;
            }
            float wide[3] = {};  // seated: how much larger along right, ahead, up (seat.inc)
            const bool sits = seatAt && b.seat > 0;
            if (sits) {
                const float* dd = reinterpret_cast<const float*>(buf + size_t(slot) * 48);
                const float from[3] = {dd[4] * P[8], dd[5] * P[9], dd[6] * P[10]};
                float p[3], go[3];
                rotate(P, from, p);
                for (int a = 0; a < 3; ++a) p[a] += P[4 + a] - seatMid[a];
                p[0] *= feel.side, p[1] *= feel.side;
                const float by = b.also >= 0 && b.also / 2 == b.spring / 2 ? 0.5f * (L->seat.s[0] + L->seat.s[1]) : L->seat.s[b.spring % 2];
                L->seat.move(p, by, b.spring / 2 == 1, b.seat, go), Seat::grow(by * b.seat, b.spring / 2 == 1, wide);
                o[0] += go[0] * feel.side, o[1] += go[1] * feel.side, o[2] += go[2];
            }
            if (b.room > 0) {
                const float *u = w.bOff[b.spring & 7], *v2 = b.also >= 0 ? w.bOff[b.also & 7] : u;
                const float gone = std::sqrt(std::max(u[0] * u[0] + u[1] * u[1] + u[2] * u[2], v2[0] * v2[0] + v2[1] * v2[1] + v2[2] * v2[2]));
                const float push = b.room * ((k->behind >= 0 ? k->behind : g_behind.load(std::memory_order_relaxed)) + kBehindSwing * gone);
                if (std::isfinite(push)) for (int a = 0; a < 3; ++a) o[a] += behind[a] * push;
                if (k->played) {
                    const float l = std::sqrt(o[0] * o[0] + o[1] * o[1] + o[2] * o[2]);
                    if (gone > g_butted.load(std::memory_order_relaxed)) g_butted.store(gone, std::memory_order_relaxed);
                    if (l > g_clothed.load(std::memory_order_relaxed)) g_clothed.store(l, std::memory_order_relaxed);
                }
            }
            const float back[4] = {-P[0], -P[1], -P[2], P[3]};
            rotate(back, o, in);
            float* d = reinterpret_cast<float*>(buf + size_t(slot) * 48) + 4;
            float v[3];
            bool ok = true;
            for (int a = 0; a < 3; ++a) v[a] = d[a] + (std::fabs(P[8 + a]) > 0.05f ? in[a] / P[8 + a] * b.less[a] : 0.f), ok = ok && std::isfinite(v[a]) && std::fabs(v[a] - d[a]) < 0.45f;
            if (!ok) continue;
            if (k->front.covered)  // (0.73.48) for Jacket Edges: this isn't the tops' shape
                for (int e = 0; e < 3; ++e)
                    if (const int fi = k->front.from[e]; fi >= 0 && fi < k->join.n && k->join.j[fi].b[0].bone == b.bone)
                        for (int a = 0; a < 3; ++a) frontOwn[e][a] += v[a] - d[a];
            memcpy(b.t.b, d, 12);
            b.t.put(d, v);
            wrote = true;
            if (const float f = L && b.spring / 2 == 0 ? std::max(L->press.layFlat, std::max(L->press.flat2[b.spring & 1], L->press.armFlat[b.spring & 1])) * b.share : 0.f; !sits && f > 0.001f) {  // a breast on a counter, a wall or an arm: flatter that way, wider the others
                float *z = d + 4, s2[3], way[3];
                for (int a = 0; a < 3; ++a) way[a] = L->press.desk[b.spring & 1][a] + L->press.onArmW[b.spring & 1][a] + (a == 2 ? 0.02f * L->press.layFlat : 0.f);
                bool good = arms::norm(way);
                for (int a = 0; a < 3; ++a) {
                    const float ax[3] = {a == 0 ? 1.f : 0.f, a == 1 ? 1.f : 0.f, a == 2 ? 1.f : 0.f};
                    float l[3], u[3];
                    rotate(d - 4, ax, l), rotate(P, l, u);
                    const float along = arms::dot(u, way);
                    s2[a] = z[a] * (1.f + 0.16f * std::min(1.f, f) * (0.45f - 1.45f * along * along));
                    good = good && std::isfinite(s2[a]) && s2[a] > 0.2f && s2[a] < 4.f;
                }
                if (good) memcpy(b.s.b, z, 12), b.s.put(z, s2);
            }
            if (sits) {  // and larger, along its own axes
                float *z = d + 4, s2[3];
                bool good = true;
                for (int a = 0; a < 3; ++a) {
                    const float ax[3] = {a == 0 ? 1.f : 0.f, a == 1 ? 1.f : 0.f, a == 2 ? 1.f : 0.f};
                    float l[3], u[3];
                    rotate(d - 4, ax, l), rotate(P, l, u);
                    s2[a] = z[a] * (1.f + u[0] * u[0] * wide[0] + u[1] * u[1] * wide[1] + u[2] * u[2] * wide[2]);
                    good = good && std::isfinite(s2[a]) && s2[a] > 0.2f && s2[a] < 4.f;
                }
                if (good) memcpy(b.s.b, z, 12), b.s.put(z, s2);
            }
        }
    }
    if (k->join.n) {
        float most = 0;
        wrote = joinPose(k->join, joinWas, joinSeen, objectOf, localOf, g_joinMuch.load(std::memory_order_relaxed), g_joinFar.load(std::memory_order_relaxed), &most) || wrote;
        if (k->played && most > g_joinGo.load(std::memory_order_relaxed)) g_joinGo.store(most, std::memory_order_relaxed);
    }
    if (k->span.ok && g_spanOn.load(std::memory_order_relaxed)) {
        float said[3] = {};
        wrote = spanPose(k->span, objectOf, localOf, g_spanMid.load(std::memory_order_relaxed), g_spanLow.load(std::memory_order_relaxed), said) || wrote;
        if (k->played) {
            if (said[0] > g_spanDip.load(std::memory_order_relaxed)) g_spanDip.store(said[0], std::memory_order_relaxed), g_spanGo.store(said[1], std::memory_order_relaxed);
            if (said[2] > g_spanHang.load(std::memory_order_relaxed)) g_spanHang.store(said[2], std::memory_order_relaxed);
        }
    }
    if (k->front.n) {
        float most = 0, frontWas[kJoins][3];  // (0.73.48) the tops' bones before ours, with what the bobs gave them: only the shape counts
        memcpy(frontWas, joinWas, sizeof(float) * 3 * size_t(std::max(0, std::min(k->join.n, kJoins))));
        for (int e = 0; e < 3; ++e)
            if (const int fi = k->front.from[e]; fi >= 0 && fi < k->join.n) for (int a = 0; a < 3; ++a) frontWas[fi][a] += frontOwn[e][a];
        wrote = frontPose(k->front, k->join, frontWas, joinSeen, objectOf, localOf, g_frontMuch.load(std::memory_order_relaxed), -1, &most) || wrote;
        if (k->played && most > g_frontGo.load(std::memory_order_relaxed)) g_frontGo.store(most, std::memory_order_relaxed);
    }
    if (!quiet && L && k->played) {  // (0.71.0) arms and legs: gameplay only
        float ride[3] = {airBelly[0], airBelly[1], airBelly[2]};  // (the hand goes with the belly)
        if (k->swing && k->belly > 0) for (int a = 0; a < 3; ++a) ride[a] += 0.5f * (k->swing->off[0][a] + k->swing->off[1][a]);
        if (!std::isfinite(ride[0] + ride[1] + ride[2])) ride[0] = ride[1] = ride[2] = 0;
        wrote = poseArms(*k, *L, skel, buf, n, slotNow, feel, ride, frame, map, asked) || wrote;
        if (chained) for (int i = 0; i < 2; ++i) {  // how far that took the arm, for the chest in the next frame
            float J[3][3];
            const bool ok = L->press.limbOk[i] && armChain(i, pelvisAt, J);
            for (int j = 0; j < 3; ++j) for (int a = 0; a < 3; ++a) L->press.limbMore[i][j][a] = ok ? std::min(0.8f, std::max(-0.8f, J[j][a] - L->press.limb[i][j][a])) : 0.f;
        }
        if (chained) L->press.limbBy = (1.f - g_gunUp.load(std::memory_order_relaxed)) * (1.f - g_armsAtRest.load(std::memory_order_relaxed));  // (0.73.78)
        wrote = poseLegs(*k, *L, skel, buf, n, slotNow, feel.side, frame, map, asked) || wrote;
    }
    if (!quiet && L) {  // (0.71.0: gameplay only)
        // the limp's lean, the waddle, the posture, and the back straightening a little with every breath in
        const float sideTo = g_leanSide.load(std::memory_order_relaxed) + L->alive.side * (k->played && k->hipUp >= 0 ? kBackShare : 1.f);
        const float aheadTo = g_leanFwd.load(std::memory_order_relaxed) + g_posture.load(std::memory_order_relaxed) -
                            0.5f * (g_breathAmt.load(std::memory_order_relaxed) + g_chestAmt.load(std::memory_order_relaxed)) * (0.005f + 0.045f * L->alive.used) * (L->alive.air - 0.5f) - L->press.deskLean;
        // lying or bent over (asleep): no lean. By the body itself, so that a scene's start and end change nothing (0.34.5)
        const double leanNow = clockNow(), leanGone = leanNow - L->uprightAt;
        const float uprightTo = std::min(1.f, std::max(0.f, (feel.up[2] - 0.50f) / 0.25f));
        if (leanGone < 0 || leanGone > 1.0) L->upright = uprightTo, L->uprightAt = leanNow;
        else if (leanGone > 0.002) L->upright += (uprightTo - L->upright) * (1.f - std::exp(-float(leanGone) / 0.4f)), L->uprightAt = leanNow;
        const float shows = L->upright;
        if (std::isfinite(sideTo + aheadTo)) L->steady.step(sideTo * shows, aheadTo * shows);
        L->rock.om = 34.f, L->rock.cap = 0.024f;
        const float rockS = g_rockSide.load(std::memory_order_relaxed), rockA = g_rockFwd.load(std::memory_order_relaxed);
        if (std::isfinite(rockS + rockA)) L->rock.step(rockS * shows, rockA * shows);
        // (0.73.59) the gun up: the back, the twist and the head the game's alone, as it aims (the springs go on underneath)
        const float keep = k->played ? 1.f - g_gunUp.load(std::memory_order_relaxed) : 1.f;
        const float side = keep * std::min(0.42f, std::max(-0.42f, L->steady.x[0] + L->rock.x[0])), ahead = keep * std::min(0.50f, std::max(-0.42f, L->steady.x[1] + L->rock.x[1]));
        L->shown[0] = side, L->shown[1] = ahead;
        LeanKeep& m = L->keep;
        if (m.skel != skel) m = LeanKeep{}, m.skel = skel;
        const float twist = k->played ? g_torsoTurn.load(std::memory_order_relaxed) * shows * keep : 0.f, yaw = k->played ? g_gazeYaw.load(std::memory_order_relaxed) * shows * keep - 0.85f * twist : 0.f, down = k->played ? (g_gazeDown.load(std::memory_order_relaxed) - 0.075f * hicHead(clockNow())) * shows * keep : 0.f;
        if (std::isfinite(side + ahead + yaw + down + twist) && (std::fabs(twist) > 0.0004f || std::fabs(side) > 0.0004f || std::fabs(ahead) > 0.0004f || std::fabs(yaw) > 0.0004f || std::fabs(down) > 0.0004f)) {
            int parts = 0;
            for (int i = 0; i < 3; ++i) parts += slotNow(k->lean[i]) >= 0 && slotNow(k->leanUp[i]) >= 0;
            // ours given back (as it was, or blended anew): never on top of itself
            auto given = [&](int i, const float* d) { return m.seen[i] && (memcmp(d, m.l[i], 16) == 0 || (quatFar(m.l[i], m.b[i]) > 1e-5f && quatFar(d, m.l[i]) < 0.1f * quatFar(d, m.b[i]))); };
            float leak = 0;
            if (parts && g_leanCopies.load(std::memory_order_relaxed)) {  // the game's own fade with our lean in it (0.55.1)
                float all4[4][4] = {};
                bool has4[4] = {};
                for (int i = 0; i < 4; ++i) if (const int slot = slotNow(k->lean[i]); slot >= 0) {
                    const float* d = reinterpret_cast<const float*>(buf + size_t(slot) * 48);
                    if (unit(d)) has4[i] = true, memcpy(all4[i], given(i, d) ? m.b[i] : d, 16);
                }
                leak = L->share.leak(all4, has4);
            }
            for (int i = 0; i < 4 && parts; ++i) {
                const int slot = slotNow(k->lean[i]), up = slotNow(k->leanUp[i]);
                if (slot < 0 || up < 0) { m.seen[i] = false, L->share.off(i); continue; }
                float* d = reinterpret_cast<float*>(buf + size_t(slot) * 48);
                const float* P = reinterpret_cast<const float*>(buf + size_t(n + 1 + up) * 48);
                if (!unit(d) || !unit(P)) { L->share.off(i); continue; }
                float was[4], q[4];
                memcpy(was, d, 16), memcpy(q, d, 16);
                if (given(i, d)) memcpy(q, m.b[i], 16);
                else memcpy(m.b[i], d, 16);
                L->share.unleak(i, leak, q);
                // x is to the body's right, y ahead, z up, in the skeleton's space; brought into the bone's parent's
                const float ax = i < 3 ? -ahead / parts : ahead * 0.5f - down, ay = i < 3 ? side / parts : -side * 0.5f, az = i < 3 ? twist / parts : yaw, an = std::sqrt(ax * ax + ay * ay + az * az);
                if (an < 1e-5f) { m.seen[i] = false, L->share.off(i); continue; }
                const float sn = std::sin(0.5f * an) / an, turn[4] = {ax * sn, ay * sn, az * sn, std::cos(0.5f * an)}, back[4] = {-P[0], -P[1], -P[2], P[3]};
                float t[4];
                quatMul(turn, P, t), quatMul(back, t, t), quatMul(t, q, t);
                const float len = std::sqrt(t[0] * t[0] + t[1] * t[1] + t[2] * t[2] + t[3] * t[3]);
                if (!(len > 0.9f && len < 1.1f)) continue;
                for (float& x : t) x /= len;
                const float qb[4] = {-q[0], -q[1], -q[2], q[3]};
                float by[4];
                quatMul(t, qb, by);
                if (g_leanCopies.load(std::memory_order_relaxed)) {
                    float o[4];
                    L->share.posed(i, k->lean[i], by, q, o);
                    if (unit(o)) memcpy(t, o, 16);
                }
                if (i == 1) {
                    Jumps& j = g_jumps;
                    const double now = clockNow(), gone = now - L->jumpAt;
                    const float inv[4] = {-q[0], -q[1], -q[2], q[3]};
                    float add[4];
                    quatMul(t, inv, add);
                    { const float own[3] = {add[0], add[1], add[2]}; rotate(P, own, add); }  // (0.51.0: about the skeleton's axes; by the bone's own, a turn of the animation looked like a jump of ours)
                    auto deg = [](const float* a, const float* b) { return 2.f * std::acos(std::min(1.f, std::fabs(a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3]))) / kDeg; };
                    if (gone > 0 && gone < 0.1) {
                        const float a = deg(add, L->by), b = deg(q, L->base);
                        if (a > 0.7f) j.ours.fetch_add(1, std::memory_order_relaxed), j.most.store(std::max(a, j.most.load()), std::memory_order_relaxed);
                        if (b > 4.f) j.game.fetch_add(1, std::memory_order_relaxed), j.gameMost.store(std::max(b, j.gameMost.load()), std::memory_order_relaxed);
                    }
                    memcpy(L->by, add, 16), memcpy(L->base, q, 16), L->jumpAt = now;
                }
                if (k->played && i < 3) {  // (0.73.69) our part of each spine bone; (0.73.70) both ways, the smaller
                    static float last[3][8] = {};
                    static double at[3] = {};
                    const double tnow = clockNow(), gone = tnow - at[i];
                    if (gone > 0.002 || gone < 0) {
                        const float deg = ourStep(t, q, last[i], gone > 0 && gone < 0.1);
                        at[i] = tnow;
                        if (deg > 1.5f) g_spineJumps[i].fetch_add(1, std::memory_order_relaxed), g_spineMost.store(std::max(deg, g_spineMost.load(std::memory_order_relaxed)), std::memory_order_relaxed);
                    }
                }
                memcpy(d, t, 16), memcpy(m.l[i], t, 16), m.seen[i] = true;
                wrote = true;
                // the frame as well, for the clothes worked out from its copies; only where it holds what was just read
                if (asked == 0) asked = jobFrame(skel, frame, map) ? 1 : -1;
                if (asked > 0 && i == 0) for (Life& x : g_lives) if (&x != L) x.share.dropped(frame);
                if (asked > 0) L->share.worked(frame);
                const uint16_t ix = asked > 0 ? reinterpret_cast<const uint16_t*>(map + size_t(k->lean[i]) * 12)[1] : uint16_t(0x8000);
                if (!(ix & 0x8003) && memcmp(reinterpret_cast<const void*>(frame + size_t(ix) * 4), was, 16) == 0) memcpy(reinterpret_cast<void*>(frame + size_t(ix) * 4), t, 16);
            }
        } else if (m.seen[0] || m.seen[1] || m.seen[2] || m.seen[3]) {
            m = LeanKeep{}, m.skel = skel;
            for (int i = 0; i < 4; ++i) L->share.off(i);
        }
    }
    if (k->played && k->headRest[3] < 2.f) {  // (0.51.0) how far they look down, for the double chin: the head's way ahead against the back's
        const int slot = slotNow(k->head);
        const float* H = slot >= 0 ? reinterpret_cast<const float*>(buf + size_t(n + 1 + slot) * 48) : nullptr;
        const double now = clockNow(), gone = now - L->chinAt;
        if (H && unit(H) && !(gone >= 0 && gone < 0.002)) {
            const float un[4] = {-k->headRest[0], -k->headRest[1], -k->headRest[2], k->headRest[3]}, y[3] = {0.f, feel.side < 0 ? -1.f : 1.f, 0.f};
            float d[4], f[3];
            quatMul(H, un, d), rotate(d, y, f);
            const float bend = std::asin(std::min(1.f, std::max(-1.f, -arms::dot(f, feel.up)))) + g_gazeDown.load(std::memory_order_relaxed);
            // (0.73.71) from 4 deg down, all of it at 23 (was 12 to 38): the user, "I've tested it at both max and minimum, and there is no difference"; the log: a head
            // bent as it is in play gave the chin 5-19 % of its shape
            const float to = std::isfinite(bend) ? Press::ease(bend, 0.07f, 0.40f) : 0.f;
            L->chinDown += (to - L->chinDown) * (gone > 0 && gone < 0.5 ? 1.f - std::exp(-float(gone) / 0.22f) : 1.f), L->chinAt = now;
            g_chinDown.store(L->chinDown, std::memory_order_relaxed);
        }
    }
    if (!quiet && k->played) {  // a hiccup: the jaw drops a little and shuts again (0.50.3). About the body's left-right axis, in the skeleton's space
        static struct { uintptr_t skel = 0; bool seen = false; float l[4] = {}, b[4] = {}; int told = 0; } J;
        if (J.skel != skel) J.seen = false, J.skel = skel;
        const int slot = k->jaw >= 0 ? slotNow(k->jaw) : -1, up = k->jawUp >= 0 ? slotNow(k->jawUp) : -1;
        const float open = std::max(0.11f * hicJaw(clockNow()), 0.17f * burpJaw(clockNow()));
        if (slot < 0 || up < 0) { if (open > 0 && J.told < 3) ++J.told, logf("hiccup: no jaw bone to move (%d %d)", slot, up); }
        else {
            float* d = reinterpret_cast<float*>(buf + size_t(slot) * 48);
            const float* P = reinterpret_cast<const float*>(buf + size_t(n + 1 + up) * 48);
            float q[4];
            memcpy(q, d, 16);
            if (J.seen && (memcmp(d, J.l, 16) == 0 || (quatFar(J.l, J.b) > 1e-5f && quatFar(d, J.l) < 0.1f * quatFar(d, J.b)))) memcpy(q, J.b, 16);
            else memcpy(J.b, d, 16);
            if (open > 0.0005f && unit(q) && unit(P)) {
                const float h = -0.5f * open, turn[4] = {std::sin(h), 0.f, 0.f, std::cos(h)}, back[4] = {-P[0], -P[1], -P[2], P[3]};
                float t[4];
                quatMul(turn, P, t), quatMul(back, t, t), quatMul(t, q, t), arms::one(t);
                if (unit(t)) {
                    memcpy(d, t, 16), memcpy(J.l, t, 16), J.seen = true, wrote = true;
                    if (J.told < 3) ++J.told, logf("hiccup: the jaw moved %.1f deg", open / kDeg);
                }
            } else if (J.seen) memcpy(d, q, 16), J.seen = false, wrote = true;
        }
    }
    if (!quiet && k->played) {
        float lag = g_easeLag.load(std::memory_order_relaxed);
        if (g_wayIn.load(std::memory_order_relaxed)) {
            Pop& j = g_pop;
            const double now = clockNow(), gone = now - j.at;
            if (!(j.skel == skel && j.n == n && gone >= 0 && gone < 0.002)) {  // (not the same frame posed again)
                const int m = std::min(n, kPopSlots);
                const bool known = j.skel == skel && j.n == n && gone >= 0 && gone < 0.3;
                if (!known) j.until = -1;
                float sum = 0;
                for (int i = 0; i < m; ++i) {
                    const float* q = reinterpret_cast<const float*>(buf + size_t(i) * 48);
                    if (known) sum += 2.f * std::acos(std::min(1.f, std::fabs(q[0] * j.q[i][0] + q[1] * j.q[i][1] + q[2] * j.q[i][2] + q[3] * j.q[i][3]))) / kDeg;
                    memcpy(j.q[i], q, 16);
                }
                const float step = known && std::isfinite(sum) ? sum / float(std::max(1, m)) : 0.f;
                if (step > g_popMost.load(std::memory_order_relaxed)) g_popMost.store(step, std::memory_order_relaxed);
                if (step > kPop) j.until = now + 1.1;
                j.skel = skel, j.n = n, j.at = now;
            }
            if (j.until > now) lag = std::max(lag, 0.06f + 0.24f * float((j.until - now) / 1.1));
        } else g_pop.skel = 0;
        Ease& m = g_ease;
        if (lag > 0.001f && n <= kEaseSlots) {
            const double now = clockNow(), gone = now - m.at;
            const bool known = m.skel == skel && m.n == n && gone >= 0 && gone < 0.15;
            const float g = known ? 1.f - std::exp(-float(gone) / lag) : 1.f;
            static uint8_t kept[kEaseSlots];
            memset(kept, 0, size_t(n));
            auto keep = [&](int bone) { if (const int slot = slotNow(bone); slot >= 0) kept[slot] = 1; };
            for (int i = 0; i < k->n; ++i) keep(k->e[i].bone);
            for (int i = 0; i < k->nw; ++i) keep(k->w[i].bone);
            for (int i = 0; i < k->nb; ++i) keep(k->b[i].bone);
            for (int i = 0; i < n; ++i) {
                float* d = reinterpret_cast<float*>(buf + size_t(i) * 48);
                if (!known) memcpy(m.p[i], d, 28);
                else if (easeBone(d, m.p[i], g, kept[i] != 0)) wrote = true;
            }
            m.skel = skel, m.n = n, m.at = now;
        } else m.skel = 0;
    }
    if (clothNow) cloth::poseOutGuarded(k->cloth, skel, buf, n, at, k->count);  // (0.73.12) and ours, after everything
    if (folNow) cloth::followOutGuarded(k->follow, k->x, k->nx, k->bf, k->nbf, k->swing, skel, buf, n, at, k->count);  // (0.73.13)
    if (wrote) reinterpret_cast<void (*)(uintptr_t)>(g_base + kSkelUpdate)(skel);
    if (wrote && worn) {
        Watch& w = k->life->watch;
        const float *const on = objectOf(k->watchOn[w.side]), *const up = objectOf(k->watchUp);
        const int slot = slotNow(k->watch);
        if (on && up && slot >= 0 && w.after(on, up, reinterpret_cast<float*>(buf + size_t(slot) * 48))) {
            reinterpret_cast<void (*)(uintptr_t)>(g_base + kSkelUpdate)(skel);
            if (k->played) g_watchSide.store(w.side, std::memory_order_relaxed), g_watchOff.store(std::max(w.off, g_watchOff.load(std::memory_order_relaxed)), std::memory_order_relaxed);
        }
    }
    if (S && k == &S->s[0]) g_moved.store(most, std::memory_order_relaxed), g_sunk.store(sunk, std::memory_order_relaxed);
}
void poseCb(uintptr_t skel) {
    __try {
        menuTick();
        pose(skel);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (npcSet(skel)) {
            g_npcFault.store(true);
            for (NpcSlot& s : g_npcSlots) s.live.store(0);
            return;
        }
        g_live.store(nullptr);
        g_fault.store(true);
    }
}

// Whose copies are ours: the owner of each bound skeleton's pose jobs, with the maps they use.
struct Owner { uintptr_t owner = 0, skel = 0, map[4] = {}; uintptr_t last = 0; Life* life = nullptr; int maps = 0, bone[2] = {-1, -1}, fore[2] = {-1, -1}; float rest[2][3] = {}, to[2][3] = {}, side[2] = {}, turn = 0; const Swing* hips = nullptr; bool shared = false;
    bool played = false;  // (0.73.12) the played body's
    bool fol = false;     // (0.73.46) the follow's body (SkelSet::fol)
};
Owner g_own[kSkels];
std::atomic_flag g_ownLock = ATOMIC_FLAG_INIT;
struct OwnLock {
    OwnLock() { while (g_ownLock.test_and_set(std::memory_order_acquire)) _mm_pause(); }
    ~OwnLock() { g_ownLock.clear(std::memory_order_release); }
};
std::atomic<int> g_copies{0}, g_sharedOwner{0};  // for the log: copies given the arms' place; owners that aren't one body's
// Those whose skeleton isn't in the list any more. The others stay: without its owner a body's next frame is copied with the
// arms as the game has them, and the shoulders' bones are worked out from that (they jumped for a frame).
void forgetOwners(const uintptr_t* keep, size_t n) {
    OwnLock lk;
    for (Owner& o : g_own) {
        bool in = false;
        for (size_t i = 0; i < n; ++i) in = in || (o.skel && keep[i] == o.skel);
        if (!in) o = Owner{};
        else o.shared = false;  // found out again if it still is
    }
}
void poseJob(uintptr_t job) {
    Set* S = g_live.load(std::memory_order_acquire);
    if (!S || (!S->wide && !cloth::wanted())) return;  // (0.73.12: the cloth probe and the follow need the played body's owner too; copyJob does the rest only when wide)
    const uintptr_t skel = *reinterpret_cast<const uintptr_t*>(job + 0x30), map = *reinterpret_cast<const uintptr_t*>(job + 0x38),
                    owner = *reinterpret_cast<const uintptr_t*>(job + 0x40);
    if (!skel || !map || !owner) return;
    const SkelSet* k = nullptr;
    for (int i = 0; i < S->ns && !k; ++i)
        if (S->s[i].skel == skel) k = &S->s[i];
    OwnLock lk;
    if (!k) {  // somebody else's: an owner of several bodies can't tell their copies apart
        for (Owner& o : g_own)
            if (o.owner == owner && !o.shared) o.shared = true, g_sharedOwner.fetch_add(1, std::memory_order_relaxed);
        return;
    }
    if (k->shoulder == 0 && k->turn <= 0 && k->gap == kNoGap && !k->life && !((k->played || k->fol) && cloth::wanted())) return;
    Owner* o = nullptr;
    for (Owner& x : g_own)
        if (x.skel == skel) o = &x;
    for (Owner& x : g_own)
        if (!o && !x.skel) o = &x;
    if (!o) o = &g_own[0], *o = Owner{};
    if (o->owner != owner) *o = Owner{}, o->owner = owner, o->skel = skel;
    int arms = 0;
    o->life = k->life, o->last = map, o->played = k->played, o->fol = k->fol;
    if (k->fol && cloth::wanted()) cloth::noteFrame(*reinterpret_cast<const uintptr_t*>(job + 0x28), owner);  // (0.73.13) the frames its copies come from
    o->turn = k->turn, o->hips = k->gap > kNoGap ? k->swing : nullptr;
    for (int i = 0; i < k->n && arms < 2; ++i) {
        const Ent& e = k->e[i];
        if (!e.arm) continue;
        const float al = std::sqrt(e.t0[0] * e.t0[0] + e.t0[1] * e.t0[1] + e.t0[2] * e.t0[2]);
        const float kk = al > 0.01f ? 1.f + k->shoulder / al : 1.f;
        o->bone[arms] = e.bone, o->fore[arms] = e.fore, o->side[arms] = e.side;
        for (int a = 0; a < 3; ++a) o->rest[arms][a] = e.t0[a], o->to[arms][a] = e.t0[a] * kk;
        ++arms;
    }
    if (arms < 2) o->bone[arms] = -1;
    bool known = false;
    for (int i = 0; i < o->maps; ++i) known = known || o->map[i] == map;
    if (!known) {
        if (o->maps == 4) memmove(o->map, o->map + 1, 3 * sizeof o->map[0]), o->maps = 3;
        o->map[o->maps++] = map;
    }
}
// Both arms of a frame from their rest places to the new ones, and turned out, where the frame has them already: the game copies the arms first, works the clothes' bones out into that copy, and then copies it
// on, for the cloth among others. Nothing unless both arms are there, at rest or moved. lim: the frame's size in bytes.
bool putArms(uintptr_t frame, size_t lim, const Owner& o) {
    for (int m = 0; m < o.maps; ++m) {
        float* f[2] = {};
        int rest = 0, moved = 0;
        for (int s = 0; s < 2; ++s) {
            if (o.bone[s] < 0) return false;
            const uint16_t ix = *reinterpret_cast<const uint16_t*>(o.map[m] + size_t(o.bone[s]) * 12);
            if ((ix & 0x8000) || (ix & 3) || size_t(ix) * 4 + 12 > lim) break;
            f[s] = reinterpret_cast<float*>(frame + size_t(ix) * 4);
            auto at = [&](const float* p) { return std::fabs(f[s][0] - p[0]) < 1e-5f && std::fabs(f[s][1] - p[1]) < 1e-5f && std::fabs(f[s][2] - p[2]) < 1e-5f; };
            if (at(o.rest[s])) ++rest;
            else if (at(o.to[s])) ++moved;
        }
        if (rest != 2 && moved != 2) continue;
        if (rest == 2) memcpy(f[0], o.to[0], 12), memcpy(f[1], o.to[1], 12);
        bool turned = false;
        const float by = o.played ? (1.f - g_gunUp.load(std::memory_order_relaxed)) * (1.f - g_armsAtRest.load(std::memory_order_relaxed)) : 1.f;  // (0.73.59; 0.73.78: and sitting or lying)
        for (int s = 0; s < 2 && (o.turn > 0 || o.hips); ++s) turned = turnFrame(frame, o.map[m], o.bone[s], o.fore[s], o.side[s], o.turn, o.hips ? o.hips->hip[o.side[s] > 0 ? 0 : 1] : -90.f, lim, o.hips ? o.hips->more[o.side[s] > 0 ? 0 : 1] : 0.f, by) || turned;
        return turned || rest == 2;
    }
    return false;
}
// The lean of the played body, in one copy (LeanShare).
void putLean(uintptr_t from, uintptr_t to, size_t lim, const Owner& o) {
    if (!o.life || !o.last || from < 0x10000 || (from & 3)) return;
    for (int i = 0; i < 4; ++i) {
        const int bone = o.life->share.bone[i];
        if (bone < 0) continue;
        const uint16_t ix = reinterpret_cast<const uint16_t*>(o.last + size_t(bone) * 12)[1];
        if ((ix & 0x8003) || size_t(ix) * 4 + 16 > lim) continue;
        float *t = reinterpret_cast<float*>(to + size_t(ix) * 4), q[4], n[4];
        memcpy(q, t, 16);
        if (memcmp(reinterpret_cast<const void*>(from + size_t(ix) * 4), q, 16) != 0 || !unit(q)) continue;
        const int did = o.life->share.copied(i, from, to, q, n);
        if ((did == 1 || did == 3) && unit(n)) memcpy(t, n, 16);
        if (did && i == 0) g_leanIn[did - 1].fetch_add(1, std::memory_order_relaxed);
    }
}
// The arms of the played body, in one copy (armshare.inc).
void putWorn(uintptr_t from, uintptr_t to, size_t lim, const Owner& o) {
    if (!o.life || !o.last || from < 0x10000 || (from & 3)) return;
    const double now = clockNow();
    for (ArmShare& s : o.life->worn) {
        if (now - s.last > 0.3) continue;
        float q[ArmShare::kB][4] = {}, r[ArmShare::kB][4], *at[ArmShare::kB] = {};
        uint32_t has = 0, m = 0;
        for (int j = 0; j < ArmShare::kB; ++j) {
            if (s.bone[j] < 0) continue;
            const uint16_t ix = reinterpret_cast<const uint16_t*>(o.last + size_t(s.bone[j]) * 12)[1];
            if ((ix & 0x8003) || size_t(ix) * 4 + 16 > lim) continue;
            at[j] = reinterpret_cast<float*>(to + size_t(ix) * 4), memcpy(q[j], at[j], 16);
            // (the upper arm may have been turned out just now; the others are as they were copied, or this isn't a copy of that)
            if (j != 1 && memcmp(reinterpret_cast<const void*>(from + size_t(ix) * 4), q[j], 16) != 0) continue;
            has |= 1u << j;
        }
        const int did = s.copied(o.life->share.works_(to), o.life->share.works_(from), q, has, r, m, now);
        if (did == 1 || did == 3)
            for (int j = 0; j < ArmShare::kB; ++j) if ((m & has & (1u << j)) && unit(r[j])) memcpy(at[j], r[j], 16);
        if (did) g_armIn[did - 1].fetch_add(1, std::memory_order_relaxed);
    }
}
#include "cloth_copies.inc"
void copyJob(uintptr_t job) {
    Set* S = g_live.load(std::memory_order_acquire);
    if (!S) return;
    const uintptr_t owner = *reinterpret_cast<const uintptr_t*>(job + 0x58), to = *reinterpret_cast<const uintptr_t*>(job + 0x28);
    if (cloth::wanted() && owner >= 0x10000 && to >= 0x10000 && !(to & 3)) cloth::copyGuarded(job, owner, to);  // (0.73.12) the cloth probe; (0.73.13) Cloth Follows Body
    if (!S->wide) return;
    if (owner < 0x10000 || to < 0x10000 || (to & 3) || !*reinterpret_cast<const uint8_t*>(job + 0x40)) return;
    OwnLock lk;
    if (g_leanCopies.load(std::memory_order_relaxed))
        for (const Owner& o : g_own)
            if (o.owner == owner && !o.shared && !g_poseQuiet.load(std::memory_order_relaxed)) putLean(*reinterpret_cast<const uintptr_t*>(job + 0x30), to, *reinterpret_cast<const uint32_t*>(job + 0x50), o);
    for (const Owner& o : g_own) {
        if (o.owner != owner || o.shared) continue;
        const uint32_t lim = *reinterpret_cast<const uint32_t*>(job + 0x50);
        const bool did = putArms(to, lim, o);
        if (g_leanCopies.load(std::memory_order_relaxed) && !g_poseQuiet.load(std::memory_order_relaxed)) putWorn(*reinterpret_cast<const uintptr_t*>(job + 0x30), to, lim, o);
        if (did) {
            g_copies.fetch_add(1, std::memory_order_relaxed);
            return;
        }
    }
}
// A fault: the copies are left alone for the rest of the session (a lock held at the fault is given back).
std::atomic<bool> g_copyFault{false};
void copyFaulted() {
    g_copyFault.store(true);
    g_ownLock.clear(std::memory_order_release);
}
// (0.70.0) the time the two hooks take in the game's animation workers, for the performance report
std::atomic<uint64_t> g_hookN[2], g_hookTicks[2], g_hookMax[2];
struct HookTime {
    int k; int64_t t0 = perf::ticks();
    ~HookTime() {
        const uint64_t d = uint64_t(perf::ticks() - t0);
        g_hookN[k].fetch_add(1, std::memory_order_relaxed), g_hookTicks[k].fetch_add(d, std::memory_order_relaxed);
        uint64_t m = g_hookMax[k].load(std::memory_order_relaxed);
        while (d > m && !g_hookMax[k].compare_exchange_weak(m, d)) {}
    }
};
void poseJobGuarded(uintptr_t job) {
    __try {
        poseJob(job);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        copyFaulted();
    }
}
void copyJobGuarded(uintptr_t job) {
    __try {
        copyJob(job);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        copyFaulted();
    }
}
void poseJobCb(uintptr_t job) {
    if (g_copyFault.load(std::memory_order_relaxed)) return;
    HookTime h{0};
    poseJobGuarded(job);
    if (cloth::g_probing.load(std::memory_order_relaxed) && !cloth::g_fault.load(std::memory_order_relaxed)) cloth::poseJobGuarded(job);  // (0.73.12)
}
void copyJobCb(uintptr_t job) {
    if (g_copyFault.load(std::memory_order_relaxed)) return;
    HookTime h{1};
    copyJobGuarded(job);
}

// What a stage gets of a number of the body at Max: from nothing at the game's Max on.
float stageNum(int who, int stage, float ShapeFile::*what) { return g_body[who].s.*what * (partFor(who, stage) + 0.5f * pastFor(who, stage)); }
float swingGrow(int who, int stage) { return 1.f + std::min(0.25f, pastFor(who, stage) / 6.f); }  // (past Max: up to +25 %)
float stageShoulder(int who, int stage) { return stageNum(who, stage, &ShapeFile::shoulder); }  // centimetres
float stageArmsOut(int who, int stage) { return stageNum(who, stage, &ShapeFile::armsOut); }    // degrees
// The gap kept between arms and hips (centimetres), kNoGap: none asked for. The same at every stage above the game's.
float stageHips(int who, int stage) { return stage > kVanillaMax && g_body[who].s.ok ? g_body[who].s.hipsGap[g_st[who].muscle > 0] : kNoGap; }
// How a stage's belly swings: not at all up to the game's Max, then towards the body at Max.
BellyMove stageBelly(int who, int stage) {
    if (stage <= kVanillaMax || !g_body[who].s.ok) return BellyMove{};
    BellyMove b = g_body[who].s.belly;
    b.swing *= partFor(who, stage) * swingGrow(who, stage), b.heavy *= partFor(who, stage) * swingGrow(who, stage);
    return b;
}
// The same for the breasts and the butt (0.30.0).
BellyMove stagePhys(int who, int stage, BellyMove ShapeFile::*what) {
    if (stage <= kVanillaMax || !g_body[who].s.ok) return BellyMove{};
    BellyMove b = g_body[who].s.*what;
    b.swing *= partFor(who, stage) * swingGrow(who, stage);
    return b;
}
shape::Vals stageShape(int who, int stage) {
    shape::Vals v{};
    if (stage <= kVanillaMax || !g_body[who].s.ok) return v;
    const float part = partFor(who, stage) + 0.5f * pastFor(who, stage);
    for (int i = 0; i < shape::EXS; ++i) v[i] = g_body[who].s.ex[i] * (i < shape::C_SIZE ? part : 1.f);
    if (const float t = who == JASON || who == LUCIA ? g_bellyShape[who].load(std::memory_order_relaxed) : 0.f; t != 0 && std::isfinite(t)) {
        // (0.73.0) Belly Type at rest, through Belly Under's bones: soft sits a little lower, firm a little higher and rounder. Never past the rows' own limits
        float& under = v[shape::BL_UNDER];
        float& round = v[shape::BL_ROUND];
        // (only what Belly Type adds is limited: past Max, Belly Under can already be above 2 and must not be cut back)
        if (t < 0) under = std::max(under, std::min(2.f, under + 0.35f * -t * part));
        else under = std::min(under, std::max(-0.5f, under - 0.20f * t * part)), round = std::max(round, std::min(2.f, round + 0.30f * t * part));
    }
    shape::stronger(v, part, g_body[who].s.chestFat);
    return v;
}
float stageLimbs(int who, int stage) { return stage > kVanillaMax && g_body[who].s.ok ? g_body[who].s.limbs * 0.01f * (partFor(who, stage) + 0.5f * pastFor(who, stage)) : 0.f; }
// The face a stage gets: none up to the game's Max, then towards the body at Max.
Face stageFace(int who, int stage) {
    Face f{};
    for (int i = 0; i < NF; ++i) f[i] = g_body[who].s.face[i] * partFor(who, stage) * (1.f + 0.2f * pastFor(who, stage));  // (past Max: up to +30 %)
    return f;
}
// A garment's bone: GM_ and a layer (L00.., U00.., BRA, or SRFL: things worn on top of clothes), or GM_CULL (0.57.0): the shell jackets bring along,
// by its name and place what hides the clothes and the skin under them. The game keeps it on the body's shape as it does the clothes; left out of ours,
// it stood 4 cm behind the jacket at the chest.
// (0.73.56) Off for good, its row (Jackets Hide What Is Under) gone: the user, "This is already handled by the newer function for masking
// or unmasking for each garment. It should be removed." (Body Under Clothes and Keep Its Skin Mask.) Off is how they played it.
std::atomic<bool> g_shell{false};
bool shellName(const char* s) { return _strnicmp(s, "gm_cull_", 8) == 0; }
bool garmentName(const char* s) {
    if (_strnicmp(s, "gm_", 3) != 0) return false;
    s += 3;
    if (_strnicmp(s, "bra_", 4) == 0 || _strnicmp(s, "srfl_", 5) == 0) return true;
    if (_strnicmp(s, "cull_", 5) == 0) return g_shell.load(std::memory_order_relaxed);
    return (s[0] == 'L' || s[0] == 'l' || s[0] == 'U' || s[0] == 'u') && s[1] == '0' && s[2] >= '0' && s[2] <= '9' && s[3] == '_';
}

// ---- which garment a part is from, and how much larger each garment is ------------------------------------------
// Garments bring standard sets of bones (parts): GM_U01 torso, elbows, forearms (tops, dresses), GM_L01 (bottoms, dresses),
// GM_Bra. Two garments with the same set share one part on the skeleton, the last one's (game+47AF200), so one size goes
// for a layer: the largest of what the garments in it want. A part lies in its model's file right behind the model
// ({.., +0x18 its first part, .., +0xA8 name}; parts 0x80 apart), and the name tells the garment:
// "dressmini_fr1_013_slim_high_full.#dr". Colours of a garment share the model. The other garments of a layer are known by
// their items (the ped's MetaPed list, as Kerosene's metaped.cpp reads it), once each was seen as the part's owner.
enum Layer { TOP = 0, BOTTOM = 1, BRA = 2, LAYERS = 3 };
struct Fit { float size = -1, belly = -1, under = -1, chest = -1, butt = -1, hips = -1, love = -1, arms = -1, behind = -1; };  // (behind: cm, 0.73.3)
// under, chest, butt: the belly's, the breasts' and the butt's skin below it, this much smaller; hips: its own hips and butt, smaller;
// arms: the arms' skin below its sleeves, smaller; love: the shape's love handles, smaller on both (body.love_handles);
                                                      // percent; below 0: not set, the kind's default
std::map<std::string, Fit> g_fits;                    // by garment ("dressmini_fr1_013")
std::map<uint32_t, std::string> g_items;              // item -> its model's name
bool g_fitsDirty = false;
int g_version = 0;                                    // counts changes of any size
// (0.73.0) Belly Type, on the script thread: the swing eased to the row's value in about half a second; the shape at rest in five steps half a
// second apart (2.5 s, never in one frame), each step a binding again (12-14 ms each, as for a change of stage).
void bellyTypeTick(float dt) {
    static float aim[2] = {}, per[2] = {};
    static float wait = 0;
    const float g = 1.f - std::exp(-std::max(0.f, dt) / 0.15f);
    for (int w = 0; w < 2; ++w) {
        const float want = g_bellyWant[w].load(std::memory_order_relaxed);
        float t = g_bellyType[w].load(std::memory_order_relaxed);
        t += (want - t) * g;
        if (std::fabs(want - t) < 0.002f || !std::isfinite(t)) t = std::isfinite(want) ? want : 0.f;
        g_bellyType[w].store(t, std::memory_order_relaxed);
    }
    if ((wait -= dt) > 0) return;
    wait = 0.5f;
    bool moved = false;
    for (int w = 0; w < 2; ++w) {
        const float want = g_bellyWant[w].load(std::memory_order_relaxed), s = g_bellyShape[w].load(std::memory_order_relaxed);
        if (want != aim[w]) aim[w] = want, per[w] = std::max(0.2f, std::fabs(want - s) / 5.f);
        if (s == want) continue;
        const float d = want - s, next = std::fabs(d) <= per[w] ? want : s + (d > 0 ? per[w] : -per[w]);
        g_bellyShape[w].store(next, std::memory_order_relaxed), moved = true;
        if (next == want) logf("belly type: %s's shape at rest now %+.0f%%", whoName(w), want * 100.f);
    }
    if (moved) ++g_version;
}
constexpr float kUnderDefault = 5.f, kUnderMost = 50.f;
constexpr float kDressButt = 10.f, kDressHips = 15.f;
// (0.73.1) robes and towels: long, over the butt, but made like a jacket (no bones of their own at the butt, so Room in Clothes can't move them
// out there): the skin goes in under them instead. The butt's own limit is higher than the others', for the biggest stages.
constexpr float kRobeButt = 35.f, kRobeHips = 0.f, kButtMost = 80.f;  // (0.73.3: hips 0: "hips" makes the garment smaller there, which pulled the robe in)
enum Zone { BELLY = 0, CHEST = 1, BUTT = 2, ARMS = 3, ZONES = 4 };
// The skin of the belly's front and of the breasts hangs on these bones of the body (ambient_femalebody / malebody), each
// with its share of Belly Under / Chest Under: what the shape does to them is taken back by that much. Dresses have no
// weight on the belly's and little on the breasts' (the neckline's edge), so the skin below goes in, not the dress. Of the
// breasts only the bones the shape moves outward: the others would come out.
struct SkinBone { const char* name; float share; Zone zone; };
const SkinBone kSkin[] = {{"BM_Stomach", 1.f, BELLY}, {"BM_Stomach_low", 1.f, BELLY}, {"BM_Stomach_L_low", 1.f, BELLY}, {"BM_Stomach_R_low", 1.f, BELLY},
                          {"BM_StomachUpper", 0.8f, BELLY}, {"BM_pelvisFront", 0.8f, BELLY}, {"BM_L_Spine1", 0.5f, BELLY}, {"BM_R_Spine1", 0.5f, BELLY},
                          {"BM_L_Spine0", 0.5f, BELLY}, {"BM_R_Spine0", 0.5f, BELLY},
                          {"BM_L_Breast", 1.f, CHEST}, {"BM_R_Breast", 1.f, CHEST}, {"SEC_L_Mid_Breast", 1.f, CHEST}, {"SEC_R_Mid_Breast", 1.f, CHEST},
                          {"BM_L_Butt", 1.f, BUTT}, {"BM_R_Butt", 1.f, BUTT}, {"BM_pelvisRear", 1.f, BUTT}, {"BM_L_Pelvis", 0.5f, BUTT},
                          {"BM_R_Pelvis", 0.5f, BUTT}, {"BM_L_Thigh", 0.5f, BUTT}, {"BM_R_Thigh", 0.5f, BUTT},
                          {"BM_L_UpperArm", 1.f, ARMS}, {"BM_L_UpperArmLo", 1.f, ARMS}, {"BM_L_Bicep", 1.f, ARMS}, {"BM_L_Tricep", 1.f, ARMS},
                          {"BM_L_DeltoidMid", 1.f, ARMS}, {"BM_L_DeltoidFront", 1.f, ARMS}, {"BM_L_DeltoidBack", 1.f, ARMS}, {"BM_L_DeltoidDefinition", 1.f, ARMS},
                          {"BM_R_UpperArm", 1.f, ARMS}, {"BM_R_UpperArmLo", 1.f, ARMS}, {"BM_R_Bicep", 1.f, ARMS}, {"BM_R_Tricep", 1.f, ARMS},
                          {"BM_R_DeltoidMid", 1.f, ARMS}, {"BM_R_DeltoidFront", 1.f, ARMS}, {"BM_R_DeltoidBack", 1.f, ARMS}, {"BM_R_DeltoidDefinition", 1.f, ARMS}};

// "dressmini_fr1_013_slim_high_full.#dr" -> "dressmini_fr1_013": up to the number after the sex ("_fr1_", "_mr1_").
std::string garmentOf(const std::string& name) {
    for (size_t i = 0; i + 5 < name.size(); ++i)
        if (name[i] == '_' && (name[i + 1] == 'f' || name[i + 1] == 'm') && isalpha(uint8_t(name[i + 2])) && isdigit(uint8_t(name[i + 3])) && name[i + 4] == '_') {
            size_t e = i + 5;
            while (e < name.size() && isalnum(uint8_t(name[e]))) ++e;
            return name.substr(0, e);
        }
    return name.substr(0, name.find('.'));
}
// "player_story000_00_tshirtcrop_fr1_000.." -> "tshirtcrop"
std::string kindOf(const std::string& name) {
    const std::string g = garmentOf(name);
    size_t e = g.size();
    for (int k = 0; k < 2; ++k) e = e ? g.rfind('_', e - 1) : std::string::npos, e = e == std::string::npos ? 0 : e;
    if (!e) return g;
    const size_t b = g.rfind('_', e - 1);
    return g.substr(b == std::string::npos ? 0 : b + 1, e - (b == std::string::npos ? 0 : b + 1));
}
bool starts(const std::string& s, const char* p) { return s.compare(0, strlen(p), p) == 0; }
// (0.73.29) Jewellery and the like: never a layer's garment while a real one is worn with it (the game names the dress's chest part after the
// necklace worn with it), never on Room in Clothes' list, never a source of its values.
bool accessory(const std::string& name) {
    if (name.empty()) return false;
    const std::string k = kindOf(name);
    for (const char* p : {"necklace", "earring", "bracelet", "bangle", "ring", "watch", "glasses", "sunglasses", "choker", "chain", "pendant", "anklet", "piercing", "hairtie", "scrunchie"})
        if (starts(k, p)) return true;
    // (0.73.48) anything worn at the neck, and the rest of the game's own kinds of the sort (read from vicerpf's name list: wrapbandana,
    // wrapneckgaiter, wrapbalaclava, wrapscuba, neckweartie/bowtie/pussybow/stethoscope, bandanaheadband/pirate, shades*, specs*, masks*, ...).
    // The user: "Bandanas are detected as a top & dress piece ... We need any neck accessory to not be assigned to this page either."
    for (const char* p : {"wrap", "neckwear", "bandana", "scarf", "shawl", "neckerchief", "shades", "specs", "masks", "badge", "pins", "headphones", "hairaccs",
                          "bodychain", "bodypiercing", "tagname", "goggles", "teeth"})
        if (starts(k, p)) return true;
    return false;
}
// What a garment without sizes of its own gets: below dresses the belly and the breasts go in a little;
// bottoms fit as they are.
Fit defaultFit(const std::string& name) {
    const std::string k = kindOf(name);
    if (starts(k, "dress") || starts(k, "shirtdress")) return {0.f, 0.f, kUnderDefault, kUnderDefault, kDressButt, kDressHips, 0.f, 0.f};
    if (k.find("robe") != std::string::npos || starts(k, "towel")) return {0.f, 0.f, kUnderDefault, kUnderDefault, kRobeButt, kRobeHips, 0.f, 0.f};  // (0.73.1: "jacketrobe" was a jacket)
    for (const char* p : {"pants", "shorts", "skirt"})
        if (starts(k, p)) return {0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
    return {0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
}
Fit fitOf(const std::string& name) {
    Fit f = defaultFit(name);
    auto it = g_fits.find(garmentOf(name));
    if (it != g_fits.end()) {
        if (it->second.size >= 0) f.size = it->second.size;
        if (it->second.belly >= 0) f.belly = it->second.belly;
        if (it->second.under >= 0) f.under = it->second.under;
        if (it->second.chest >= 0) f.chest = it->second.chest;
        if (it->second.butt >= 0) f.butt = it->second.butt;
        if (it->second.hips >= 0) f.hips = it->second.hips;
        if (it->second.love >= 0) f.love = it->second.love;
        if (it->second.arms >= 0) f.arms = it->second.arms;
        if (it->second.behind >= 0) f.behind = it->second.behind;
    }
    return f;
}
void saveFits() {
    std::ofstream f(wpath(g_dir + "garments.ini"), std::ios::trunc);
    if (!f) return;
    f << "# Living Large: clothes per garment, percent. size, belly: larger than the body. under, chest, butt, arms: the skin\n"
         "# smaller below it. hips: the garment smaller there. love: less of the shape's love handles while worn. keepmask: Room in Clothes > Keep Its Skin Mask. Delete a line for the default. While the game runs: Tools > Reload Settings Files after a change.\n";
    char b[64];
    for (auto& g : g_fits) {
        if (g.second.size >= 0) snprintf(b, sizeof b, "%g", double(g.second.size)), f << "size." << g.first << "=" << b << "\n";
        if (g.second.belly >= 0) snprintf(b, sizeof b, "%g", double(g.second.belly)), f << "belly." << g.first << "=" << b << "\n";
        if (g.second.under >= 0) snprintf(b, sizeof b, "%g", double(g.second.under)), f << "under." << g.first << "=" << b << "\n";
        if (g.second.chest >= 0) snprintf(b, sizeof b, "%g", double(g.second.chest)), f << "chest." << g.first << "=" << b << "\n";
        if (g.second.butt >= 0) snprintf(b, sizeof b, "%g", double(g.second.butt)), f << "butt." << g.first << "=" << b << "\n";
        if (g.second.hips >= 0) snprintf(b, sizeof b, "%g", double(g.second.hips)), f << "hips." << g.first << "=" << b << "\n";
        if (g.second.love >= 0) snprintf(b, sizeof b, "%g", double(g.second.love)), f << "love." << g.first << "=" << b << "\n";
        if (g.second.arms >= 0) snprintf(b, sizeof b, "%g", double(g.second.arms)), f << "arms." << g.first << "=" << b << "\n";
        if (g.second.behind >= 0) snprintf(b, sizeof b, "%g", double(g.second.behind)), f << "behind." << g.first << "=" << b << "\n";
    }
    static const char* const kWhoKey[2] = {"jason", "lucia"};
    for (int w = 0; w < 2; ++w) {  // (0.73.36) Room in Clothes > Keep Its Skin Mask; (0.73.81) and Body Under Clothes, for each character
        f << "bodyunder." << kWhoKey[w] << "=" << skinmask::g_wantOf[w].load() << "\n";
        for (const std::string& g : skinmask::g_keepOf[w]) f << "keepmask." << kWhoKey[w] << "." << g << "=1\n";
    }
    f << "# Items seen and their models.\n";
    for (auto& i : g_items) snprintf(b, sizeof b, "item.%08X=", i.first), f << b << i.second << "\n";
    g_fitsDirty = false;
}
void loadFits() {
    bool underSet = false;
    for (auto& e : readIni(g_dir + "garments.ini")) {
        const float v = strtof(e.second.c_str(), nullptr);
        const float ok = std::isfinite(v) ? std::min(15.f, std::max(0.f, v)) : 0.f;
        if (starts(e.first, "size.")) g_fits[e.first.substr(5)].size = std::min(10.f, ok);
        else if (starts(e.first, "belly.")) g_fits[e.first.substr(6)].belly = ok;
        else if (starts(e.first, "under.")) g_fits[e.first.substr(6)].under = std::isfinite(v) ? std::min(kUnderMost, std::max(0.f, v)) : 0.f;
        else if (starts(e.first, "chest.")) g_fits[e.first.substr(6)].chest = std::isfinite(v) ? std::min(kUnderMost, std::max(0.f, v)) : 0.f;
        else if (starts(e.first, "butt.")) g_fits[e.first.substr(5)].butt = std::isfinite(v) ? std::min(kButtMost, std::max(0.f, v)) : 0.f;
        else if (starts(e.first, "hips.")) g_fits[e.first.substr(5)].hips = std::isfinite(v) ? std::min(kUnderMost, std::max(0.f, v)) : 0.f;
        else if (starts(e.first, "love.")) g_fits[e.first.substr(5)].love = std::isfinite(v) ? std::min(100.f, std::max(0.f, v)) : 0.f;
        else if (starts(e.first, "arms.")) g_fits[e.first.substr(5)].arms = std::isfinite(v) ? std::min(kUnderMost, std::max(0.f, v)) : 0.f;
        else if (starts(e.first, "behind.")) g_fits[e.first.substr(7)].behind = std::isfinite(v) ? std::min(15.f, std::max(0.f, v)) : 0.f;
        else if (starts(e.first, "item.")) g_items[uint32_t(strtoul(e.first.c_str() + 5, nullptr, 16))] = e.second;
        else if (starts(e.first, "bodyunder.")) {  // (0.73.81)
            const int w = e.first == "bodyunder.lucia" ? 1 : e.first == "bodyunder.jason" ? 0 : -1;
            if (w >= 0) skinmask::g_wantOf[w].store(std::max(0, std::min(3, atoi(e.second.c_str())))), underSet = true;
        } else if (starts(e.first, "keepmask.jason.") && e.first.size() > 15 && v != 0) skinmask::g_keepOf[0].insert(e.first.substr(15));
        else if (starts(e.first, "keepmask.lucia.") && e.first.size() > 15 && v != 0) skinmask::g_keepOf[1].insert(e.first.substr(15));
        else if (starts(e.first, "keepmask.") && e.first.size() > 9 && v != 0) {  // (0.73.36; one set for both before 0.73.81: given to each)
            skinmask::g_keepOf[0].insert(e.first.substr(9)), skinmask::g_keepOf[1].insert(e.first.substr(9));
            g_fitsDirty = true;
        }
    }
    if (!underSet) {  // (0.73.81) before, one saved menu value for both: given to each
        for (auto& e : readIni(g_dir + "values.ini"))
            if (e.first == "Room in Clothes/Body Under Clothes") {
                const int v = std::max(0, std::min(3, atoi(e.second.c_str())));
                skinmask::g_wantOf[0].store(v), skinmask::g_wantOf[1].store(v), g_fitsDirty = true;
            }
    }
    skinmask::g_keepWho = -1;
}

// Room in Clothes for each garment (0.38.0; rooms.ini): the sliders' values by the garment's name. One that isn't here has the general ones, which are
// in the body's file as before. g_gap: centimetres a garment whose button popped gapes at the belly, until other clothes are put on.
std::map<std::string, Vals> g_rooms;
bool g_roomsDirty = false;
std::string g_gapOn;
void saveRooms() {
    std::ofstream f(wpath(g_dir + "rooms.ini"), std::ios::trunc);
    if (!f) return;
    f << "# Living Large: Room in Clothes, per garment, percent. Written by the menu. A garment that isn't here has the general values (presets).\n";
    char b[64];
    for (auto& g : g_rooms) {
        f << g.first << ".own=1\n";
        for (auto& r : g.second) if (r.second != 0 || r.first == std::string("room.") + room::kTipKey) snprintf(b, sizeof b, "=%g\n", double(r.second)), f << g.first << "." << r.first << b;  // (0.73.8: a Butt Tip of 0 is kept: it turns Butt Follow off)
    }
    g_roomsDirty = false;
}
void loadRooms() {
    g_rooms.clear(), g_roomsDirty = false;
    for (auto& e : readIni(g_dir + "rooms.ini")) {
        const size_t dot = e.first.find('.');
        if (dot == std::string::npos || dot == 0) continue;
        Vals& v = g_rooms[e.first.substr(0, dot)];
        const std::string key = e.first.substr(dot + 1);
        const float x = strtof(e.second.c_str(), nullptr);
        for (const room::Row& r : room::kRows) if (key == std::string("room.") + r.key && std::isfinite(x)) v[key] = std::min(200.f, std::max(-200.f, x));
    }
}
// (0.73.8) Clothes that hang loose over the butt: dresses, skirts, robes and towels (as addBobs' loose)
bool looseKind(const std::string& owner) {
    if (owner.empty()) return false;
    const std::string k = kindOf(owner);
    for (const char* p : {"dress", "shirtdress", "skirt", "towel", "jacketrobe", "robe"}) if (starts(k, p)) return true;
    return false;
}
// (0.73.8) Butt Follow's strength for a layer (1: 100 %), from Butt Tip: the garment's own value if it has one; else, for loose clothes, the general
// one if given, else 100 %; a top that isn't loose follows only if it is long (room::kLongTop: addShape looks); anything else not at all.
float buttFollowOf(int layer, const std::string& owner, float own, float general) {
    if (own != room::kUnset) return std::max(0.f, std::min(2.f, own));
    if (looseKind(owner)) return general != room::kUnset ? std::max(0.f, std::min(2.f, general)) : 1.f;
    return layer == TOP && !owner.empty() ? room::kLongTop : 0.f;
}
room::Each roomsFor(const room::Vals& general, const std::string (&owner)[LAYERS]) {
    room::Each out;
    const int tip = room::tipRow();
    for (int l = 0; l < LAYERS; ++l) {
        const std::string g = owner[l].empty() ? "" : garmentOf(owner[l]);
        const auto it = g_rooms.find(g);
        const bool own = it != g_rooms.end() && !g.empty();
        out[size_t(l)] = own ? roomIn(it->second) : general;
        if (!g.empty() && g == g_gapOn)
            for (int i = 0; i < room::kN; ++i) if (!strcmp(room::kRows[i].key, "body.belly_fat")) out[size_t(l)][size_t(i)] += 0.65f;
        if (tip >= 0) out[size_t(l)][size_t(tip)] = buttFollowOf(l, owner[l], own ? out[size_t(l)][size_t(tip)] : room::kUnset, general[size_t(tip)]);
    }
    return out;
}
// (0.73.26) Room in Clothes by garment: every worn garment with values of its own (the layers' owners and the garments sharing them). A layer's
// values came from its owner alone, so with a necklace or a bag strap as the top's owner a dress's or a hoodie's own chest rows never reached
// its bones, and the strap's did. Now each part takes its own garment's values; the layer's are only for a garment without any.
using RoomsBy = std::vector<std::pair<std::string, room::Vals>>;
RoomsBy roomsByGarment(const std::string (&owner)[LAYERS], const std::string (&others)[LAYERS], const std::vector<std::string>& worn) {
    RoomsBy out;
    auto take = [&](const std::string& name) {
        const std::string g = name.empty() ? "" : garmentOf(name);
        if (g.empty() || accessory(g)) return;  // (0.73.29: an accessory's part takes its layer's values, the real garment's)
        for (const auto& e : out) if (e.first == g) return;
        const auto it = g_rooms.find(g);
        if (it == g_rooms.end()) return;
        room::Vals v = roomIn(it->second);
        if (g == g_gapOn)
            for (int i = 0; i < room::kN; ++i) if (!strcmp(room::kRows[i].key, "body.belly_fat")) v[size_t(i)] += 0.65f;
        out.emplace_back(g, v);
    };
    for (const std::string& g : worn) take(g);  // (0.73.38) every garment part's own: a jacket over a shirt, too
    for (int l = 0; l < LAYERS; ++l) {
        take(owner[l]);
        for (size_t a = 0; a < others[l].size();) {
            size_t e = others[l].find(", ", a);
            if (e == std::string::npos) e = others[l].size();
            take(others[l].substr(a, e - a));
            a = e + 2;
        }
    }
    return out;
}

// The name of the model a part belongs to ("" when it can't be told).
std::string modelName(uintptr_t part, uintptr_t* holder = nullptr) {  // (holder: 0.73.12, the struct the name was found in)
    constexpr size_t kBack = 0x1400;
    static uint8_t b[kBack + 0x100];
    memset(b, 0, sizeof b);
    for (size_t o = 0; o < sizeof b;) {  // (0.73.87) a page at a time, by sure(): 42 reads before, each of them an error when the part is gone
        const uintptr_t a = part - kBack + o;
        const size_t k = std::min(sizeof b - o, size_t(0x1000 - (a & 0xFFF)));
        if (!sure(a, b + o, k)) memset(b + o, 0, k);
        o += k;
    }
    for (size_t x = kBack - 0x20; x >= 8; x -= 8) {
        uintptr_t first = 0, name = 0;
        memcpy(&first, b + x + 0x18, 8);
        if (first > part || first + 0x800 < part || (part - first) % 0x80 || first < part - kBack + x) continue;
        memcpy(&name, b + x + 0xA8, 8);
        char s[96] = {};
        if (name < 0x10000) continue;
        sureText(name, s, sizeof s);  // (0.73.87)
        const char* dot = strstr(s, ".#");
        bool plain = dot != nullptr;
        for (const char* c = s; *c && plain; ++c) plain = *c > 32 && *c < 127;
        if (plain) {
            if (holder) *holder = part - kBack + x;
            return std::string(static_cast<const char*>(s), dot);
        }
    }
    return "";
}
struct WornItem { uint32_t item, cat; };
// The ped's MetaPed components (game+FE83B0 gives the object from the ECS id by these tables; +0x160 count, +0x168 blocks
// of three 0x28-byte entries; a definition: +0x50 item, +0x54 category).
std::vector<WornItem> wornBy(uintptr_t ped) {
    std::vector<WornItem> out;
    uint32_t ecs = 0, stride = 0, n = 0;
    uintptr_t table = 0, pool = 0, arr = 0, size = 0;
    uint16_t ix = 0xFFFF;
    if (!rd(ped + kEcsOff, ecs) || (ecs & 0x3E0000) != 0x60000 || !rd(g_base + 0x0ABBEECC, stride) || !rd(g_base + 0x0ABBEED8, table) ||
        !rd(g_base + 0x0ABBEEE8, pool) || !rd(table + 2 * uint64_t((ecs & 0x1FFFF) * stride + 7), ix) || ix == 0xFFFF || !rd(pool + 0x70, arr) ||
        !rd(pool + 0x78, size))
        return out;
    const uintptr_t meta = arr + ix * size;
    if (!rd(meta + 0x160, n) || n > 256) return out;
    for (uint32_t i = 0; i < n; ++i) {
        uintptr_t block = 0, def = 0;
        WornItem w{};
        if (!rd(meta + 0x168 + i / 3 * 8, block) || !rd(block + i % 3 * 0x28, def) || !rd(def + 0x50, w)) break;
        out.push_back(w);
    }
    return out;
}
// (0.71.11) A ped's top-speed limit, read only. Its motion component (ECS type 0x2C, by the same tables as wornBy) holds the
// max move blend ratio at +0x14E0 and, at +0x14E8, the mark SET_PED_MAX_MOVE_BLEND_RATIO sets (game+4BE0BD0). Each frame
// the game puts the limit back to 3.0 unless that mark is on (game+4FD5CD0, called from game+4FD5C60); only
// PED::_0x213B0A1D34B279B2 takes the mark off (game+4BC7EE0 -> 4BEE6F0). The game's own short limits (1.25 from one of
// its movement helpers, vtable game+62F94E0) write the value alone and count on that reset to undo them.
bool topSpeedOf(const Ped& p, float& limit, bool& held) {
    if (!gameOk() || !p.valid()) return false;
    const uintptr_t ped = guardedResolve(p.a, p.b);
    uint32_t ecs = 0, stride = 0;
    uintptr_t table = 0, pool = 0, arr = 0, size = 0;
    uint16_t ix = 0xFFFF;
    uint8_t mark = 0;
    if (!ped || !rd(ped + kEcsOff, ecs) || (ecs & 0x3E0000) != 0x60000 || !rd(g_base + 0x0ABBEECC, stride) || !rd(g_base + 0x0ABBEED8, table) ||
        !rd(g_base + 0x0ABBEEE8, pool) || !rd(table + 2 * uint64_t((ecs & 0x1FFFF) * stride + 0x2C), ix) || ix == 0xFFFF || !rd(pool + 0x2C0, arr) ||
        !rd(pool + 0x2C8, size) || !arr || !rd(arr + ix * size + 0x14E0, limit) || !rd(arr + ix * size + 0x14E8, mark))
        return false;
    held = mark != 0;
    return true;
}
// (0.73.57) A ped's stance, read only, from the same motion component: +0x14 the one it is in, +0x18 the one asked for (0 standing,
// 1 crouched; seen live on the played character, 2026-12-27). The game's request (game+A00F00) writes +0x18 and marks +0x40 while
// the change is under way; its own readers take +0x18 then (game+57BFDD0 reads [A + [A+0x40]*4 + 0x14]).
bool stanceOf(const Ped& p, int& in, int& asked) {
    if (!gameOk() || !p.valid()) return false;
    const uintptr_t ped = guardedResolve(p.a, p.b);
    uint32_t ecs = 0, stride = 0;
    uintptr_t table = 0, pool = 0, arr = 0, size = 0;
    uint16_t ix = 0xFFFF;
    int32_t a = 0, b = 0;
    if (!ped || !rd(ped + kEcsOff, ecs) || (ecs & 0x3E0000) != 0x60000 || !rd(g_base + 0x0ABBEECC, stride) || !rd(g_base + 0x0ABBEED8, table) ||
        !rd(g_base + 0x0ABBEEE8, pool) || !rd(table + 2 * uint64_t((ecs & 0x1FFFF) * stride + 0x2C), ix) || ix == 0xFFFF || !rd(pool + 0x2C0, arr) ||
        !rd(pool + 0x2C8, size) || !arr || size < 0x20 || !rd(arr + ix * size + 0x14, a) || !rd(arr + ix * size + 0x18, b))
        return false;
    if (a < 0 || a > 5 || b < 0 || b > 5) return false;  // (the request takes 0-5 only: anything else is not this)
    in = a, asked = b;
    return true;
}
// As the log shows it: "3.00 (not held)", "1.25 (HELD)", "none" (the game's FLT_MAX before anything set it), "?".
const char* topSpeedText(const Ped& p, char* out, size_t n) {
    float lim = 0;
    bool held = false;
    if (!topSpeedOf(p, lim, held)) snprintf(out, n, "?");
    else if (lim > 1e30f) snprintf(out, n, "none (%s)", held ? "HELD" : "not held");
    else snprintf(out, n, "%.2f (%s)", lim, held ? "HELD" : "not held");
    return out;
}
#include "catnames.inc"
// (0.63.1) Tools > List What Is Drawn: every model on the played body's skeleton (its name, its first bone, how many) and every MetaPed piece worn.
std::atomic<bool> g_listAsk{false};
struct Cat { const char* name; const char* kind; uint8_t layers; };
constexpr uint8_t bitOf(Layer l) { return uint8_t(1u << l); }
// Clothing categories (also with "alt" and "proxy" before them): how their models' names start, the layers they fill.
const Cat kCats[] = {
    {"shirts", "shirt", bitOf(TOP)},   {"tshirts", "tshirt", bitOf(TOP)},         {"tanktops", "tanktop", bitOf(TOP)},
    {"sweatshirts", "sweatshirt", bitOf(TOP)}, {"hoodies", "hoodie", bitOf(TOP)}, {"jackets", "jacket", bitOf(TOP)},
    {"coats", "coat", bitOf(TOP)},     {"vests", "vest", bitOf(TOP)},             {"gilets", "gilet", bitOf(TOP)},
    {"basetops", "basetop", bitOf(TOP)}, {"dress", "dress", bitOf(TOP) | bitOf(BOTTOM)}, {"dress", "shirtdress", bitOf(TOP) | bitOf(BOTTOM)},
    {"costume", "costume", bitOf(TOP) | bitOf(BOTTOM)}, {"pants", "pants", bitOf(BOTTOM)}, {"shorts", "shorts", bitOf(BOTTOM)},
    {"skirts", "skirt", bitOf(TOP) | bitOf(BOTTOM)}, {"basebottoms", "basebottom", bitOf(BOTTOM)}, {"bras", "bra", bitOf(BRA)},
    {"lingerie", "lingerie", bitOf(BRA)}, {"swimsuit", "swimsuit", bitOf(TOP) | bitOf(BOTTOM) | bitOf(BRA)},
    {"fullbody", "fullbody", bitOf(TOP) | bitOf(BOTTOM)},  // (0.73.60) rompers, overalls, boiler suits, bodysuits: fullbodyromper_fr1_003
    {"fullbody", "bodysuit", bitOf(TOP) | bitOf(BOTTOM)},  // (0.73.60) bodysuitsport_fr1_000, the same kind of one-piece
};
bool isCat(uint32_t h, const Cat& c) {
    const std::string n = c.name;
    return h == joaat(n.c_str()) || h == joaat(("alt" + n).c_str()) || h == joaat(("proxy" + n).c_str());
}

// How much of Belly a garment bone gets: the front of the waist all of it, fading out around it.
float bellyShare(const char* s) {
    const char* p = strstr(s, "_C_");
    if (!p) return 0;
    p += 3;
    const char* side = strrchr(p, '_');
    if (!side) return 0;
    const bool front = !strcmp(side, "_CF") || !strcmp(side, "_LF") || !strcmp(side, "_RF"), flank = !strcmp(side, "_L") || !strcmp(side, "_R");
    if (!strncmp(p, "Spine0", 6) || !strncmp(p, "Spine1", 6)) return front ? 1.f : flank ? 0.4f : 0.f;
    if (!strncmp(p, "Pelvis", 6)) return front ? 0.7f : 0.f;
    if (!strncmp(p, "Spine3", 6)) return front ? 0.4f : 0.f;
    return 0;
}
// How much of Hips a bone of the bottoms' set takes back. The shape moves these bones twice as far out as the tops' set
// (270 mm against 140 at the back of the hips, Lucia's Max), which puts most dresses 60-80 mm behind her. The
// shares were fitted on the dresses' meshes: all of it at the cheeks, little at the lower back and below, where they are close.
float hipShare(const char* s) {
    static const struct { const char* name; float share; } k[] = {
        {"GM_L01_C_Pelvis_LB", 1.f}, {"GM_L01_C_Pelvis_RB", 1.f}, {"GM_L01_C_Pelvis_L", 0.8f}, {"GM_L01_C_Pelvis_R", 0.8f}, {"GM_L01_C_Pelvis_CB", 0.5f},
        {"GM_L01_L_ThighButt_CB", 0.7f}, {"GM_L01_R_ThighButt_CB", 0.7f}, {"GM_L01_L_Thigh01_O", 0.5f}, {"GM_L01_R_Thigh01_O", 0.5f}};
    for (auto& b : k)
        if (_stricmp(s, b.name) == 0) return b.share;
    return 0;
}
// What a skeleton's clothes are and the size each layer gets.
struct Dressed {
    std::string owner[LAYERS];   // the model whose part the layer has
    std::string vest;            // (0.73.85) a vest's model: body armour, a life vest, a waistcoat
    std::string jacket;          // (0.73.38) a jacket's model (or a coat's, a cardigan's, a zip hoodie's), whatever owns the top
    std::string top;             // (0.73.47) the top's garment that is no jacket, strap or bag: Room in Clothes' Top or Dress
    std::vector<std::string> worn;  // (0.73.38) every garment part's garment
    std::vector<std::pair<uintptr_t, std::string>> bare;  // (0.73.60) garments drawn with no part of their own: their drawable and model (bareOf)
    std::string others[LAYERS];  // garments sharing it
    Fit fit[LAYERS];
    bool has[LAYERS] = {};
    float love = 0;              // and of the shape's love handles
    float in[ZONES] = {};        // the belly's, breasts' and butt's skin: the most any of them asks for
};
int layerOf(const char* bone) {
    if (_strnicmp(bone, "gm_bra", 6) == 0) return BRA;
    return bone[3] == 'L' || bone[3] == 'l' ? BOTTOM : TOP;  // GM_SRFL (things on top of clothes) goes with the top
}
template <class F> void eachPart(const Skel& s, F f) {  // f(part, its bones, their number, index of the first)
    uint32_t bone = 0;
    for (uint32_t i = 0; i < s.parts && bone < s.count; ++i) {
        uintptr_t part = 0, list = 0;
        uint16_t n = 0;
        if (!rd(s.obj + 0x18 + i * 8, part) || !rd(part + 0x6C, n)) return;
        if (n && rd(part + 0x28, list)) f(part, list, n, bone);
        bone += n;
    }
}
bool boneName(uintptr_t rec, char* out, size_t n) {
    uintptr_t name = 0;
    memset(out, 0, n);
    if (!rd(rec + 0x30, name)) return false;
    if (n > 1 && peek(name, out, n - 1)) {  // (0.54.1) all at once: letter by letter was most of what binding a body cost
        out[n - 1] = 0;
        const size_t l = strlen(out);
        memset(out + l, 0, n - l);
        return true;
    }
    memset(out, 0, n);  // the end of a page: letter by letter
    for (size_t i = 0; i + 1 < n; ++i)
        if (!peek(name + i, out + i, 1)) return false;
        else if (!out[i]) return true;
    return true;
}
// (0.63.2) A worn piece's record by its category: the item, its 12-byte key (the item at +0, 0xFF at +11, as Kerosene's metaped.cpp checks it)
// and the record's first 0x2C bytes. The same lookup as wornBy; entry +8 holds the record.
bool pieceIn(uintptr_t ped, uint32_t cat, uint32_t* item, uint8_t* key, uint8_t* raw) {
    uint32_t ecs = 0, stride = 0, n = 0;
    uintptr_t table = 0, pool = 0, arr = 0, size = 0;
    uint16_t ix = 0xFFFF;
    if (!rd(ped + kEcsOff, ecs) || (ecs & 0x3E0000) != 0x60000 || !rd(g_base + 0x0ABBEECC, stride) || !rd(g_base + 0x0ABBEED8, table) ||
        !rd(g_base + 0x0ABBEEE8, pool) || !rd(table + 2 * uint64_t((ecs & 0x1FFFF) * stride + 7), ix) || ix == 0xFFFF || !rd(pool + 0x70, arr) ||
        !rd(pool + 0x78, size))
        return false;
    const uintptr_t meta = arr + ix * size;
    if (!rd(meta + 0x160, n) || n > 256) return false;
    for (uint32_t i = 0; i < n; ++i) {
        uintptr_t block = 0, def = 0, rec = 0;
        WornItem w{};
        if (!rd(meta + 0x168 + i / 3 * 8, block) || !rd(block + i % 3 * 0x28, def) || !rd(def + 0x50, w)) break;
        if (w.cat != cat) continue;
        *item = w.item;
        memset(raw, 0, 0x2C), memset(key, 0, 12);
        if (!rd(block + i % 3 * 0x28 + 8, rec) || !peek(rec, raw, 0x2C)) return true;
        for (int o = 0; o <= 0x20; o += 4) {
            uint32_t it = 0;
            memcpy(&it, raw + o, 4);
            if (it == w.item && raw[o + 11] == 0xFF) { memcpy(key, raw + o, 12); break; }
        }
        return true;
    }
    return false;
}
std::string hexOf(const uint8_t* p, int n) { std::string s; char b[4]; for (int i = 0; i < n; ++i) snprintf(b, sizeof b, "%02X", p[i]), s += b; return s; }
constexpr uint32_t kPieceCat = 0x0458B227u;  // the body piece that differs in the shower (List What Is Drawn shows its record)
bool restOf(const Skel& s, int bone, float* out, int deep);
int bobOf(const char* name, float& share);
void listDrawn(const Skel& s, uintptr_t ped, const OwnShape* k = nullptr) {
    {   // (0.73.7) every garment part's bones, where each rests (metres from the pelvis: x left, y back, z up) and which spring holds it,
        // into drawn.txt: the log drops lines when it is busy
        std::ofstream f(wpath(g_dir + "drawn.txt"), std::ios::trunc);
        if (f) {
            f << "# Living Large: Tools > List What Is Drawn. Each garment part, then its bones: name, x (left), y (back), z (up) at rest in metres from the pelvis, spring (2/3 butt, 4/5 thighs, -1 none)\n";
            f << "# (0.73.8) follow: Butt Follow's strength for that garment (100 %: as far out as the skin, and 4 mm), times how much of it at this place, then the skin's points it goes by (ring r, column c: weight)\n";
            eachPart(s, [&](uintptr_t part, uintptr_t list, uint16_t n, uint32_t first) {
                char b0[40];
                if (!boneName(list, b0, sizeof b0) || !garmentName(b0)) return;
                f << "part " << modelName(part) << " (" << n << " bones from " << first << ")\n";
                for (uint16_t j = 0; j < n; ++j) {
                    char nm[64];
                    if (!boneName(list + size_t(j) * 0x50, nm, sizeof nm)) continue;
                    float o[7] = {}, share = 0;
                    const bool at = restOf(s, int(first + j), o, 0);
                    char line[160];
                    snprintf(line, sizeof line, "  %-28s %+.3f %+.3f %+.3f  spring %d%s", nm, at ? o[4] : 0.f, at ? o[5] : 0.f, at ? o[6] : 0.f, bobOf(nm, share), at ? "" : "  (no place)");
                    f << line;
                    for (int x = 0; k && x < k->nx; ++x)
                        if (const Shp& e = k->x[x]; e.bone == int(first + j) && e.bt > 0 && e.nf) {
                            snprintf(line, sizeof line, "  follow %.0f %% x %.2f (", e.bt * 100.f, e.bf);
                            f << line;
                            for (int q = 0; q < e.nf; ++q) snprintf(line, sizeof line, "%sr%d c%d: %.2f", q ? ", " : "", e.fr[q], e.fc[q], e.fw[q]), f << line;
                            f << ")";
                        }
                    f << "\n";
                }
            });
            logf("drawn: the garments' bones written to drawn.txt");
        }
    }
    int i = 0;
    eachPart(s, [&](uintptr_t part, uintptr_t list, uint16_t n, uint32_t first) {
        char b[40];
        if (!boneName(list, b, sizeof b)) strcpy(b, "?");
        const std::string m = modelName(part);
        logf("drawn: part %d: %s, %u bones from %u, first %s", i++, m.empty() ? "(no name)" : m.c_str(), unsigned(n), first, b);
        if (i == 1) {  // (0.67.0) the body's own part: every bone's name, twelve to a line
            std::string line;
            for (uint16_t j = 0; j < n; ++j) {
                char nm[64];
                if (!boneName(list + size_t(j) * 0x50, nm, sizeof nm)) strcpy(nm, "?");
                line += (line.empty() ? "" : " ") + std::string(nm);
                if (j % 12 == 11 || j + 1 == n) logf("drawn: bones %u-%u: %s", unsigned(first + j - j % 12), unsigned(first + j), line.c_str()), line.clear();
            }
        }
    });
    for (const WornItem& w : wornBy(ped)) {
        uint32_t item = 0;
        uint8_t key[12], raw[0x2C];
        const bool body = w.cat == 0x3817131Du || w.cat == 0x44925BFDu || w.cat == kPieceCat || w.cat == 0x9D283797u;
        if (body && pieceIn(ped, w.cat, &item, key, raw)) logf("drawn: worn item %08X, category %s (%08X), record %s", w.item, catName(w.cat), w.cat, hexOf(raw, 0x2C).c_str());
        else logf("drawn: worn item %08X, category %s (%08X)", w.item, catName(w.cat), w.cat);
    }
}
// (0.73.36) Room in Clothes > Keep Its Skin Mask: the garment models she has on, each by the game's name64 of its name (what a worn
// piece holds as its drawable) and its garment, for the skin mask test
std::vector<std::pair<uintptr_t, std::string>> bareOf(uintptr_t ped, const std::vector<uintptr_t>& holders);  // (0.73.60, below)
std::vector<std::pair<uint64_t, std::string>> garmentModels(uintptr_t ped) {
    std::vector<std::pair<uint64_t, std::string>> out;
    Skel s;
    if (!openSkel(ped, s)) return out;
    std::vector<uintptr_t> holders;
    eachPart(s, [&](uintptr_t part, uintptr_t list, uint16_t, uint32_t) {
        char a[32];
        if (!boneName(list, a, sizeof a) || !garmentName(a)) return;
        uintptr_t holder = 0;
        const std::string m = modelName(part, &holder);
        if (holder && std::find(holders.begin(), holders.end(), holder) == holders.end()) holders.push_back(holder);
        if (m.empty()) return;
        const uint64_t h = skinmask::name64(m);
        for (const auto& o : out) if (o.first == h) return;
        out.emplace_back(h, garmentOf(m));
    });
    // (0.73.60) and those with no part of their own (the romper). Its worn piece names the whole model ("_full"); under a jacket the game draws
    // its cull model ("_cull_00") instead: both are taken.
    for (const auto& b : bareOf(ped, holders)) {
        std::vector<std::string> names{b.second};
        if (const size_t c = b.second.rfind("_cull_"); c != std::string::npos) names.push_back(b.second.substr(0, c) + "_full");
        for (const std::string& m : names) {
            const uint64_t h = skinmask::name64(m);
            bool had = false;
            for (const auto& o : out) had = had || o.first == h;
            if (!had) out.emplace_back(h, garmentOf(m));
        }
    }
    return out;
}
// (0.73.38) what Room in Clothes' For lists as Jacket
bool jacketKind(const std::string& name) {
    const std::string k = kindOf(name);
    if (starts(k, "jacketrobe")) return false;
    for (const char* p : {"jacket", "coat", "blazer", "cardigan", "parka", "bomber", "windbreaker", "hoodiezip", "anorak", "overcoat", "trenchcoat"})
        if (starts(k, p)) return true;
    return false;
}
// (0.73.85) a vest worn over the top: body armour (armortorso*: swat, military, law, base, motorcross; armorloadout*), a life vest
// (giletlifevest) or a waistcoat (vestnolapel, vestshawlcollar) - kinds read from the game's own garment list. The user: "When the character
// is wearing a bulletproof vest, the sliders dont align correctly. We need a new page for vests in room for clothes". The swat vest owned
// her top layer ("top armortorsoswat_fr1_000 with tshirtcrewneck_fr1_035"), so Top or Dress set the vest and the T-shirt under it took the
// vest's values. Now it is like a jacket: never the top, a For of its own (Vest), its own values on its own parts.
bool vestKind(const std::string& name) {
    const std::string k = kindOf(name);
    for (const char* p : {"armortorso", "armorloadout", "gilet", "vest"})
        if (starts(k, p)) return true;
    return false;
}
// (0.73.47) worn over the top but never the top itself: Room in Clothes' Top or Dress passes them by (the user: "It still detects the gun strap")
bool strapKind(const std::string& name) {
    const std::string k = kindOf(name);
    for (const char* p : {"gunstrap", "bag", "backpack", "holster", "harness", "suspender", "strap", "belt"})  // (0.73.48: strapduffle, belts)
        if (starts(k, p)) return true;
    return false;
}
// (0.73.60) Clothes with no part on her skeleton. The user: "The overall was not detected in the room in clothes page." The compression
// romper (fullbodyromper_fr1_003_compression_ws00; the game's "fullbody" category: rompers, overalls, boiler suits, bodysuits) hangs on her
// body's own bones alone (its model: 91 of her bones and no GM_ bone, read with vicerpf), so the game gives it no part on the skeleton (its
// drawable's +0x18 is 0, read in the running game 2026-12-27), and everything here that goes by the skeleton's parts never saw it: Room in
// Clothes' For ("nothing known is worn there"), Tight Clothes' vertices, Keep Its Skin Mask. What the game draws on each character is in that
// character's look list (1.0.2.1, read in the running game): game+0x0AAF4228 holds 128 of them; a list is 0x28-byte entries, +0 the drawable
// (+0xA8 its name, +0x18 its part or 0), the first unused one 0. Hers held her head, teeth, skin, brows, lashes, hair, nails, the romper's cull
// model (under the zip hoodie), the hoodie, sneakers, bandana, glasses, earrings, bangle, watch, cap and bag strap, the same drawables her
// skeleton's parts belong to. Hers: the list with the most of her skeleton's drawables; with none (nothing on her has a part), the most of her
// worn pieces' models by name64 (another character in the same outfit draws the same drawables, so either does). From it, each drawable with
// no part whose kind is clothing (kCats' kinds, the longest that fits), never an accessory or a strap.
constexpr uintptr_t kLooks = 0x0AAF4228;
constexpr int kLookN = 128, kLookMost = 96;
std::string drawName(uintptr_t d) {
    uintptr_t p = 0;
    char s[112] = {};
    if (d < 0x10000 || !rd(d + 0xA8, p) || p < 0x10000 || !peek(p, s, sizeof s - 1)) return "";
    const char* dot = strstr(s, ".#");
    if (!dot || dot == s) return "";
    for (const char* c = s; c < dot; ++c) if (*c <= 32 || *c >= 127) return "";
    return std::string(static_cast<const char*>(s), dot);
}
uint8_t clothLayers(const std::string& m) {
    if (m.empty() || accessory(m) || strapKind(m)) return 0;
    const std::string k = kindOf(m);
    uint8_t ls = 0;
    size_t best = 0;
    for (const Cat& c : kCats) if (const size_t n = strlen(c.kind); n > best && starts(k, c.kind)) best = n, ls = c.layers;
    return ls;
}
// (0.73.65) Found by her worn pieces, not by which list is hers. 0.73.60 picked one list as hers (the most of her skeleton's drawables), and
// that went wrong twice in play: the game's look lists are all empty at times (seen while paused and after a restart: then nothing was found
// and the romper fell out of Room in Clothes), and at one load it picked another woman's list. What she wears is in her worn pieces (each
// holds the game's name64 of its model's full name, read in the running game), and those are there whether the game draws or not. So every
// list is looked through, and a drawable counts only when its model is one of her worn pieces' (its cull model "_cull_NN" by its "_full"
// name): another character in the same garment draws the same drawable, so it doesn't matter whose list it is in. Each one found is kept
// by name, and stays while it still reads as itself (its name at +0xA8, no part): when the lists are empty, what was found stands.
struct BareSeen { uintptr_t d; uint64_t key; double at; };
std::map<std::string, BareSeen> g_bareSeen;  // by model name (the same name in two lists: the first found stays)
bool bareStill(uintptr_t d, const std::string& m) {
    uintptr_t part = 1;
    return d >= 0x10000 && rd(d + 0x18, part) && !part && drawName(d) == m;
}
uint64_t bareKey(const std::string& m) {
    if (const size_t c = m.rfind("_cull_"); c != std::string::npos) return skinmask::name64(m.substr(0, c) + "_full");
    return skinmask::name64(m);
}
std::vector<std::pair<uintptr_t, std::string>> bareOf(uintptr_t ped, const std::vector<uintptr_t>& /*holders: 0.73.60's way, no longer used*/) {
    std::vector<std::pair<uintptr_t, std::string>> out;
    if (!g_base || !ped) return out;
    std::vector<uint64_t> draws;
    for (const skinmask::Piece& p : skinmask::piecesOf(ped)) if (p.draw) draws.push_back(p.draw);
    auto hers = [&](uint64_t k) { return std::find(draws.begin(), draws.end(), k) != draws.end(); };
    // every list, every drawable with no part of its own whose model is clothing
    int lists = 0, drawn = 0;
    std::vector<std::string> now;  // her models drawn at this moment
    for (int i = 0; i < kLookN; ++i) {
        uintptr_t L = 0;
        if (!rd(g_base + kLooks + size_t(i) * 8, L) || L < 0x10000) continue;
        bool any = false;
        for (int e = 0; e < kLookMost; ++e) {
            uintptr_t d = 0, part = 1;
            if (!rd(L + size_t(e) * 0x28, d) || d < 0x10000) break;
            any = true, ++drawn;
            if (!rd(d + 0x18, part) || part) continue;
            const std::string m = drawName(d);
            if (!clothLayers(m)) continue;
            const uint64_t k = bareKey(m);
            if (!hers(k)) continue;
            auto it = g_bareSeen.find(m);
            if (it == g_bareSeen.end() || !bareStill(it->second.d, m)) g_bareSeen[m] = BareSeen{d, k, g_now};
            else it->second.at = g_now;
            if (std::find(now.begin(), now.end(), m) == now.end()) now.push_back(m);
        }
        lists += any;
    }
    // what is hers: drawn now; with the lists empty, what was found before for her worn pieces
    for (auto it = g_bareSeen.begin(); it != g_bareSeen.end();) {
        if (!bareStill(it->second.d, it->first)) { it = g_bareSeen.erase(it); continue; }
        const bool drawnNow = std::find(now.begin(), now.end(), it->first) != now.end();
        if (hers(it->second.key) && drawnNow) out.emplace_back(it->second.d, it->first);
        ++it;
    }
    if (!lists)  // the last one drawn for each of her pieces (the full model or, under a jacket, its cull model: never both)
        for (const auto& [m, b] : g_bareSeen) {
            if (!hers(b.key)) continue;
            bool newer = false;
            for (const auto& [m2, b2] : g_bareSeen) newer = newer || (b2.key == b.key && b2.at > b.at);
            if (!newer) out.emplace_back(b.d, m);
        }
    if (g_bareSeen.size() > 64) g_bareSeen.clear();
    static std::map<uintptr_t, std::string> said;  // (by character: her double and Jason have their own)
    std::string line;
    for (const auto& o : out) line += (line.empty() ? "" : ", ") + o.second;
    if (said.size() > 16) said.clear();
    if (auto it = said.find(ped); it == said.end() || it->second != line) {
        said[ped] = line;
        if (lists) logf("clothes: drawn with no part of their own: %s (by %d worn pieces' models, in %d of the game's look lists, %d drawn)", line.empty() ? "none" : line.c_str(),
                        int(draws.size()), lists, drawn);
        else logf("clothes: drawn with no part of their own: %s (the game's look lists are empty now: as found before)", line.empty() ? "none" : line.c_str());
    }
    return out;
}
Dressed dressedAs(const Skel& s, const std::vector<WornItem>& worn, uintptr_t ped = 0) {
    Dressed d;
    std::vector<uintptr_t> holders;  // (0.73.60) her skeleton's drawables: which look list is hers (bareOf)
    bool main[LAYERS] = {}, mainTop = false;
    std::string under;  // (0.73.49) a top worn under a jacket
    eachPart(s, [&](uintptr_t part, uintptr_t list, uint16_t n, uint32_t) {
        char a[32], z[32];
        if (!boneName(list, a, sizeof a)) return;
        // (0.73.49) Under a jacket the game doesn't draw a top's own model but its "cull" one (tshirtcrewneck_fr1_035_slim_cc_un_short_cull_00), on the
        // GM_CULL bones; the jacket brings the torso, elbow and forearm sets, so the top has no other part on the skeleton. Read in the running game:
        // that model hangs mostly on the skin's bones (of its bones: all 13 on the lowest level, 70 of 92 and 83 of 95 on the others). Left out here, the top under a jacket had no values of
        // its own and Top or Dress had nothing to show (the user, with the denim jacket over the crew-neck T-shirt). Its garment's own values now,
        // and Top or Dress when the skeleton has no other top; never a layer's owner (it is the top under the jacket), whatever Jackets Hide What Is Under says.
        if (shellName(a)) {
            uintptr_t holder = 0;
            const std::string m = modelName(part, &holder);
            if (holder && std::find(holders.begin(), holders.end(), holder) == holders.end()) holders.push_back(holder);
            if (!m.empty() && !jacketKind(m) && !vestKind(m) && !strapKind(m) && !accessory(m)) {
                const std::string g = garmentOf(m);
                if (std::find(d.worn.begin(), d.worn.end(), g) == d.worn.end()) d.worn.push_back(g);
                if (under.empty()) under = m;
            }
            return;
        }
        if (!garmentName(a) || _strnicmp(a, "gm_srfl", 7) == 0) return;
        uintptr_t holder = 0;
        const std::string m = modelName(part, &holder);  // (0.73.47: read once, for all three below)
        if (holder && std::find(holders.begin(), holders.end(), holder) == holders.end()) holders.push_back(holder);
        if (!m.empty()) {  // (0.73.38) each garment part's own garment, and the jacket
            const std::string g = garmentOf(m);
            if (std::find(d.worn.begin(), d.worn.end(), g) == d.worn.end()) d.worn.push_back(g);
            if (d.jacket.empty() && jacketKind(m)) d.jacket = m;
            if (d.vest.empty() && vestKind(m)) d.vest = m;  // (0.73.85)
        }
        const int l = layerOf(a);
        boneName(list + size_t(n - 1) * 0x50, z, sizeof z);
        const bool torso = l == BRA || strstr(z, "_C_Spine") != nullptr;  // the layer's main part names the garment
        d.has[l] = true;
        if ((d.owner[l].empty() || (torso && !main[l])) && !m.empty()) d.owner[l] = m, main[l] = torso;
        // (0.73.47) Room in Clothes' Top or Dress: the top's garment, never the jacket (it has For: Jacket) nor a gun strap, a bag or the like
        if (l == TOP && !m.empty() && !jacketKind(m) && !vestKind(m) && !strapKind(m) && !accessory(m) && (d.top.empty() || (torso && !mainTop))) d.top = m, mainTop = torso;
    });
    if (d.top.empty()) d.top = under;  // (0.73.49) the top under the jacket
    // (0.73.60) a garment with no part of its own fills its layers where nothing else does (the romper: the top under a jacket and the bottoms)
    d.bare = bareOf(ped, holders);
    for (const auto& b : d.bare) {
        const std::string g = garmentOf(b.second);
        if (std::find(d.worn.begin(), d.worn.end(), g) == d.worn.end()) d.worn.push_back(g);
        const uint8_t ls = clothLayers(b.second);
        for (int l = 0; l < LAYERS; ++l)
            if ((ls & bitOf(Layer(l))) && d.owner[l].empty()) d.owner[l] = b.second, d.has[l] = true;
        if ((ls & bitOf(TOP)) && d.top.empty()) d.top = b.second;
    }
    for (int l = 0; l < LAYERS; ++l) {
        if (!d.has[l]) continue;
        d.fit[l] = d.owner[l].empty() ? Fit{0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f} : fitOf(d.owner[l]);
        // the owner's item: the one whose category its name starts with
        const std::string kind = d.owner[l].empty() ? "" : kindOf(d.owner[l]);
        std::vector<uint32_t> match, rest;
        for (const WornItem& w : worn)
            for (const Cat& c : kCats) {
                if (!(c.layers & bitOf(Layer(l))) || !isCat(w.cat, c)) continue;
                if (!kind.empty() && starts(kind, c.kind)) { match.push_back(w.item); rest.erase(std::remove(rest.begin(), rest.end(), w.item), rest.end()); break; }
                if (std::find(rest.begin(), rest.end(), w.item) == rest.end()) rest.push_back(w.item);
            }
        if (match.size() == 1) {
            auto& known = g_items[match[0]];
            if (known != d.owner[l]) known = d.owner[l], g_fitsDirty = true;
        } else {
            rest.insert(rest.end(), match.begin(), match.end());
        }
        std::string real;  // (0.73.29) the first real garment worn with an accessory that owns the layer
        for (uint32_t item : rest) {
            auto it = g_items.find(item);
            if (it == g_items.end() || garmentOf(it->second) == garmentOf(d.owner[l])) continue;
            // (0.73.76) a gun strap, a bag or a belt too (strapKind): the user, "the chest sliders for the dress I am wearing do not work at all".
            // With the gun strap on, the strap owned the top layer ("top gunstrapswoven_fr1_000 with dresssun_fr1_005"), so the layer's values were
            // the strap's (none: the general ones) and the dress's chest bones took those. Since 0.73.47 Room in Clothes' Top or Dress passes the
            // strap by and shows the dress, so the dress's own values were set and never reached it
            // (0.73.85) and a vest: the shirt under the swat vest owns the top layer, the vest is worn with it
            const bool notReal = accessory(d.owner[l]) || strapKind(d.owner[l]) || vestKind(d.owner[l]);
            if (real.empty() && notReal && !accessory(it->second) && !strapKind(it->second) && !vestKind(it->second)) real = it->second;
            const Fit f = fitOf(it->second);
            d.fit[l].size = std::max(d.fit[l].size, f.size), d.fit[l].belly = std::max(d.fit[l].belly, f.belly);
            d.fit[l].under = std::max(d.fit[l].under, f.under), d.fit[l].chest = std::max(d.fit[l].chest, f.chest);
            d.fit[l].butt = std::max(d.fit[l].butt, f.butt), d.fit[l].hips = std::max(d.fit[l].hips, f.hips);
            d.fit[l].love = std::max(d.fit[l].love, f.love), d.fit[l].arms = std::max(d.fit[l].arms, f.arms), d.fit[l].behind = std::max(d.fit[l].behind, f.behind);
            d.others[l] += (d.others[l].empty() ? "" : ", ") + garmentOf(it->second);
        }
        if (!real.empty()) {  // (0.73.29) the real garment owns the layer, the accessory is worn with it
            const std::string was = garmentOf(d.owner[l]), g = garmentOf(real);
            std::string o;
            for (size_t a = 0; a < d.others[l].size();) {
                size_t e = d.others[l].find(", ", a);
                if (e == std::string::npos) e = d.others[l].size();
                const std::string x = d.others[l].substr(a, e - a);
                o += (o.empty() ? "" : ", ") + (x == g ? was : x);
                a = e + 2;
            }
            d.owner[l] = real, d.others[l] = o;
        }
        d.in[BELLY] = std::max(d.in[BELLY], d.fit[l].under), d.in[CHEST] = std::max(d.in[CHEST], d.fit[l].chest), d.in[BUTT] = std::max(d.in[BUTT], d.fit[l].butt);
        d.love = std::max(d.love, d.fit[l].love), d.in[ARMS] = std::max(d.in[ARMS], l == TOP ? d.fit[l].arms : 0.f);
    }
    return d;
}
// The belly's, breasts' and butt's skin bones, added to k to go in by d.in.
void addSkin(const Skel& s, const Dressed& d, SkelSet& k) {
    for (const SkinBone& b : kSkin) {
        const float in = d.in[b.zone] * b.share * 0.01f;
        if (in <= 0) continue;
        const int bone = boneIndex(s.obj, b.name);
        if (bone < 0 || k.n >= kEnts) continue;
        eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) {
            float r[12];
            if (bone < int(first) || bone >= int(first + n) || !peek(list + size_t(bone - first) * 0x50, r, sizeof r)) return;
            if (!std::isfinite(r[4] + r[5] + r[6] + r[8] + r[9] + r[10])) return;
            Ent& e = k.e[k.n++];
            e = Ent{};
            e.bone = bone, e.grow = -in, e.skin = true;
            if (b.zone == ARMS) e.most = 0.35f;  // the arms are fat by their bones' scale more than their place
            memcpy(e.t0, r + 4, 12), memcpy(e.s0, r + 8, 12);
        });
    }
}
// The skeleton's garment bones with their rest places and shares, added to k.
void addGarments(const Skel& s, const Dressed& d, SkelSet& k) {
    static const std::set<uint32_t> known = [] {
        std::set<uint32_t> h;
        for (const char* n : kKnownBones) h.insert(joaat(n));
        return h;
    }();
    eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) {
        for (uint32_t j = 0; j < n && first + j < s.count && k.n < kEnts; ++j) {
            float r[20];
            if (!peek(list + size_t(j) * 0x50, r, sizeof r)) break;
            uint32_t hash = 0;
            char text[32];
            memcpy(&hash, r + 7, 4);
            const bool named = boneName(list + size_t(j) * 0x50, text, sizeof text) && garmentName(text);
            if (!named && !known.count(hash)) {
                if (j == 0) break;  // not a garment's part
                continue;
            }
            const Fit& f = d.fit[named ? layerOf(text) : TOP];
            const float grow = (std::max(0.f, f.size) + (named ? std::max(0.f, f.belly) * bellyShare(text) -
                                                                      std::max(0.f, f.hips) * hipShare(text) : 0.f)) * 0.01f;
            if (grow == 0) continue;
            if (!std::isfinite(r[4] + r[5] + r[6] + r[8] + r[9] + r[10])) continue;
            Ent& e = k.e[k.n++];
            e = Ent{};
            e.grow = grow, e.bone = int(first + j);
            memcpy(e.t0, r + 4, 12), memcpy(e.s0, r + 8, 12);
        }
    });
}

// The shoulders' bones that don't hang on the upper arm but on the clavicle or the spine: the body's own (skin, and the
// many sleeveless, cap-sleeve and tight tops hung on it) and the clothes'. Left where they are, the arms go out and the
// shoulders don't. Each follows by its share, fitted on the meshes of both characters so that the offset fades in from the
// neck to the arm.
struct Follow { const char* name; float share; };
const Follow kBodyFollow[] = {{"BM_L_DeltoidMid", 1.f}, {"BM_L_DeltoidFront", 1.f}, {"BM_L_DeltoidBack", 1.f}, {"BM_L_Scapula", 1.f}, {"BM_L_Trapezius", 0.35f},
                              {"BM_L_Pectoralis", 0.5f}, {"BM_L_PectoralisLo", 0.5f}, {"BM_R_DeltoidMid", 1.f}, {"BM_R_DeltoidFront", 1.f},
                              {"BM_R_DeltoidBack", 1.f}, {"BM_R_Scapula", 1.f}, {"BM_R_Trapezius", 0.35f}, {"BM_R_Pectoralis", 0.5f}, {"BM_R_PectoralisLo", 0.5f}};
// "GM_U01_L_Delt_O" -> its share and side ('L', 'R'); 0: it doesn't.
float garmentFollow(const char* s, char* side) {
    const char* p = strlen(s) > 9 ? strchr(s + 3, '_') : nullptr;  // after the layer
    if (!p || (p[1] != 'L' && p[1] != 'R') || p[2] != '_') return 0;
    *side = p[1];
    static const Follow k[] = {{"Delt_O", 0.9f}, {"Delt_F", 0.9f}, {"Delt_B", 1.f}, {"Armpit", 1.f}, {"Trap", 0.3f}};
    for (const Follow& f : k)
        if (_stricmp(p + 3, f.name) == 0) return f.share;
    return 0;
}
int parentOf(const Skel& s, int bone) {  // Kerosene's reading
    uint32_t n0 = 0;
    uintptr_t a = 0, list = 0;
    int16_t p = -1;
    if (bone < 0 || !rd(s.obj + 0x1D0, n0)) return -1;
    if (bone < int(n0)) return rd(s.obj + 0x18, a) && rd(a + 0x40, list) && rd(list + size_t(bone) * 2, p) ? p : -1;
    return rd(s.obj + 0x198, list) && rd(list + size_t(bone - n0) * 2, p) ? p : -1;
}
void addShoulders(const Skel& s, SkelSet& k) {
    const int clav[2] = {boneIndex(s.obj, "skel_l_clavicle"), boneIndex(s.obj, "skel_r_clavicle")};
    auto follow = [&](int bone, uintptr_t rec, float share, char side) {
        float r[12];
        const int parent = parentOf(s, bone), c = clav[side == 'R'];
        if (bone < 0 || parent < 0 || c < 0 || !peek(rec, r, sizeof r) || !std::isfinite(r[4] + r[5] + r[6] + r[8] + r[9] + r[10])) return;
        int at = 0;
        while (at < k.n && (k.e[at].bone != bone || k.e[at].arm)) ++at;  // one entry a bone: it may have a size already
        if (at == k.n) {
            if (k.n >= kEnts) return;
            Ent& e = k.e[k.n++];
            e = Ent{};
            e.bone = bone, e.skin = true;
            memcpy(e.t0, r + 4, 12), memcpy(e.s0, r + 8, 12);
        }
        k.e[at].follow = share, k.e[at].parent = parent, k.e[at].clav = c;
    };
    int body[sizeof kBodyFollow / sizeof kBodyFollow[0]];
    for (size_t i = 0; i < sizeof body / sizeof body[0]; ++i) body[i] = boneIndex(s.obj, kBodyFollow[i].name);
    eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) {
        for (size_t i = 0; i < sizeof body / sizeof body[0]; ++i)
            if (body[i] >= int(first) && body[i] < int(first + n)) follow(body[i], list + size_t(body[i] - first) * 0x50, kBodyFollow[i].share, kBodyFollow[i].name[3]);
        char text[32];
        if (!boneName(list, text, sizeof text) || !garmentName(text)) return;
        for (uint32_t j = 0; j < n; ++j) {
            char side = 0;
            const float share = boneName(list + size_t(j) * 0x50, text, sizeof text) && garmentName(text) ? garmentFollow(text, &side) : 0.f;
            if (share > 0) follow(int(first + j), list + size_t(j) * 0x50, share, side);
        }
    });
}

// ---- the belly's bones -----------------------------------------------------------------------------------------------
// The skin's (BM_Stomach_L/R_low hang on BM_Stomach_low and go along) and the clothes' front. The clothes' shares follow how far the
// game moves the same bones when he breathes (Spine1 and 0 all of it in front, about 0.7 beside, little at the sides); lower
// down more than that, since a belly hangs there, and the skin below a top or a waistband mustn't come through.
bool g_bellyOn = true;   // the menu's
bool g_hipsOn = true;    // the menu's: arms off the hips
Swing g_swings[kSkels];  // kept by skeleton while bound; only the tick gives them out
struct WobBone { const char* name; float share, mix; };
const WobBone kWobSkin[] = {{"BM_Stomach", 0.9f, 0.2f}, {"BM_Stomach_low", 1.f, 1.f}, {"BM_StomachUpper", 0.4f, 0.f}, {"BM_pelvisFront", 0.35f, 1.f},
                            {"BM_L_Spine1", 0.3f, 0.2f}, {"BM_R_Spine1", 0.3f, 0.2f}, {"BM_L_Spine0", 0.4f, 0.7f}, {"BM_R_Spine0", 0.4f, 0.7f}};
bool wobShare(const char* s, float& share, float& mix, float& lag) {  // a garment's bone, GM_<layer>_C_<where>_<side>
    if (!garmentName(s)) return false;
    const char* p = strstr(s, "_C_");
    const char* side = p ? strrchr(p + 3, '_') : nullptr;
    if (!side) return false;
    p += 3;
    static const struct { const char* where; float front, beside, flank, mix, was[3]; } k[] = {
        // (0.71.7) from the waist down as far as the skin below: a high waistband lies over the belly's lowest part, which swings most (the skin
        // there takes all of it; the waistband took 0.7 in front and 0.5 beside, and the belly came through it at a 10 cm swing)
        // (0.71.8) but only as it swings out, into them; swinging back in they take what they did before (was), so it shows against them again
        {"Spine3", 0.35f, 0.3f, 0.f, 0.f, {0.35f, 0.3f, 0.f}}, {"Spine1", 0.9f, 0.7f, 0.15f, 0.2f, {0.9f, 0.7f, 0.15f}}, {"Spine0", 1.05f, 1.f, 0.4f, 0.7f, {1.f, 0.8f, 0.25f}},
        {"Pelvis", 1.05f, 0.95f, 0.3f, 1.f, {0.7f, 0.5f, 0.1f}}, {"Thigh01", 0.45f, 0.15f, 0.f, 1.f, {0.25f, 0.f, 0.f}}};
    for (auto& b : k)
        if (size_t(side - p) == strlen(b.where) && !_strnicmp(p, b.where, strlen(b.where))) {
            const int at = !_stricmp(side, "_CF") ? 0 : !_stricmp(side, "_LF") || !_stricmp(side, "_RF") ? 1 : !_stricmp(side, "_L") || !_stricmp(side, "_R") ? 2 : -1;
            share = at == 0 ? b.front : at == 1 ? b.beside : at == 2 ? b.flank : 0.f;
            lag = at >= 0 && share > 0 ? b.was[at] / share : 1.f;
            mix = b.mix;
            return share > 0;
        }
    return false;
}
Swing* swingOf(uintptr_t skel, const std::vector<uintptr_t>& bound, uintptr_t before = 0) {
    Swing* free = nullptr;
    for (Swing& w : g_swings) {
        if (w.skel == skel) return &w;
        if (!free && std::find(bound.begin(), bound.end(), w.skel) == bound.end()) free = &w;
    }
    if (free) {
        *free = Swing{};
        for (const Swing& w : g_swings) if (before && &w != free && w.skel == before) { *free = w; break; }  // the same ped, its skeleton made anew: the body goes on moving
        free->skel = skel;
    }
    return free;
}
Life* lifeOf(uintptr_t skel, uintptr_t ped, const std::vector<uintptr_t>& bound) {
    Life *free = nullptr, *main = nullptr;
    for (Life& w : g_lives) {
        if (w.skel && w.skel == skel) { w.ped = ped; return &w; }
        if (w.skel && w.ped == g_main.ped) main = &w;
        if (!free && (!w.skel || std::find(bound.begin(), bound.end(), w.skel) == bound.end())) free = &w;
    }
    if (!free) return nullptr;
    OwnLock lk;  // (no copy is being worked on with it)
    const Alive a = main ? main->alive : Alive{};
    const Steady s = main ? main->steady : Steady{};
    free->share.anew(), free->worn[0].anew(), free->worn[1].anew();
    free->arm[0] = free->arm[1] = Life::Arm{};
    free->alive = a, free->steady = s, free->rock = Steady{}, free->seat = Seat{}, free->press = Press{}, free->seatEpoch = -1, free->leg = Life::Leg{}, free->keep = LeanKeep{}, free->gap = 0, free->gapAt = -1, free->jumpAt = 0, free->waddle.store(0.f);
    free->skel = skel, free->ped = ped;
    return free;
}
// A bone's place at rest in the whole skeleton's space: rotation (x, y, z, w), then place.
// (0.73.79) Kept for the update (g_restEpoch): each call walked every part of the skeleton once for the bone and once more for each
// bone above it, and binding asks for hundreds (the user: "refine anything that could create a hitch"; "span and front" took up to
// 87 ms a bind as clothes changed, bound 12 times while it settled).
uint64_t g_restEpoch = 1;
bool restOf(const Skel& s, int bone, float* out, int deep = 0) {
    struct Memo { uintptr_t obj = 0; uint64_t epoch = 0; std::vector<std::array<float, 8>> v; std::vector<std::array<uintptr_t, 3>> parts; };
    thread_local Memo m;
    if (m.obj != s.obj || m.epoch != g_restEpoch) {
        m.obj = s.obj, m.epoch = g_restEpoch, m.v.clear(), m.parts.clear();
        eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) { m.parts.push_back({uintptr_t(first), uintptr_t(n), list}); });
    }
    if (bone < 0 || deep > 24) return false;
    if (size_t(bone) < m.v.size() && m.v[size_t(bone)][7] != 0) {
        if (m.v[size_t(bone)][7] < 0) return false;
        memcpy(out, m.v[size_t(bone)].data(), 28);
        return true;
    }
    auto keep = [&](bool ok) {
        if (bone < 8192) {
            if (m.v.size() <= size_t(bone)) m.v.resize(size_t(bone) + 1, std::array<float, 8>{});
            if (ok) memcpy(m.v[size_t(bone)].data(), out, 28);
            m.v[size_t(bone)][7] = ok ? 1.f : -1.f;
        }
        return ok;
    };
    uintptr_t rec = 0;
    for (const auto& p : m.parts) if (bone >= int(p[0]) && bone < int(p[0] + p[1])) rec = p[2] + size_t(bone - int(p[0])) * 0x50;  // (the last that has it, as before)
    float l[12];
    if (!rec || !peek(rec, l, sizeof l)) return keep(false);
    for (int i = 0; i < 7; ++i) if (!std::isfinite(l[i])) return keep(false);
    const int up = parentOf(s, bone);
    if (up < 0 || up == bone) { memcpy(out, l, 28); return keep(true); }
    float p[7];
    if (!restOf(s, up, p, deep + 1)) return false;  // (not kept: too deep from here may be fine from elsewhere)
    out[0] = p[3] * l[0] + p[0] * l[3] + p[1] * l[2] - p[2] * l[1], out[1] = p[3] * l[1] - p[0] * l[2] + p[1] * l[3] + p[2] * l[0];
    out[2] = p[3] * l[2] + p[0] * l[1] - p[1] * l[0] + p[2] * l[3], out[3] = p[3] * l[3] - p[0] * l[0] - p[1] * l[1] - p[2] * l[2];
    rotate(p, l + 4, out + 4);
    for (int a = 0; a < 3; ++a) out[4 + a] += p[4 + a];
    return keep(true);
}
// The surface the arms are kept off: the skin, by the body's own bones, so it takes every shape along and no clothes matter.
void addHips(const Skel& s, SkelSet& k, float gap, int who) {
    k.gap = gap == kNoGap ? kNoGap : gap * 0.01f;
    if (gap == kNoGap) return;
    static const char* const kArm[2][4] = {{"skel_l_upperarm", "skel_l_forearm", "skel_l_hand", "skel_l_clavicle"}, {"skel_r_upperarm", "skel_r_forearm", "skel_r_hand", "skel_r_clavicle"}};
    k.ring = kRing[who];
    bool used[kRingBones] = {};
    for (int r = 0; r < kRings; ++r) for (int i = 0; i < kRingPoints; ++i) for (const auto& b : k.ring[r][i].by) if (b.share) used[b.bone] = true;
    for (int i = 0; i < 2; ++i) {
        SkelSet::Side& h = k.hips[i];
        h = {};
        for (int a = 0; a < 4; ++a) h.arm[a] = boneIndex(s.obj, kArm[i][a]);
        float rest[kRingBones][7];
        h.ok = true;
        for (int b = 0; b < kRingBones; ++b) {
            h.by[b] = -1;
            if (!used[b]) continue;
            std::string name = kRingBone[b];
            if (const size_t at = name.find("_l_"); i && at != std::string::npos) name[at + 1] = 'r';
            h.by[b] = boneIndex(s.obj, name.c_str());
            if (h.by[b] < 0 || !restOf(s, h.by[b], rest[b])) { h.ok = false; break; }
        }
        if (!h.ok) continue;
        for (int r = 0; r < kRings; ++r)
            for (int p = 0; p < kRingPoints; ++p)
                for (int b = 0; b < kRingShares; ++b) {
                    const RingPoint& q = k.ring[r][p];
                    if (!q.by[b].share) continue;
                    const float* o = rest[q.by[b].bone];
                    const float d[3] = {(i ? -0.001f : 0.001f) * q.at[0] - o[4], 0.001f * q.at[1] - o[5], 0.001f * q.at[2] - o[6]}, back[4] = {-o[0], -o[1], -o[2], o[3]};
                    rotate(back, d, h.at[r][p][b]);
                }
    }
    if (!k.hips[0].ok || !k.hips[1].ok) { static bool said = false; if (!said) said = true, logf("arms off the hips: %s's skeleton has not all the bones for it", whoName(who)); }
}
bool g_halfBuilt = false;  // a skeleton just bound lacked bones it should have
// The mod's own shape (0.34.0): the skin's bones, and the clothes over them, which go as far as the skin below.
// How far a top's bones go with the breast under them (above it, at it, below), and how much of the skin's size clothes take (hips, chest). Those
// above and below also carry the neckline and the waist of it: gone all the way (0.34.5), the whole top stood off the body.
constexpr float kTopBy[3] = {0.5f, 1.4f, 0.55f}, kClothSize[2] = {0.5f, 0.5f};
std::atomic<float> g_underTop{1.f};  // the menu's: how much of the mod's own chest shape shows under a top or dress
void addShape(const Skel& s, SkelSet& k, const shape::Vals& asked, int who, Swing* swing, const room::Each& more = room::Each{}, const RoomsBy& by = RoomsBy{}) {
    // A top has a handful of bones for the whole chest: it can't cover the largest shapes and lie flat at the neck as well. So the chest goes in
    // a little while one is worn, as under the mod's other clothes.
    shape::Vals v = asked;
    bool top = false;
    eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t) {
        char t[32];
        for (uint32_t j = 0; j < n && !top; ++j) {
            if (!boneName(list + size_t(j) * 0x50, t, sizeof t) || !garmentName(t)) break;
            top = _stricmp(t, "GM_U01_C_Spine4_LF") == 0;
        }
    });
    if (top) for (int i = shape::C_SIZE; i < shape::EXS; ++i) v[i] *= g_underTop.load(std::memory_order_relaxed);
    // worked out once for the same bones and sizes: it is bound again every few seconds, and this takes a while
    struct Known { uintptr_t obj = 0; uint64_t sig = 0; uint32_t count = 0; int who = -1; bool swing = false, shell = false; shape::Vals v{}; room::Each more{}; RoomsBy by; OwnShape is; std::array<float, 6> feet{}, cfeet{}; bool longTop = false; };
    std::array<float, 6> feet{};
    if (g_body[who].s.ok) for (int i = 0; i < 6; ++i) feet[i] = std::min(1.f, std::max(-0.5f, g_body[who].s.feet[i]));
    // (0.73.35) Room in Clothes' feet rows, for the shoes alone: the general values (a shoe has no bones of its own, so it is never a garment under
    // For), and only where the room is used at all (beyond the game's own stages: more and by are empty there). Ankle has no shoe bone: none.
    std::array<float, 6> cfeet{};
    if (g_body[who].s.ok && (more != room::Each{} || !by.empty()))
        for (int j = 0; j < 5; ++j)
            if (const int r = room::feetRow(j); r >= 0 && std::isfinite(g_body[who].s.room[size_t(r)])) cfeet[size_t(j)] = std::min(1.f, std::max(-0.5f, g_body[who].s.room[size_t(r)]));
    static Known known[4];
    static int oldest = 0;
    for (const Known& c : known)
        if (c.obj == s.obj && c.sig == s.sig && c.count == s.count && c.who == who && c.swing == (swing != nullptr) && c.shell == g_shell.load(std::memory_order_relaxed) && c.v == v && c.more == more && c.by == by && c.feet == feet && c.cfeet == cfeet && c.is.cover == (g_cover.load(std::memory_order_relaxed) > 0) && c.is.folWanted == cloth::wanted()) { static_cast<OwnShape&>(k) = c.is; if (k.played) g_longTop.store(c.longTop); return; }
    const double from = clockNow();
    k.nx = k.nr = 0, k.nRs = 0, k.nbf = 0, k.folWanted = cloth::wanted(), k.butt = false, k.cover = g_cover.load(std::memory_order_relaxed) > 0, k.round = v[shape::H_ROUND], k.bround = v[shape::BL_ROUND], k.rounder = nullptr, k.brounder = nullptr, k.skin = kRing[who];
    static shape::Rounder rounders[2];
    static shape::BellyRounder brounders[2];
    if (!rounders[who].ok) rounders[who].make(kRing[who]);
    if (!brounders[who].ok) brounders[who].make(kRing[who]);
    auto bwaysOf = [](const char* name, float* brc) { for (int u = 0; u < shape::kBNW; ++u) brc[u] = !strcmp(shape::kBWays[u].bone, name) ? 1.f : 0.f; };
    auto mirrored = [](const char* name) {
        std::string r = name;
        for (size_t i = 0; i + 2 < r.size(); ++i) if (r[i] == '_' && r[i + 2] == '_' && (r[i + 1] == 'l' || r[i + 1] == 'L')) { r[i + 1] = r[i + 1] == 'l' ? 'r' : 'R'; break; }
        return r;
    };
    auto recOf = [&](int bone, float* l) {
        uintptr_t rec = 0;
        eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) { if (bone >= int(first) && bone < int(first) + n) rec = list + size_t(bone - int(first)) * 0x50; });
        return rec && peek(rec, l, 48);
    };
    // a bone with a field of its own, or of the clothes; what it does is given in the space of the skeleton at rest
    struct Part { int bone; shape::Field f; float side, w, at[3], size, ball = 0; };  // of what moves the skin below: the bone, what it does, which side (a left one's field), how much; where the skin lies at rest; how much larger the clothes get
    auto add = [&](int bone, const shape::Field& f, float side, const std::vector<Part>* parts, const float* rc, const float* brc = nullptr) {
        const int up = parentOf(s, bone);
        float p[7], o[7];
        if (bone < 0 || up < 0 || k.nx >= kShps || !restOf(s, up, p) || !restOf(s, bone, o)) return;
        for (int i = 0; i < k.nx; ++i) if (k.x[i].bone == bone) return;
        Shp& e = k.x[k.nx++];
        e = Shp{}, e.bone = bone, e.own = !parts;
        const float back[4] = {-p[0], -p[1], -p[2], p[3]}, T[3] = {f.T[0] * side, f.T[1], f.T[2]};
        memcpy(e.back, back, 16);
        rotate(back, T, e.T);
        const float X[3] = {side == 0 ? 0.f : side, 0, 0}, Y[3] = {0, 1, 0};
        rotate(back, X, e.x), rotate(back, Y, e.y);
        if (rc) memcpy(e.rc, rc, sizeof e.rc), e.round = true;
        if (brc) memcpy(e.brc, brc, sizeof e.brc), e.round = true;
        float S[3] = {f.S[0], f.S[1], f.S[2]}, tilt = f.tilt;
        if (parts)
            for (const Part& q : *parts) {
                const float go[3] = {q.f.T[0] * q.side * q.w, q.f.T[1] * q.w, q.f.T[2] * q.w};
                float l[3];
                rotate(back, go, l);
                for (int a = 0; a < 3; ++a) e.T[a] += l[a];
                if (q.f.S[0] == 0 && q.f.S[1] == 0 && q.f.S[2] == 0 && q.f.tilt == 0 && q.ball <= 0) continue;
                float c[7];
                if (!restOf(s, q.bone, c)) continue;
                Pull* u = nullptr;
                for (int j = 0; j < e.np; ++j) if (e.pull[j].bone == q.bone) u = &e.pull[j];
                if (!u) { if (e.np >= kPulls) continue; u = &e.pull[e.np++], u->bone = q.bone; }
                if (float r[12], b4[7]; q.ball > 0 && recOf(q.bone, r) && restOf(s, parentOf(s, q.bone), b4)) {
                    const float ahead3[3] = {0, -1, 0}, behind3[3] = {0, q.w, 0}, its[4] = {-b4[0], -b4[1], -b4[2], b4[3]};
                    u->ball = q.ball, memcpy(u->rest, r + 4, 12), rotate(its, ahead3, u->out), rotate(back, behind3, l);
                    for (int a = 0; a < 3; ++a) u->in[a] += l[a];
                }
                const float in[4] = {-c[0], -c[1], -c[2], c[3]}, far3[3] = {q.at[0] - c[4], q.at[1] - c[5], q.at[2] - c[6]};
                float own[3];
                rotate(in, far3, own);
                for (int a = 0; a < 3; ++a) {  // along each of the skin bone's own axes
                    float x[3] = {}, g[3], m[3];
                    x[a] = own[a], rotate(c, x, g);
                    if (q.ball > 0) { rotate(back, g, l); for (int b = 0; b < 3; ++b) u->raw[a][b] += l[b] * q.w; }
                    for (int b = 0; b < 3; ++b) m[b] = q.f.S[b] * g[b];
                    m[1] -= q.f.tilt * g[2], m[2] += q.f.tilt * g[1];
                    rotate(back, m, l);
                    for (int b = 0; b < 3; ++b) u->by[a][b] += l[b] * q.w;
                }
                for (int a = 0; a < 3; ++a) S[a] += q.f.S[a] * q.w * q.size;
            }
        for (int a = 0; a < 3; ++a) {
            float u[3] = {}, q[3];
            u[a] = 1, rotate(o, u, q);
            e.ds[a] = q[0] * q[0] * S[0] + q[1] * q[1] * S[1] + q[2] * q[2] * S[2];
            e.larger = e.larger || std::fabs(e.ds[a]) > 1e-4f;
        }
        if (std::fabs(tilt) > 1e-5f) {
            const float ax[3] = {1, 0, 0};
            float l[3];
            rotate(back, ax, l);
            for (int a = 0; a < 3; ++a) e.q[a] = l[a] * std::sin(tilt * 0.5f);
            e.q[3] = std::cos(tilt * 0.5f), e.turned = true;
        }
    };
    // the skin of the hips and the butt
    static const char* const kHip[] = {"mh_l_butt", "bm_pelvisrear", "bm_l_rearspine0", "bm_rearspine1", "mh_l_hipside", "mh_l_hipfront", "mh_l_thigh", "bm_l_thigh", "bm_l_spine0"};
    int ringAt[kRingBones][2];  // left, right
    bool ringMid[kRingBones];
    for (int b = 0; b < kRingBones; ++b) ringMid[b] = strstr(kRingBone[b], "_l_") == nullptr, ringAt[b][0] = boneIndex(s.obj, kRingBone[b]), ringAt[b][1] = ringMid[b] ? ringAt[b][0] : boneIndex(s.obj, mirrored(kRingBone[b]).c_str());
    for (const char* name : kHip) {
        const bool middle = strstr(name, "_l_") == nullptr;
        float rc[shape::kNW] = {}, brc[shape::kBNW];
        for (int u = 0; u < shape::kNW; ++u) rc[u] = !strcmp(shape::kWays[u].bone, name) ? 1.f : 0.f;
        bwaysOf(name, brc);
        const shape::Field f = shape::butt(name, v);
        add(boneIndex(s.obj, name), f, middle ? 0.f : 1.f, nullptr, rc, brc);
        if (!middle) add(boneIndex(s.obj, mirrored(name).c_str()), f, -1.f, nullptr, rc, brc);
    }
    // (0.71.6) the skin of the lower belly: Belly Under, and its part in Belly Under Round
    for (const char* name : {"bm_stomach_low", "bm_stomach_l_low", "bm_stomach", "bm_pelvisfront"}) {
        const bool middle = strstr(name, "_l_") == nullptr;
        float brc[shape::kBNW];
        bwaysOf(name, brc);
        const shape::Field f = shape::belly(name, v);
        add(boneIndex(s.obj, name), f, middle ? 0.f : 1.f, nullptr, nullptr, brc);
        if (!middle) add(boneIndex(s.obj, mirrored(name).c_str()), f, -1.f, nullptr, nullptr, brc);
    }
    // (0.73.8) Butt Follow is asked for a layer (a strength, or a top that follows if it is long)
    bool wantButt = false;
    if (const int tip = room::tipRow(); tip >= 0)
        for (const room::Vals& l : more) wantButt = wantButt || l[size_t(tip)] > 0 || l[size_t(tip)] == room::kLongTop;
    // the bones the hip's skin hangs on, each after its parents, for the rounding
    if ((k.round > 0 || k.bround > 0 || k.cover || wantButt || (k.folWanted && k.played)) && swing) {  // (0.73.18: and for Cloth Follows Belly)
        bool ok = true;
        auto chain = [&](auto& self, int bone, int ring, int deep) -> int {
            for (int i = 0; i < k.nr; ++i) if (k.r[i].bone == bone) { if (ring >= 0) k.r[i].ring = ring; return i; }
            float l[12];
            const int up = parentOf(s, bone);
            if (bone < 0 || deep > 8 || !recOf(bone, l)) { ok = false; return -1; }
            char text[32];
            bool root = up < 0 || deep == 8;
            eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) { if (bone >= int(first) && bone < int(first) + n && boneName(list + size_t(bone - int(first)) * 0x50, text, sizeof text)) root = root || !_strnicmp(text, "skel_", 5); });
            int at = -1;
            if (!root) at = self(self, up, -1, deep + 1);
            if (!ok || k.nr >= kChain) { ok = false; return -1; }
            Rest& r = k.r[k.nr];
            r = Rest{}, r.bone = bone, r.ring = ring, r.up = at;
            memcpy(r.l, l, sizeof l);
            if (root) { float o[7]; if (!restOf(s, bone, o)) { ok = false; return -1; } memcpy(r.l, o, 28); }
            return k.nr++;
        };
        bool used[kRingBones] = {};
        for (int r = 0; r < kRings; ++r) for (int c = 0; c < kRingPoints; ++c) for (const auto& b : k.skin[r][c].by) if (b.share) used[b.bone] = true;
        for (const char* n : {"bm_l_spine0", "bm_l_spine1"}) used[shape::ringBone(n)] = true;
        float rest[kRingBones][7];
        for (int b = 0; b < kRingBones && ok; ++b)
            if (used[b]) { const int bone = boneIndex(s.obj, kRingBone[b]); chain(chain, bone, b, 0); ok = ok && restOf(s, bone, rest[b]); }
        if (ok) {
            static const int kAbove[2] = {shape::ringBone("bm_l_spine0"), shape::ringBone("bm_l_spine1")};
            for (int r = 0; r <= kRings; ++r)
                for (int c = 0; c < kRingPoints; ++c)
                    for (int b = 0; b < (r ? kRingShares : 2); ++b) {
                        const RingPoint& q = k.skin[r ? r - 1 : 0][c];
                        if (r && !q.by[b].share) continue;
                        // (5 cm above the first ring she is about as wide as there: how far it comes out counts, not where it is)
                        const float* o = rest[r ? q.by[b].bone : kAbove[b]];
                        const float d[3] = {0.001f * q.at[0] - o[4], 0.001f * q.at[1] - o[5], 0.001f * q.at[2] - o[6]}, back[4] = {-o[0], -o[1], -o[2], o[3]};
                        rotate(back, d, k.skinAt[r][c][b]);
                    }
            k.rounder = &rounders[who], k.brounder = &brounders[who];
        } else { static bool said = false; if (!said) said = true, logf("hip round: %s's skeleton has not all the bones for it", whoName(who)); }
    }
    // the breasts
    float heart[2][3] = {};
    bool has[2] = {};
    int chestAt[2] = {-1, -1};
    for (int i = 0; i < 2; ++i) {  // (0.73.78) the ellipsoid the arms press (press.inc arms2): what Breast Upper, Front and Bottom add to the ball
        // Asked of the skin per 1 (shape.inc): Upper Size the upper slope 2.5 cm ahead, Front Size the lower front 2.5 cm ahead, Bottom Size the
        // arc underneath 2.2 cm out; the heights 3.5 cm (Bottom 2 cm) up. The skin reaches about half of that (Bottom about a quarter).
        const int o = i ? shape::R_FAT - shape::L_FAT : 0;
        auto sum = [&](int c, int l, float lo, float hi) { const float x = v[size_t(c)] + v[size_t(l + o)]; return std::isfinite(x) ? std::min(hi, std::max(lo, x)) : 0.f; };
        const float U = sum(shape::C_UPS, shape::L_UPS, -1.5f, 4.f), UH = sum(shape::C_UPH, shape::L_UPH, -3.f, 3.f), F = sum(shape::C_LOWS, shape::L_LOWS, -1.5f, 4.f),
                    FH = sum(shape::C_LOWH, shape::L_LOWH, -3.f, 3.f), B = sum(shape::C_UNS, shape::L_UNS, -1.5f, 4.f), BH = sum(shape::C_UNH, shape::L_UNH, -3.f, 3.f);
        const float ahead = std::min(0.06f, std::max(-0.02f, 0.5f * (0.025f * U + 0.025f * F))), up = std::min(0.04f, std::max(-0.015f, 0.5f * 0.020f * U)),
                    down = std::min(0.03f, std::max(-0.01f, 0.25f * 0.022f * B + 0.25f * 0.020f * F)), wide = std::min(0.025f, std::max(-0.01f, 0.25f * 0.022f * B)),
                    lift = std::min(0.03f, std::max(-0.03f, 0.25f * (0.035f * UH + 0.035f * FH) + 0.25f * 0.020f * BH));
        const bool any = who == LUCIA && (U != 0 || UH != 0 || F != 0 || FH != 0 || B != 0 || BH != 0);
        k.bustR[i][0] = any ? wide : 0.f, k.bustR[i][1] = any ? 0.5f * ahead : 0.f, k.bustR[i][2] = any ? 0.5f * (up + down) : 0.f;
        k.bustC[i][0] = 0.f, k.bustC[i][1] = any ? 0.5f * ahead : 0.f, k.bustC[i][2] = any ? 0.5f * (up - down) + lift : 0.f;
    }
    for (int i = 0; i < 2; ++i) {
        const float side = i ? -1.f : 1.f;
        static const char* const kPart[4][2] = {{"bm_l_breast", "bm_r_breast"}, {"bm_l_top_breast", "bm_r_top_breast"}, {"sec_l_mid_breast", "sec_r_mid_breast"}, {"bm_l_bot_breast", "bm_r_bot_breast"}};
        float o[7];
        if (who != LUCIA || !restOf(s, boneIndex(s.obj, kPart[0][i]), o)) continue;
        memcpy(heart[i], o + 4, 12), has[i] = true, chestAt[i] = boneIndex(s.obj, kPart[0][i]);
        // (0.73.44) and Breast Upper, Front and Bottom on the bones the skin hangs on (shape::breastSkin): the tip's on top of its own; the full
        // breast and the chest muscles only when one of those rows is set (the full one is otherwise added by Roundness further down)
        shape::Field skin[shape::SBS];
        for (int b = 0; b < shape::SBS; ++b) skin[b] = shape::breastSkin(i, b, v);
        for (int p = 0; p < 4; ++p) add(boneIndex(s.obj, kPart[p][i]), p == shape::MID ? shape::plus(shape::breast(i, shape::MID, v), skin[shape::SB_TIP]) : shape::breast(i, shape::Part(p), v), side, nullptr, nullptr);
        for (int b : {shape::SB_FULL, shape::SB_PEC, shape::SB_PECLO}) {
            const shape::Field& f = skin[b];
            if (f.tilt != 0 || f.S[0] != 0 || f.S[1] != 0 || f.S[2] != 0 || f.T[0] != 0 || f.T[1] != 0 || f.T[2] != 0) add(boneIndex(s.obj, shape::kSkinBone[b][i]), f, side, nullptr, nullptr);
        }
        if (k.played) {  // (0.73.44) what the skin's bones are asked, once for each change
            static std::string said[2];
            char line[400];
            int n = snprintf(line, sizeof line, "breast skin, %s:", i ? "right" : "left");
            for (int b = 0; b < shape::SBS && n > 0 && n < int(sizeof line); ++b) {
                const shape::Field& f = skin[b];
                n += snprintf(line + n, sizeof line - size_t(n), " %s%s larger %+.0f/%+.0f/%+.0f %%, turned %+.1f deg, moved %+.1f/%+.1f/%+.1f mm", b ? "; " : "", shape::kSkinBone[b][i],
                              f.S[0] * 100.f, f.S[1] * 100.f, f.S[2] * 100.f, f.tilt * 57.2958f, f.T[0] * side * 1000.f, f.T[1] * 1000.f, f.T[2] * 1000.f);
            }
            if (said[i] != line) said[i] = line, logf("%s", line);
        }
        if (k.played) {  // (0.73.28) the upper and lower bones, for the log; and what the mod asks of them, once for each change
            g_brBone[i * 2].store(boneIndex(s.obj, kPart[1][i]), std::memory_order_relaxed), g_brBone[i * 2 + 1].store(boneIndex(s.obj, kPart[3][i]), std::memory_order_relaxed);
            static std::string said[2];
            char line[300];
            const shape::Field t = shape::breast(i, shape::TOP, v), b = shape::breast(i, shape::BOT, v);
            const int o = i ? shape::R_FAT - shape::L_FAT : 0;
            snprintf(line, sizeof line, "breast parts, %s: upper bone %d (sliders, after strength: size %.2f, height %.2f): larger by %+.0f/%+.0f/%+.0f %%, moved %+.1f/%+.1f/%+.1f mm; "
                     "lower bone %d (size %.2f, height %.2f): larger by %+.0f/%+.0f/%+.0f %%, moved %+.1f/%+.1f/%+.1f mm (x left, y back, z up)", i ? "right" : "left",
                     boneIndex(s.obj, kPart[1][i]), v[shape::C_UPS] + v[shape::L_UPS + o], v[shape::C_UPH] + v[shape::L_UPH + o], t.S[0] * 100.f, t.S[1] * 100.f, t.S[2] * 100.f, t.T[0] * 1000.f, t.T[1] * 1000.f, t.T[2] * 1000.f,
                     boneIndex(s.obj, kPart[3][i]), v[shape::C_LOWS] + v[shape::L_LOWS + o], v[shape::C_LOWH] + v[shape::L_LOWH + o], b.S[0] * 100.f, b.S[1] * 100.f, b.S[2] * 100.f, b.T[0] * 1000.f, b.T[1] * 1000.f, b.T[2] * 1000.f);
            if (said[i] != line) said[i] = line, logf("%s", line), g_brAskAt.store(g_now);
        }
        // Roundness: the ball. (The whole of it under a top as well: it takes away from what stands out.)
        if (const float ball = shape::ballOf(i, asked); ball > 0) {
            add(boneIndex(s.obj, i ? "sec_r_full_breast" : "sec_l_full_breast"), shape::Field{}, side, nullptr, nullptr);
            for (int j = 0; j < k.nx; ++j) {
                Shp& e = k.x[j];
                float l[12];
                int p = 0;
                while (p < 4 && e.bone != boneIndex(s.obj, kPart[p][i])) ++p;
                const bool full = e.bone == boneIndex(s.obj, i ? "sec_r_full_breast" : "sec_l_full_breast");
                if ((p == 4 && !full) || !recOf(e.bone, l)) continue;
                e.ball = ball, memcpy(e.rest, l + 4, 12), e.in = p == 0 || full ? kBallBase : p == 2 ? kBallTip : 0.f;
            }
        }
    }
    // the clothes: over the hips as the nearest point of the skin goes; over a breast as the breast does
    int hips = 0, chest = 0;
    float bridge[2] = {0.5f, 0.5f};  // cloth over the middle spans from one side to the other: it goes mostly with the one further out
    {
        float out[2];
        for (int h = 0; h < 2; ++h) { const float d = std::max(0.f, shape::breast(h, shape::BASE, v).S[1]) + 0.05f; out[h] = d * d; }
        for (int h = 0; h < 2; ++h) bridge[h] = out[h] / (out[0] + out[1]);
    }
    eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) {
        char t[32];
        if (!boneName(list, t, sizeof t) || !garmentName(t)) return;
        for (uint32_t j = 0; j < n && first + j < s.count; ++j) {
            const int bone = int(first + j);
            float o[7];
            if (!boneName(list + size_t(j) * 0x50, t, sizeof t) || !garmentName(t)) continue;
            for (char* c = t; *c; ++c) *c = char(tolower(uint8_t(*c)));
            auto in = [&](const char* w) { return strstr(t, w) != nullptr; };
            if (in("pelvis") || in("thigh01") || in("thighbutt") || in("spine0") || in("thigh02")) {
                if (!restOf(s, bone, o)) continue;
                float weight[kRingBones];
                if (!shape::around(k.skin, o + 4, weight)) continue;
                const float side = std::fabs(o[4]) < 0.03f ? 0.f : o[4] > 0 ? 1.f : -1.f;
                std::vector<Part> parts;
                float rc[shape::kNW] = {}, brc[shape::kBNW] = {};
                for (int b = 0; b < kRingBones; ++b) {
                    if (weight[b] <= 0) continue;
                    const shape::Field g = shape::ring(kRingBone[b], v);
                    for (int h = 0; h < 2; ++h) {  // (the middle of the back: half of either side)
                        const float w = side == 0 ? 0.5f : (h == 0) == (side > 0) ? 1.f : 0.f;
                        if (w > 0) parts.push_back({ringAt[b][h], g, ringMid[b] ? 0.f : h ? -1.f : 1.f, weight[b] * w, {side == 0 ? 0.f : o[4], o[5], o[6]}, kClothSize[0]});
                    }
                    for (int u = 0; u < shape::kNW; ++u) if (!strcmp(shape::kWays[u].bone, kRingBone[b])) rc[u] += weight[b];
                    for (int u = 0; u < shape::kBNW; ++u) if (!strcmp(shape::kBWays[u].bone, kRingBone[b])) brc[u] += weight[b];
                }
                add(bone, shape::Field{}, side, &parts, rc, brc), ++hips;
                // (0.71.9) over the front of the belly and below it: the points of the skin there, for Clothes Cover Belly
                if (k.cover && k.nx && k.x[k.nx - 1].bone == bone && o[5] < -0.04f && o[6] > -0.17f && o[6] < 0.06f && std::fabs(o[4]) < 0.17f) {
                    Shp& e = k.x[k.nx - 1];
                    struct Near { float w; int r, c; } best[4] = {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}};
                    for (int r = 0; r < 4; ++r)
                        for (int c = 0; c < 3; ++c) {
                            const RingPoint& q = k.skin[r][c];
                            const float dx = std::fabs(o[4]) - q.at[0] * 0.001f, dy = o[5] - q.at[1] * 0.001f, dz = o[6] - q.at[2] * 0.001f, l2 = dx * dx + dy * dy + dz * dz;
                            const float wt = std::exp(-l2 / (0.035f * 0.035f));
                            int at = 0;
                            for (int i = 1; i < 4; ++i) if (best[i].w < best[at].w) at = i;
                            if (wt > best[at].w) best[at] = {wt, r, c};
                        }
                    float all = 0, nn[2] = {};
                    for (const Near& b : best) all += b.w;
                    float l[12], p[7];
                    if (all > 0.05f && recOf(bone, l) && restOf(s, parentOf(s, bone), p)) {
                        for (const Near& b : best) {
                            if (b.w <= 0) continue;
                            float m[2];
                            shape::outward(k.skin[b.r][b.c], m);
                            e.fr[e.nf] = int8_t(b.r), e.fc[e.nf] = int8_t(b.c), e.fw[e.nf] = b.w / all, ++e.nf;
                            nn[0] += m[0] * b.w / all, nn[1] += m[1] * b.w / all;
                        }
                        const float back[4] = {-p[0], -p[1], -p[2], p[3]}, way[3] = {side > 0 ? nn[0] : side < 0 ? -nn[0] : 0.f, nn[1], 0.f};
                        rotate(back, way, e.nOut);
                        const float nl = std::sqrt(e.nOut[0] * e.nOut[0] + e.nOut[1] * e.nOut[1] + e.nOut[2] * e.nOut[2]);
                        if (nl > 0.1f) { for (float& q : e.nOut) q /= nl; memcpy(e.loc0, l + 4, 12); }
                        else e.nf = 0;
                    }
                }
            } else if (has[0] && has[1] && (in("gm_bra_") || in("spine3_") || in("spine4_") || in("spine5_") || in("armpit"))) {
                if (!restOf(s, bone, o) || o[5] > 0.02f) continue;  // (not the back)
                const bool middle = std::fabs(o[4]) < 0.02f;
                std::vector<Part> parts;
                for (int h = 0; h < 2; ++h) {
                    if (!middle && (h == 0) != (o[4] > 0)) continue;
                    const float side = h ? -1.f : 1.f, *c = heart[h], d[3] = {(o[4] - c[0]) * side, o[5] - c[1], o[6] - c[2]};
                    // the skin under it hangs on the breast less and less further out
                    const float l = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]), near_ = std::min(1.f, std::max(0.f, (0.20f - l) / 0.115f));
                    float w = near_ * near_ * (3.f - 2.f * near_) * (middle ? 0.5f : 1.f) * (in("armpit") ? 0.3f : in("strap") ? 0.6f : in("gm_bra_") ? 1.f : 0.3f);
                    // A top hangs on a few bones, some a hand's width above and below the breast: each goes as the skin its cloth lies on does, not
                    // as a point at its own place would (up and down instead of ahead).
                    const bool top3 = in("spine3_"), top5 = in("spine5_"), wide = (top3 || top5 || in("spine4_")) && !in("gm_bra_") && (in("_lf") || in("_rf") || in("_cf"));
                    float at[3] = {d[0], d[1], d[2]};
                    if (wide) {
                        w = kTopBy[top5 ? 0 : top3 ? 2 : 1] * (middle ? bridge[h] : 1.f);
                        at[0] = middle ? -0.045f : 0.f, at[1] = middle ? -0.07f : top3 || top5 ? -0.075f : -0.10f, at[2] = top5 ? 0.075f : top3 ? -0.08f : 0.f;
                    }
                    if (w <= 0.01f) continue;
                    shape::Field f = shape::breast(h, shape::BASE, v);
                    const shape::Field top = shape::breast(h, shape::TOP, v), bot = shape::breast(h, shape::BOT, v), tip = shape::breast(h, shape::MID, v);
                    const float up = std::min(1.f, std::max(-1.f, at[2] / 0.05f)), ahead = std::min(1.f, std::max(0.f, -at[1] / 0.07f)) * (1.f - std::fabs(up)) * 0.6f;
                    for (int a = 0; a < 3; ++a) f.T[a] += ((up > 0 ? top.T[a] * up : -bot.T[a] * up) + tip.T[a] * ahead) * (1.f + f.S[a]);
                    if (wide) {  // a ball's tip goes in, but the fuller skin around it doesn't: the cloth lies on that
                        if (f.T[1] > 0) f.T[1] *= 0.2f;
                        if (f.S[1] < 0) f.S[1] *= 0.2f;
                        f.T[1] -= 0.006f * std::min(1.f, shape::ballOf(h, asked));
                    }
                    if (top3 || top5) f.T[2] *= 0.3f, f.S[2] *= 0.3f;  // (ahead, not up over the neck or down over the belly)
                    parts.push_back({chestAt[h], f, side, w, {c[0] + at[0] * side, c[1] + at[1], c[2] + at[2]}, wide && (top3 || top5) ? 0.f : kClothSize[1], shape::ballOf(h, asked)});
                }
                if (parts.empty()) continue;
                add(bone, shape::Field{}, middle ? 0.f : o[4] > 0 ? 1.f : -1.f, &parts, nullptr), ++chest;
                if (k.nx && k.x[k.nx - 1].bone == bone) k.x[k.nx - 1].chest = true;
            }
        }
    });
    // (0.63.0) The feet: plain scaling about the ankle, the same at every stage. Space: x to the left, y back, z up. The sole is below the ankle,
    // so what makes the foot taller lifts it by as much, and it stays on the ground. The toes go along with the foot, and have their own size on top.
    // (0.73.35) With Room in Clothes' feet rows the shoe bones every character has (kShoe: a boot's or a heel's whole foot, a flat shoe's toes;
    // no skin and no sock hangs on them) take those on top, the same way: scaled about the ankle, lifted by as much as they grow below it so the
    // sole stays on the ground. With those rows at 0 every step here is what it was.
    if (feet != std::array<float, 6>{} || cfeet != std::array<float, 6>{}) {
        const bool body = feet != std::array<float, 6>{}, shoes = cfeet != std::array<float, 6>{};
        const float Sx = feet[0] + feet[2], Sy = feet[0] + feet[1], Sz = feet[0] + feet[3];
        const float Cx = cfeet[0] + cfeet[2], Cy = cfeet[0] + cfeet[1], Cz = cfeet[0] + cfeet[3];
        static const char* const kShoe[] = {"mh_l_foot", "mh_l_toe", "mh_l_midtoe", "mh_l_hitoe"};
        auto shoeBone = [](const std::string& low) { for (const char* n : kShoe) if (low == n) return true; return false; };
        static int told = 0, toldShoes = 0;
        // (0.67.0) every bone of the left foot whose name says toe, or ankle or heel, from the skeleton's own lists: the fixed names
        // tried before found one toe and no ankle, and the sliders did nothing
        std::vector<std::string> toes, ankles;
        eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t) {
            for (uint16_t j = 0; j < n; ++j) {
                char b[64];
                if (!boneName(list + size_t(j) * 0x50, b, sizeof b)) continue;
                std::string low = b;
                for (char& ch : low) ch = char(tolower((unsigned char)ch));
                if (low.find("_l_") == std::string::npos) continue;
                const bool toe = low.find("toe") != std::string::npos, ank = low.find("ankle") != std::string::npos || low.find("heel") != std::string::npos;
                auto& to = toe ? toes : ank ? ankles : toes;
                if ((toe || ank) && std::find(to.begin(), to.end(), low) == to.end()) to.push_back(low);
            }
        });
        for (int h = 0; h < 2; ++h) {
            const float side = h ? -1.f : 1.f;
            auto first = [&](std::initializer_list<const char*> names) {
                for (const char* n : names) { const std::string b = h ? mirrored(n) : std::string(n); if (const int i = boneIndex(s.obj, b.c_str()); i >= 0) return std::make_pair(i, n); }
                return std::make_pair(-1, (const char*)nullptr);
            };
            const auto foot = first({"skel_l_foot"});
            float fo[7], to[7];
            if (foot.first < 0 || !restOf(s, foot.first, fo)) continue;
            auto ix = [&](const std::string& n) { return boneIndex(s.obj, (h ? mirrored(n.c_str()) : n).c_str()); };
            float sole = 0.08f;
            for (const std::string& n : toes) if (const int b = ix(n); b >= 0 && restOf(s, b, to)) { sole = std::min(0.12f, std::max(0.04f, fo[6] - to[6] + 0.03f)); break; }
            if (body) {
                shape::Field f;
                f.S[0] = Sx, f.S[1] = Sy, f.S[2] = Sz, f.T[2] = Sz * sole;
                add(foot.first, f, side, nullptr, nullptr);
            }
            std::string tn, an, sn;
            for (const std::string& n : toes) {  // each toe goes along with the foot, and has its own size on top
                const int b = ix(n);
                if (b < 0 || b == foot.first || !restOf(s, b, to)) continue;
                const bool shoe = shoes && shoeBone(n);
                if (!body && !shoe) continue;
                shape::Field g;
                const float d[3] = {to[4] - fo[4], to[5] - fo[5], to[6] - fo[6]};
                g.S[0] = Sx + feet[4], g.S[1] = Sy + feet[4], g.S[2] = Sz + feet[4];
                g.T[0] = Sx * d[0] * side, g.T[1] = Sy * d[1], g.T[2] = Sz * d[2] + Sz * sole;
                if (shoe) {  // (0.73.35) the shoe's toes: the clothes' rows on top
                    g.S[0] += Cx + cfeet[4], g.S[1] += Cy + cfeet[4], g.S[2] += Cz + cfeet[4];
                    g.T[0] += Cx * d[0] * side, g.T[1] += Cy * d[1], g.T[2] += Cz * d[2] + Cz * sole;
                    sn += (sn.empty() ? "" : " ") + n;
                }
                add(b, g, side, nullptr, nullptr), tn += (tn.empty() ? "" : " ") + n;
            }
            if (shoes)  // (0.73.35) a shoe bone that is no toe (mh_l_foot, a boot's and a heel's foot): the clothes' rows alone, as the foot's for the foot
                for (const char* n : kShoe) {
                    if (std::find(toes.begin(), toes.end(), std::string(n)) != toes.end()) continue;
                    const int b = ix(n);
                    if (b < 0 || b == foot.first || !restOf(s, b, to)) continue;
                    shape::Field g;
                    const float d[3] = {to[4] - fo[4], to[5] - fo[5], to[6] - fo[6]};
                    g.S[0] = Cx, g.S[1] = Cy, g.S[2] = Cz;
                    g.T[0] = Cx * d[0] * side, g.T[1] = Cy * d[1], g.T[2] = Cz * d[2] + Cz * sole;
                    add(b, g, side, nullptr, nullptr), sn += std::string(sn.empty() ? "" : " ") + n;
                }
            if (feet[5] != 0)
                for (const std::string& n : ankles)
                    if (const int b = ix(n); b >= 0 && b != foot.first) {
                        shape::Field a;
                        a.S[0] = feet[5], a.S[1] = feet[5];
                        add(b, a, side, nullptr, nullptr), an += (an.empty() ? "" : " ") + n;
                    }
            if (body && told < 2) ++told, logf("feet: %s %s: foot %d, toes %s, ankle %s; sole %.1f cm", whoName(who), h ? "right" : "left", foot.first,
                                               tn.empty() ? "none found" : tn.c_str(), an.empty() ? (ankles.empty() ? "no bone named so" : "slider at 0") : an.c_str(), sole * 100.f);
            if (shoes && toldShoes < 2)
                ++toldShoes, logf("feet: %s %s: the shoes' own (Room in Clothes): size %+.0f%%, length %+.0f%%, width %+.0f%%, height %+.0f%%, toes %+.0f%% on %s", whoName(who),
                                  h ? "right" : "left", cfeet[0] * 100.f, cfeet[1] * 100.f, cfeet[2] * 100.f, cfeet[3] * 100.f, cfeet[4] * 100.f, sn.empty() ? "no shoe bone found" : sn.c_str());
        }
    }
    // Room in Clothes
    int roomed = 0;
    g_roomChestLine.clear();
    if (more != room::Each{} || !by.empty())
        eachPart(s, [&](uintptr_t part, uintptr_t list, uint16_t n, uint32_t first) {
            char t[32];
            if (!boneName(list, t, sizeof t) || !garmentName(t)) return;
            const room::Vals* own = nullptr;  // (0.73.26) this part's garment's own values, if it has any
            if (!by.empty()) {
                const std::string g = garmentOf(modelName(part));
                for (const auto& e : by) if (!g.empty() && e.first == g) own = &e.second;
            }
            for (uint32_t j = 0; j < n && first + j < s.count; ++j) {
                const int bone = int(first + j), up = parentOf(s, bone);
                float p[7], o[7], l[12];
                if (!boneName(list + size_t(j) * 0x50, t, sizeof t) || !garmentName(t) || up < 0 || !restOf(s, up, p) || !restOf(s, bone, o) || !recOf(bone, l)) continue;
                for (char* c = t; *c; ++c) *c = char(tolower(uint8_t(*c)));
                const float far3 = std::sqrt(l[5] * l[5] + l[6] * l[6]), away[3] = {0, far3 > 0.005f ? l[5] / far3 : 0.f, far3 > 0.005f ? l[6] / far3 : 0.f};  // (x runs along what it hangs on)
                float out[3], go[3];
                rotate(p, away, out);
                room::Vals mv = more[size_t(layerOf(t))];
                if (own) {  // (0.73.26) Butt Tip's place holds Butt Follow's strength, worked out for the layer: kept
                    const int tip = room::tipRow();
                    const float keep = tip >= 0 ? mv[size_t(tip)] : 0.f;
                    mv = *own;
                    if (tip >= 0) mv[size_t(tip)] = keep;
                }
                const bool moved = room::move(t, o + 4, out, mv, go);
                if (k.played && (strstr(t, "spine3") || strstr(t, "spine4") || strstr(t, "spine5"))) {  // (0.73.76) what the chest rows do to a top's chest bones
                    char one[160];
                    snprintf(one, sizeof one, " %s (%.3f %.3f %.3f) %s%.1f mm;", t + (strncmp(t, "gm_", 3) ? 0 : 3), o[4], o[5], o[6], moved ? "" : "none ",
                             moved ? std::sqrt(go[0] * go[0] + go[1] * go[1] + go[2] * go[2]) * 1000.f : 0.f);
                    if (g_roomChestLine.size() < 1500) g_roomChestLine += one;
                }
                if (!moved) continue;
                // (0.73.24) Lower Sternum's part kept apart (Rs): the rest of the rows exactly as before (R), Lower Sternum's own share of the same
                // move on top. Its room is metres; the pose turns it into the parent's own units by the parent's size (as the belly's live swing).
                // At 0 for this garment nothing of this runs: R is what it always was.
                const int st = room::sternumRow();
                const bool stern = st >= 0 && std::isfinite(mv[size_t(st)]) && mv[size_t(st)] != 0;
                float gr[3] = {go[0], go[1], go[2]};
                if (stern) {
                    room::Vals others = mv;
                    others[size_t(st)] = 0;
                    if (!room::move(t, o + 4, out, others, gr)) gr[0] = gr[1] = gr[2] = 0;
                }
                int at = 0;
                while (at < k.nx && k.x[at].bone != bone) ++at;
                if (at == k.nx) {
                    if (k.nx >= kShps) return;
                    k.x[k.nx] = Shp{}, k.x[k.nx].bone = bone, ++k.nx;
                }
                const float back[4] = {-p[0], -p[1], -p[2], p[3]};
                rotate(back, gr, k.x[at].R), ++roomed;
                if (stern) {
                    const float gs[3] = {go[0] - gr[0], go[1] - gr[1], go[2] - gr[2]};
                    float rs[3];
                    rotate(back, gs, rs);
                    Shp& e = k.x[at];
                    if (std::isfinite(rs[0] + rs[1] + rs[2]) && rs[0] * rs[0] + rs[1] * rs[1] + rs[2] * rs[2] > 1e-10f) {
                        if (e.rsUp < 0) ++k.nRs;
                        memcpy(e.Rs, rs, sizeof rs), e.rsUp = up, e.rsK[0] = e.rsK[1] = e.rsK[2] = 1.f;
                    }
                }
            }
        });
    // (0.73.8) Butt Follow: the garment's bones behind the butt and the tops of the backs of the thighs, picked by where they rest (most at the
    // butt's furthest point back and in an arc round it, as Room Behind), each kept out as far as the skin under it has come, along the skin's own
    // way out (mostly back). Each takes the nearest points of the rings' back half, as around() weighs them. Never the skin: the cloth goes out.
    bool longTop = false;  // a top down over the backs of the thighs
    eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) {
        char t[32];
        if (!boneName(list, t, sizeof t) || !garmentName(t)) return;
        for (uint32_t j = 0; j < n && first + j < s.count && !longTop; ++j) {
            float o[7];
            if (boneName(list + size_t(j) * 0x50, t, sizeof t) && layerOf(t) == TOP && restOf(s, int(first + j), o) && o[5] > 0.02f && o[6] < -0.19f) longTop = true;
        }
    });
    if (k.played) g_longTop.store(longTop);
    if (wantButt && k.rounder) {  // (the rest chain is whole: the skin's points can be worked out)
        const int tip = room::tipRow();
        eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) {
            char t[32];
            if (!boneName(list, t, sizeof t) || !garmentName(t)) return;
            for (uint32_t j = 0; j < n && first + j < s.count; ++j) {
                const int bone = int(first + j), up = parentOf(s, bone);
                float o[7], p[7], l[12];
                if (!boneName(list + size_t(j) * 0x50, t, sizeof t) || !garmentName(t) || up < 0 || !restOf(s, bone, o) || o[5] <= 0.02f) continue;
                const int layer = layerOf(t);
                float much = tip >= 0 && layer >= 0 && layer < LAYERS ? more[size_t(layer)][size_t(tip)] : 0.f;
                if (much == room::kLongTop) much = longTop ? 1.f : 0.f;
                if (!(much > 0)) continue;
                const float dx = (std::fabs(o[4]) - 0.08f) / 0.11f, dy = (o[5] - 0.10f) / 0.10f, dz = (o[6] + 0.17f) / 0.10f, place = std::exp(-(dx * dx + dy * dy + dz * dz));
                if (place < 0.08f || !restOf(s, up, p) || !recOf(bone, l)) continue;
                struct Near { float w; int r, c; } best[4] = {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}};
                float least = 1e9f;
                for (int pass = 0; pass < 2; ++pass)
                    for (int r = 0; r < kRings; ++r)
                        for (int c = kRingPoints / 2; c < kRingPoints; ++c) {  // (the back half: from the side of the hip to the middle of the back)
                            const RingPoint& q = k.skin[r][c];
                            const float ex = std::fabs(o[4]) - q.at[0] * 0.001f, ey = o[5] - q.at[1] * 0.001f, ez = o[6] - q.at[2] * 0.001f, dd = std::sqrt(ex * ex + ey * ey + ez * ez);
                            if (pass == 0) { least = std::min(least, dd); continue; }
                            const float wt = std::exp(-(dd - least) * (dd - least) / (0.03f * 0.03f));
                            int lo = 0;
                            for (int i = 1; i < 4; ++i) if (best[i].w < best[lo].w) lo = i;
                            if (wt > best[lo].w) best[lo] = {wt, r, c};
                        }
                float all = 0;
                for (const Near& b : best) all += b.w;
                if (least > 0.12f || all < 0.05f) continue;
                int at = 0;
                while (at < k.nx && k.x[at].bone != bone) ++at;
                if (at == k.nx) {
                    if (k.nx >= kShps) return;
                    k.x[k.nx] = Shp{}, k.x[k.nx].bone = bone, ++k.nx;
                }
                Shp& e = k.x[at];
                if (e.nf) continue;  // (the belly's already)
                float nn[2] = {};
                for (const Near& b : best) {
                    if (b.w <= 0) continue;
                    float m[2];
                    shape::outward(k.skin[b.r][b.c], m);
                    e.fr[e.nf] = int8_t(b.r), e.fc[e.nf] = int8_t(b.c), e.fw[e.nf] = b.w / all, ++e.nf;
                    nn[0] += m[0] * b.w / all, nn[1] += m[1] * b.w / all;
                }
                const float side = std::fabs(o[4]) < 0.03f ? 0.f : o[4] > 0 ? 1.f : -1.f;
                const float back[4] = {-p[0], -p[1], -p[2], p[3]}, way[3] = {side > 0 ? nn[0] : side < 0 ? -nn[0] : 0.f, nn[1], 0.f};
                rotate(back, way, e.nOut);
                const float nl = std::sqrt(e.nOut[0] * e.nOut[0] + e.nOut[1] * e.nOut[1] + e.nOut[2] * e.nOut[2]);
                if (!(nl > 0.1f)) { e.nf = 0; continue; }
                for (float& q : e.nOut) q /= nl;
                memcpy(e.loc0, l + 4, 12);
                const float f = std::min(1.f, (place - 0.08f) / 0.22f);
                e.bt = std::min(2.f, much), e.bf = f * f * (3.f - 2.f * f), k.butt = true;
            }
        });
    }
    if (k.played) {  // (0.73.76)
        static std::string saidChest;
        static int toldChest = 0;
        if (g_roomChestLine != saidChest && toldChest < 40) ++toldChest, saidChest = g_roomChestLine, logf("room: the chest bones of what she wears (rest place; moved):%s", g_roomChestLine.empty() ? " none" : g_roomChestLine.c_str());
        g_roomChestLine.clear();
    }
    static std::string said;
    if (k.played) {
        std::string line = std::to_string(k.nx) + " bones (clothes: " + std::to_string(hips) + " at the hips, " + std::to_string(chest) + " at the chest; room: " + std::to_string(roomed) + ")";
        if (line != said) said = line, logf("own shape: %s, %.1f ms", line.c_str(), (clockNow() - from) * 1000);
    }
    int body = 0;  // (the clothes' bones may be there before the body's)
    for (int i = 0; i < k.nx; ++i) body += k.x[i].own;
    if (body < 10 || ((k.round > 0 || k.bround > 0) && swing && !k.rounder)) {  // the skeleton is still being put together (the game dresses her): look again soon
        g_halfBuilt = true;
        return;
    }
    // (0.73.18) Cloth Follows Belly: every worn garment's bone resting in front of the belly and below it (Clothes Cover Belly's region: in front,
    // 17 cm below the waist's bones to 6 cm above, 17 cm to a side), whatever its name: a hoodie's or a jacket's hem is the game's cloth, and the
    // game works it out from its copies of the animation. Each gets the skin's nearest points of the rings (weighed as Cover Belly does) and the
    // skin's way out there; cloth.inc pushes it that way in the copies, as far as that skin has come out, times the slider.
    if (k.played && k.folWanted && k.rounder) {
        bool many = false;
        // (0.73.19) the belly's skin bones at rest: a bone the belly physics doesn't move itself takes the skin's swing near it
        constexpr int kSkinWobs = int(sizeof kWobSkin / sizeof kWobSkin[0]);
        float wobAt[kSkinWobs][3] = {};
        bool wobHas[kSkinWobs] = {};
        for (int i = 0; i < kSkinWobs; ++i) {
            float r[7];
            const int b = boneIndex(s.obj, kWobSkin[i].name);
            if (b >= 0 && restOf(s, b, r) && std::isfinite(r[4] + r[5] + r[6])) memcpy(wobAt[i], r + 4, 12), wobHas[i] = true;
        }
        eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) {
            char t[32];
            if (!boneName(list, t, sizeof t) || !garmentName(t)) return;
            for (uint32_t j = 0; j < n && first + j < s.count; ++j) {
                const int bone = int(first + j);
                float o[7], l[12], p[7];
                if (!boneName(list + size_t(j) * 0x50, t, sizeof t) || !garmentName(t) || !restOf(s, bone, o)) continue;
                if (!(o[5] < -0.04f && o[6] > -0.17f && o[6] < 0.06f && std::fabs(o[4]) < 0.17f)) continue;
                if (k.nbf >= kBellyF) { many = true; continue; }
                if (!recOf(bone, l) || !restOf(s, parentOf(s, bone), p)) continue;
                struct Near { float w; int r, c; } best[4] = {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}};
                for (int r = 0; r < 4; ++r)
                    for (int c = 0; c < 3; ++c) {
                        const RingPoint& q = k.skin[r][c];
                        const float dx = std::fabs(o[4]) - q.at[0] * 0.001f, dy = o[5] - q.at[1] * 0.001f, dz = o[6] - q.at[2] * 0.001f, l2 = dx * dx + dy * dy + dz * dz;
                        const float wt = std::exp(-l2 / (0.035f * 0.035f));
                        int at = 0;
                        for (int i = 1; i < 4; ++i) if (best[i].w < best[at].w) at = i;
                        if (wt > best[at].w) best[at] = {wt, r, c};
                    }
                float all = 0, nn[2] = {};
                for (const Near& b : best) all += b.w;
                if (!(all > 0.05f)) continue;
                BellyF& e = k.bf[k.nbf];
                e = BellyF{}, e.bone = bone;
                for (const Near& b : best) {
                    if (b.w <= 0) continue;
                    float m[2];
                    shape::outward(k.skin[b.r][b.c], m);
                    e.fr[e.nf] = int8_t(b.r), e.fc[e.nf] = int8_t(b.c), e.fw[e.nf] = b.w / all, ++e.nf;
                    nn[0] += m[0] * b.w / all, nn[1] += m[1] * b.w / all;
                }
                const float side = std::fabs(o[4]) < 0.03f ? 0.f : o[4] > 0 ? 1.f : -1.f;
                const float back[4] = {-p[0], -p[1], -p[2], p[3]}, way[3] = {side > 0 ? nn[0] : side < 0 ? -nn[0] : 0.f, nn[1], 0.f};
                rotate(back, way, e.nOut);
                const float nl = std::sqrt(e.nOut[0] * e.nOut[0] + e.nOut[1] * e.nOut[1] + e.nOut[2] * e.nOut[2]);
                if (!(nl > 0.1f) || !e.nf) continue;
                for (float& q : e.nOut) q /= nl;
                e.up = parentOf(s, bone);
                {   // (0.73.19) the skin's share of the swing here: its skin bones near it, weighed by how near (7 cm), as the skin is hung on them
                    float all = 0, sh = 0, shm = 0;
                    for (int i = 0; i < kSkinWobs; ++i) {
                        if (!wobHas[i]) continue;
                        const float dx = o[4] - wobAt[i][0], dy = o[5] - wobAt[i][1], dz = o[6] - wobAt[i][2], g = std::exp(-(dx * dx + dy * dy + dz * dz) / (0.07f * 0.07f));
                        all += g, sh += g * kWobSkin[i].share, shm += g * kWobSkin[i].share * kWobSkin[i].mix;
                    }
                    if (all > 1e-3f && sh > 1e-4f && std::isfinite(sh + shm)) e.share = std::min(1.f, sh / all), e.mix = std::min(1.f, std::max(0.f, shm / sh));
                }
                ++k.nbf;
            }
        });
        static int saidN = -1;
        if (k.nbf != saidN) saidN = k.nbf, logf("cloth follows belly: %d garment bones in front of the belly%s", k.nbf, many ? " (more left out: 64 at most)" : "");
    }
    if (k.played) {  // (0.73.11) Test Butt Bones: the garment's other bones below the waist, not at the front and not Butt Follow's (those were
        // tried in 0.73.10), each to be pushed straight back alone; nothing moves them unless the test runs
        int pn = 0;
        eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) {
            char t[32];
            if (!boneName(list, t, sizeof t) || !garmentName(t)) return;
            for (uint32_t j = 0; j < n && first + j < s.count && pn < 64 && k.nx < kShps - 8; ++j) {
                const int bone = int(first + j), up = parentOf(s, bone);
                float o[7], p[7];
                if (!boneName(list + size_t(j) * 0x50, t, sizeof t) || !garmentName(t) || up < 0 || !restOf(s, bone, o) || o[5] < -0.03f || o[6] > 0.05f || o[6] < -0.75f || !restOf(s, up, p)) continue;
                int at = 0;
                while (at < k.nx && k.x[at].bone != bone) ++at;
                if (at < k.nx && k.x[at].bt > 0 && k.x[at].nf) continue;
                if (at == k.nx) k.x[k.nx] = Shp{}, k.x[k.nx].bone = bone, ++k.nx;
                const float back[4] = {-p[0], -p[1], -p[2], p[3]}, way[3] = {0.f, 1.f, 0.f};
                rotate(back, way, k.x[at].pv), k.x[at].pn = pn++;
            }
        });
    }
    Known& c = known[oldest];
    oldest = (oldest + 1) % 4;
    c.obj = s.obj, c.sig = s.sig, c.count = s.count, c.who = who, c.swing = swing != nullptr, c.shell = g_shell.load(std::memory_order_relaxed), c.v = v, c.more = more, c.by = by, c.is = k, c.feet = feet, c.cfeet = cfeet, c.longTop = k.played ? g_longTop.load() : false;
}
// The bones of the cloth stretch (span.inc). much: how far along the stages; all of it from Chubby 3 on.
void addSpan(const Skel& s, SkelSet& k, float much) {
    k.span = Span{}, k.join.n = 0;
    if (much <= 0) return;
    k.join.mid = parentOf(s, boneIndex(s.obj, "gm_u01_c_spine4_lf"));
    if (float m[7]; k.join.mid >= 0 && restOf(s, k.join.mid, m)) {
        const float its[4] = {-m[0], -m[1], -m[2], m[3]};
        for (int x = 0; x < 3; ++x) { const float u[3] = {x == 0 ? 1.f : 0.f, x == 1 ? 1.f : 0.f, x == 2 ? 1.f : 0.f}; rotate(its, u, k.join.axis[x]); }
    } else return;
    eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) {  // the top's bones over the trunk and the shoulders
        char t[40], z[40];
        if (!boneName(list, t, sizeof t) || _strnicmp(t, "gm_u01_", 7) != 0) return;
        for (uint32_t i = 0; i < n && first + i < s.count && k.join.n < kJoins; ++i) {
            float at[7], r[7];
            if (!boneName(list + size_t(i) * 0x50, t, sizeof t) || _strnicmp(t, "gm_u01_", 7) != 0) continue;
            for (char* c = t; *c; ++c) *c = char(tolower(uint8_t(*c)));
            if (strncmp(t + 7, "c_", 2) != 0 && !strstr(t, "armpit") && !strstr(t, "_delt_") && !strstr(t, "_trap") && !strstr(t, "_thigh01_")) continue;
            JoinBone& j = k.join.j[k.join.n];
            j = JoinBone{};
            j.b[0].bone = int(first + i), j.up = parentOf(s, j.b[0].bone);
            if (j.up < 0 || !restOf(s, j.b[0].bone, at) || !restOf(s, j.up, r)) continue;
            memcpy(j.at, at + 4, 12);
            const float o[3] = {at[4], at[5], 0}, l = std::sqrt(o[0] * o[0] + o[1] * o[1]), back[4] = {-r[0], -r[1], -r[2], r[3]};
            if (l > 0.02f) { const float u[3] = {o[0] / l, o[1] / l, 0}; rotate(back, u, j.out); }
            for (int q = 1; q < 3; ++q) {
                if (q == 2 && !g_shell.load(std::memory_order_relaxed)) continue;
                snprintf(z, sizeof z, "gm_%s_%s", q == 1 ? "srfl" : "cull", t + 7);
                j.b[q].bone = boneIndex(s.obj, z);
            }
            ++k.join.n;
        }
    });
    static const char* const kLayer[3] = {"u01", "srfl", "cull"};
    static const char* const kEnd[3] = {"cf", "lf", "rf"};
    static const char kLevel[3] = {'4', '3', '1'};
    for (int l = 0; l < 3; ++l)
        for (int v = 0; v < 3; ++v)
            for (int e = 0; e < 3; ++e) {
                char t[40];
                snprintf(t, sizeof t, "gm_%s_c_spine%c_%s", kLayer[l], kLevel[v], kEnd[e]);
                SpanBone& b = k.span.b[l][v][e];
                if (l == 2 && !g_shell.load(std::memory_order_relaxed)) continue;
                b.bone = boneIndex(s.obj, t), b.up = b.bone >= 0 ? parentOf(s, b.bone) : -1;
                if (b.up < 0) b.bone = -1;
            }
    const SpanBone* top = k.span.b[0][0];
    float r[7];
    if (top[0].bone < 0 || top[1].bone < 0 || top[2].bone < 0 || !restOf(s, top[0].up, r)) return;
    const float back[4] = {-r[0], -r[1], -r[2], r[3]}, ahead[3] = {0, -1, 0}, high[3] = {0, 0, 1};
    rotate(back, ahead, k.span.ahead), rotate(back, high, k.span.high);
    k.span.much = std::min(1.f, much / 0.3f), k.span.ok = true;
}
// The bones a jacket's front edges hang on (span.inc). Only over another top: the skin between the breasts goes along.
void addFront(const Skel& s, SkelSet& k, const std::vector<WornItem>& worn) {
    k.front = Front{};
    if (k.join.n <= 0) return;
    static const char* const kFrom[3] = {"gm_u01_c_spine4_cf", "gm_u01_c_spine4_lf", "gm_u01_c_spine4_rf"};
    for (int e = 0; e < 3; ++e)
        if (const int b = boneIndex(s.obj, kFrom[e]); b >= 0) for (int i = 0; i < k.join.n; ++i) if (k.join.j[i].b[0].bone == b) k.front.from[e] = i;
    if (k.front.from[0] < 0 || k.front.from[1] < 0 || k.front.from[2] < 0) return;
    std::vector<uint32_t> tops;
    bool over = false;
    for (const WornItem& w : worn)
        for (const Cat& c : kCats) {
            if (c.layers != bitOf(TOP) || !strcmp(c.kind, "basetop") || !isCat(w.cat, c)) continue;
            if (std::find(tops.begin(), tops.end(), w.item) == tops.end()) tops.push_back(w.item);
            for (const char* p : {"jacket", "coat", "vest", "gilet", "hoodie", "shirt"}) over = over || !strcmp(c.kind, p);
            break;
        }
    std::vector<std::string> named;  // the same by the models worn: not every garment's category is a known one
    eachPart(s, [&](uintptr_t part, uintptr_t, uint16_t, uint32_t) {
        const std::string g = garmentOf(modelName(part)), kind = g.empty() ? "" : kindOf(g);
        for (const Cat& c : kCats) {
            if (c.layers != bitOf(TOP) || !strcmp(c.kind, "basetop") || !starts(kind, c.kind)) continue;
            if (std::find(named.begin(), named.end(), g) == named.end()) named.push_back(g);
            for (const char* p : {"jacket", "coat", "vest", "gilet", "hoodie", "shirt"}) over = over || !strcmp(c.kind, p);
            break;
        }
    });
    const int count = int(std::max(tops.size(), named.size()));
    k.front.covered = over && count >= 2;
    if (k.played) arms::g_handCloth.store(count <= 0 ? 0.004f : over ? 0.020f : 0.009f, std::memory_order_relaxed);  // (0.73.79) between skin and palm (touch.inc)
    struct Of { const char* name; float side; int group; };
    static const Of kOf[kFronts] = {{"bm_cleavage", 0.f, 0}, {"bm_l_pectoralis", 0.5f, 1}, {"bm_r_pectoralis", -0.5f, 1}, {"bm_l_pectoralislo", 1.f, 2},
                                    {"bm_r_pectoralislo", -1.f, 2}, {"bm_stomachupper", 0.f, 3}, {"sec_l_full_breast", 1.f, 4}, {"sec_r_full_breast", -1.f, 4}};
    for (const Of& o : kOf) {
        FrontBone& f = k.front.f[k.front.n];
        f = FrontBone{};
        float r[7];
        f.b.bone = boneIndex(s.obj, o.name), f.b.up = f.b.bone >= 0 ? parentOf(s, f.b.bone) : -1;
        if (f.b.up < 0 || !restOf(s, f.b.up, r)) continue;
        const float back[4] = {-r[0], -r[1], -r[2], r[3]}, ahead[3] = {0, -1, 0};
        rotate(back, ahead, f.ahead), f.side = o.side, f.group = o.group, ++k.front.n;
    }
    static int was = -1;
    if (k.played && was != int(k.front.covered) * 100 + k.front.n) was = int(k.front.covered) * 100 + k.front.n, logf("jacket edges: %d tops worn%s, %d bones: %s", count, over ? ", one to go over" : "", k.front.n, k.front.covered ? "they follow the chest" : "left alone (needs a jacket or open top over another top)");
}
void addBelly(const Skel& s, SkelSet& k, const BellyMove& m, Swing* swing) {
    k.bellyMom = m.mom * 0.01f, k.bellyGrav = m.grav * 0.01f, k.heavy = m.heavy * 0.01f;
    k.nw = 0, k.belly = g_bellyOn ? m.swing * 0.01f : 0.f, k.swing = swing;
    k.hz = 4.2f - 2.4f * m.soft * 0.01f, k.zeta = 0.5f - 0.4f * m.rest * 0.01f;
    if (k.belly <= 0 || !swing) return;
    for (int i = 0; i < 2; ++i) k.anchor[i] = boneIndex(s.obj, i ? "bm_stomach_low" : "bm_stomach"), k.above[i] = parentOf(s, k.anchor[i]);
    if (k.anchor[0] < 0 || k.anchor[1] < 0 || k.above[0] < 0 || k.above[1] < 0) return;
    auto add = [&](int bone, float share, float mix) {
        const int up = parentOf(s, bone);
        if (bone < 0 || up < 0 || k.nw >= kWobs) return;
        Wob& w = k.w[k.nw++];
        w = Wob{};
        w.bone = bone, w.parent = up, w.share = share, w.mix = mix;
    };
    for (const WobBone& b : kWobSkin) add(boneIndex(s.obj, b.name), b.share, b.mix);
    for (const char* name : {"bm_stomach_l_low", "bm_stomach_r_low"}) {  // these hang on the lower belly's and swing with it; only what presses moves them by themselves
        const int bone = boneIndex(s.obj, name), up = bone >= 0 ? parentOf(s, bone) : -1;
        for (int i = 0; i < k.nw; ++i) if (up >= 0 && k.w[i].bone == up) { if (const int had = k.nw; add(bone, 0.f, 0.f), k.nw > had) k.w[had].over = i; break; }
    }
    eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) {
        char text[32];
        float share = 0, mix = 0, lag = 1;
        if (!boneName(list, text, sizeof text) || !garmentName(text)) return;
        for (uint32_t j = 0; j < n && first + j < s.count; ++j)
            if (boneName(list + size_t(j) * 0x50, text, sizeof text) && wobShare(text, share, mix, lag)) { const int had = k.nw; add(int(first + j), share, mix); if (k.nw > had) k.w[had].cloth = true, k.w[had].lag = lag; }
    });
}

// How much of the room behind (g_behind) a garment's bone takes: dresses and skirts all over the butt; trousers at the cheeks only, so their
// waist stays on; a top's hem in between.
float roomOf(const char* s, bool loose) {
    if (!garmentName(s)) return 0;
    const bool top = s[3] == 'U' || s[3] == 'u', low = s[3] == 'L' || s[3] == 'l';
    if (!top && !low) return 0;
    char t[32];
    size_t i = 0;
    for (; s[i] && i + 1 < sizeof t; ++i) t[i] = char(tolower(uint8_t(s[i])));
    t[i] = 0;
    auto has = [&](const char* k) { return strstr(t, k) != nullptr; };
    const float all = loose ? 1.f : top ? 0.7f : 0.5f;
    if (has("thighbutt")) return all;
    if (has("_l_thigh01_cb") || has("_r_thigh01_cb")) return 0.7f * all;
    if (low && !loose) return 0;
    return has("pelvis_lb") || has("pelvis_rb") ? all : has("pelvis_cb") ? 0.7f * all : 0.f;
}
// Which spring a garment's bone lies over (0/1 left/right breast, 2/3 left/right butt; -1 none), and its share: Kerosene's
// Body Shape (followOf), whose bra and thighbutt bones take all of it and the clothes around a little less.
int bobOf(const char* name, float& share) {
    char s[64];
    size_t i = 0;
    for (; name[i] && i + 1 < sizeof s; ++i) s[i] = char(tolower(uint8_t(name[i])));
    s[i] = 0;
    auto has = [&](const char* k) { return strstr(s, k) != nullptr; };
    share = 1.f;
    if (has("gm_bra_l_")) return 0;
    if (has("gm_bra_r_")) return 1;
    if (has("thighbutt")) return has("_l_thighbutt") ? 2 : 3;
    share = 0.6f;
    if (has("spine4_lf") || has("spine5_lf")) return 0;
    if (has("spine4_rf") || has("spine5_rf")) return 1;
    if (has("pelvis_lb") || has("pelvis_rb")) return share = 0.95f, has("pelvis_lb") ? 2 : 3;  // (0.33.8; 0.6 before: the cheeks came through)
    if (has("pelvis_cb")) return share = 0.45f, 2;  // between them: as much of the other (addBobs)
    if (has("_l_thigh01_cb")) return 2;
    if (has("_r_thigh01_cb")) return 3;
    const bool right = has("_r_thigh") || has("_r_upperarm");
    if (has("_l_thigh01") || has("_r_thigh01")) return share = 1.f, right ? 5 : 4;  // trouser legs: as far as the skin below them
    if (has("_l_thigh02") || has("_r_thigh02")) return share = 0.6f, right ? 5 : 4;
    if (has("_l_upperarm0") || has("_r_upperarm0")) return share = has("_cb") ? 1.f : 0.7f, right ? 7 : 6;  // sleeves (0.32.0)
    return -1;
}
// The chest's breathing (0.31.1): the rib cage's skin at the breasts and below (not bm_spine5: the sternum and the collarbones hang on it), and the clothes and necklaces over
// it, which hang on the spine itself. What a bone's own parents already move it by is left out.
void addAir(const Skel& s, SkelSet& k) {
    struct Air { int bone; float a[3]; };
    std::vector<Air> list;
    auto put = [&](int bone, float out, float up, float left) {
        if (bone < 0 || list.size() >= 150) return;
        for (const Air& x : list) if (x.bone == bone) return;
        list.push_back({bone, {out, up, left}});
    };
    static const struct { const char* name; float a[3]; } kBody[] = {
        {"bm_spine4", {1.f, 0.4f, 0}}, {"bm_spine3", {0.6f, 0.35f, 0}}, {"bm_l_spine4", {0.6f, 0.35f, 0.5f}},
        {"bm_r_spine4", {0.6f, 0.35f, -0.5f}}, {"bm_l_spine3", {0.4f, 0.3f, 0.45f}}, {"bm_r_spine3", {0.4f, 0.3f, -0.45f}},
        {"bm_rearspine4", {-0.15f, 0.15f, 0}}};
    for (const auto& b : kBody) put(boneIndex(s.obj, b.name), b.a[0], b.a[1], b.a[2]);
    const size_t body = list.size();
    eachPart(s, [&](uintptr_t, uintptr_t from, uint16_t n, uint32_t first) {
        for (uint32_t j = 0; j < n && first + j < s.count; ++j) {
            char t[32];
            if (!boneName(from + size_t(j) * 0x50, t, sizeof t)) continue;
            for (char* p = t; *p; ++p) *p = char(tolower(uint8_t(*p)));
            const bool lace = strncmp(t, "mh_necklace_", 12) == 0;
            if (!lace && !garmentName(t)) continue;
            float a[3] = {1.f, 0.4f, 0};
            if (strncmp(t, "gm_bra_", 7) == 0) {
                if (strstr(t, "strap")) a[0] = 0.25f, a[1] = 0.1f;  // (up at the collarbone)
            } else {
                const char* at = strstr(t, "_spine");
                const char lvl = at ? at[6] : 0;
                if (lvl < '3' || lvl > '5' || at[7] != '_') continue;
                if (lvl == '5' && (lace || strchr(at + 8, 'b'))) continue;
                if (lvl == '5') a[0] = 0.2f, a[1] = 0.05f;  // a top's upper edge of it: a little, or it would crease
                if (lvl == '3') a[0] = 0.6f, a[1] = 0.35f;
                const char* end = at + 8;
                if (strcmp(end, "l") == 0 || strcmp(end, "r") == 0) a[0] *= 0.65f, a[2] = *end == 'l' ? 0.45f : -0.45f;
                else if (strchr(end, 'b')) a[0] = -0.15f, a[1] *= 0.5f;
            }
            put(int(first + j), a[0], a[1], a[2]);
        }
    });
    int put_ = 0;
    for (const Air& x : list) {
        float a[3] = {x.a[0], x.a[1], x.a[2]};
        int up = parentOf(s, x.bone);
        for (int deep = 0; up >= 0 && deep < 64; ++deep) {
            const Air* over = nullptr;
            for (const Air& y : list) if (y.bone == up) over = &y;
            if (over) { for (int i = 0; i < 3; ++i) a[i] -= over->a[i]; break; }
            const int more = parentOf(s, up);
            if (more == up) break;
            up = more;
        }
        Bob* b = nullptr;
        for (int i = 0; i < k.nb; ++i) if (k.b[i].bone == x.bone) b = &k.b[i];
        if (!b) {
            const int parent = parentOf(s, x.bone);
            if (parent < 0 || k.nb >= kBobs) continue;
            b = &k.b[k.nb++], *b = Bob{}, b->bone = x.bone, b->parent = parent;
        }
        memcpy(b->air, a, sizeof a), ++put_;
    }
    static bool said = false;
    if (!said) said = true, logf("chest breathing: %d bones (%d of the body found)", put_, int(body));
}
// The rings hands rest on (touch.inc): each point in the space of every bone that carries it, and those bones with their parents, up to the skeleton's own.
void bindTouch(const Skel& s, SkelSet& k) {
    arms::TouchRig& t = k.touch;
    t = arms::TouchRig{};
    const int who = k.whom;
    float rest[arms::kTouchBones][7];
    bool ok = true;
    const char* lacks = "";
    auto skinOwn = [&](int bone) {  // one of the skin's or a helper: worked out anew, as the mod writes to it
        char n[32] = {};
        eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t c, uint32_t first) { if (bone >= int(first) && bone < int(first) + c) boneName(list + size_t(bone - int(first)) * 0x50, n, sizeof n); });
        return _strnicmp(n, "BM_", 3) == 0 || _strnicmp(n, "MH_", 3) == 0;
    };
    auto add = [&](auto&& again, int bone) -> int {
        for (int i = 0; i < t.nb; ++i) if (t.bone[i] == bone) return i;
        if (bone < 0) return -1;
        const int up = parentOf(s, bone);
        const bool own = skinOwn(bone);
        const int at = own && up >= 0 && skinOwn(up) ? again(again, up) : -1;
        if (t.nb >= arms::kTouchBones || !restOf(s, bone, rest[t.nb])) return -1;
        t.bone[t.nb] = bone, t.up[t.nb] = at, t.over[t.nb] = own ? up : -1;
        return t.nb++;
    };
    auto point = [&](int r, const float* at, const char* const* names, const float* share, int count, bool right) {
        arms::TouchPoint& p = t.p[r][t.cols[r]++];
        memcpy(p.rest, at, 12);
        float all = 0;
        for (int b = 0; b < count; ++b) {
            if (!(share[b] > 0) || !names[b]) continue;
            std::string name = names[b];
            if (const size_t l = name.find("_l_"); right && l != std::string::npos) name[l + 1] = 'r';
            const int i = add(add, boneIndex(s.obj, name.c_str()));
            if (i < 0) { lacks = names[b]; continue; }
            const float d[3] = {at[0] - rest[i][4], at[1] - rest[i][5], at[2] - rest[i][6]}, back[4] = {-rest[i][0], -rest[i][1], -rest[i][2], rest[i][3]};
            p.bone[p.n] = int8_t(i), p.share[p.n] = share[b], rotate(back, d, p.at[p.n]), all += share[b], ++p.n;
        }
        if (all < 40.f) ok = false;
        else for (int b = 0; b < p.n; ++b) p.share[b] /= all;
    };
    auto named = [&](int r, const arms::TouchAt& q, const char* cloth) {
        const char* names[5]; float share[5];
        for (int b = 0; b < 5; ++b) names[b] = q.by[b].bone, share[b] = q.by[b].share;
        float at[3] = {q.at[0] * 0.001f, q.at[1] * 0.001f, q.at[2] * 0.001f}, g[7];
        if (who == 0) at[0] *= 1.12f, at[1] *= at[1] > 0 ? 1.25f : 1.03f;
        if (const int bone = cloth ? boneIndex(s.obj, cloth) : -1; bone >= 0 && restOf(s, bone, g) && std::fabs(std::fabs(g[4]) - at[0]) < 0.06f && std::fabs(g[5] - at[1]) < 0.06f && std::fabs(g[6] - at[2]) < 0.06f) {
            const float l = std::sqrt(g[4] * g[4] + g[5] * g[5]), in = l > 0.05f ? (l - 0.004f) / l : 1.f;  // (the garment's own place, a little in)
            at[0] = std::fabs(g[4]) * in, at[1] = g[5] * in, at[2] = g[6];
        }
        point(r, at, names, share, 5, false);
        if (q.at[0] > 0) { at[0] = -at[0]; point(r, at, names, share, 5, true); }
    };
    for (int r = 0; r < 2; ++r) for (int c = 0; c < 5; ++c) named(r, arms::kWaist[r][c], arms::kTouchCloth[r][c]);
    for (int r = 0; r + 2 < arms::kTouchRows; ++r) {
        for (int c = 0; c < kRingPoints; ++c)
            for (int side = 0; side < 2; ++side) {
                const RingPoint& q = kRing[who][r][c];
                const char* names[kRingShares]; float share[kRingShares];
                for (int b = 0; b < kRingShares; ++b) names[b] = kRingBone[q.by[b].bone], share[b] = q.by[b].share;
                const float at[3] = {(side ? -0.001f : 0.001f) * q.at[0], 0.001f * q.at[1], 0.001f * q.at[2]};
                point(r + 2, at, names, share, kRingShares, side != 0);
            }
        if (r < 3) named(r + 2, arms::kFront[r], nullptr);
        if (r == 0) named(r + 2, arms::kRear, nullptr);
    }
    t.ok = ok;
    static int told = 0;
    if (told < 3) ++told, logf("hands: the body's surface: %s (%d bones%s%s)", ok ? "found" : "not found, hands go by the clothes' places", t.nb, *lacks ? ", lacks " : "", lacks);
}
void addBobs(const Skel& s, SkelSet& k, const BellyMove& chest, const BellyMove& butt, float limbs, Swing* swing, bool loose, float part, float behindCm = -1) {
    k.nb = 0, k.part = std::min(1.f, std::max(0.f, part)), k.behind = behindCm >= 0 ? behindCm * 0.01f : -1.f;
    k.watch = boneIndex(s.obj, "watch_root"), k.watchOn[0] = boneIndex(s.obj, "watch_l_wrist"), k.watchOn[1] = boneIndex(s.obj, "watch_r_wrist"), k.watchUp = k.watch >= 0 ? parentOf(s, k.watch) : -1;
    if (k.watchOn[0] < 0 && k.watchOn[1] < 0) k.watch = -1;  // (none worn: those two come with it)
    k.feet[0] = boneIndex(s.obj, "skel_l_foot"), k.feet[1] = boneIndex(s.obj, "skel_r_foot");
    k.legs[0] = boneIndex(s.obj, "skel_l_thigh"), k.legs[1] = boneIndex(s.obj, "skel_r_thigh"), k.legs[2] = boneIndex(s.obj, "skel_l_calf"), k.legs[3] = boneIndex(s.obj, "skel_r_calf"), k.legUp = k.legs[0] >= 0 ? parentOf(s, k.legs[0]) : -1;
    // the hips tilt by themselves only where the back does not hang from them
    k.hipUp = k.legUp >= 0 && k.legUp == boneIndex(s.obj, "skel_pelvis") && parentOf(s, boneIndex(s.obj, "skel_spine_root")) == parentOf(s, k.legUp) ? parentOf(s, k.legUp) : -1;
    {   // the back, from the neck down to the pelvis, whatever its bones are called
        const int neck = boneIndex(s.obj, "skel_neck1"), pelvis = boneIndex(s.obj, "skel_pelvis");
        // The back needn't hang from the pelvis: here both hang from a bone above them (0.30.4 looked for the pelvis and found no
        // way). So: up from the neck to the first bone the pelvis hangs from too; what's below that moves the upper body alone.
        int over[24], no = 0, line[24], nl = 0;
        for (int b = pelvis; b >= 0 && no < 24; b = parentOf(s, b)) over[no++] = b;
        int b = neck >= 0 ? parentOf(s, neck) : -1;
        while (b >= 0 && nl < 24 && std::find(over, over + no, b) == over + no) line[nl++] = b, b = parentOf(s, b);
        const bool ok = b >= 0 && no > 0 && nl > 0 && nl < 24;
        for (int i = 0; i < 3 && ok && i < nl; ++i) k.lean[i] = line[nl - 1 - i], k.leanUp[i] = parentOf(s, k.lean[i]);
        if (ok) k.lean[3] = neck, k.leanUp[3] = parentOf(s, neck);
        static bool told = false;
        if (!told) {
            told = true;
            char names[96] = {};
            eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) {
                char text[32];
                for (int i = 0; i < 3; ++i)
                    if (k.lean[i] >= int(first) && k.lean[i] < int(first + n) && boneName(list + size_t(k.lean[i] - first) * 0x50, text, sizeof text))
                        strncat_s(names, sizeof names, " ", _TRUNCATE), strncat_s(names, sizeof names, text, _TRUNCATE);
            });
            logf("limp: %s (feet %d %d, %d bones of the back, leaning:%s)", ok ? "the body can lean" : "the back was not found: no lean", k.feet[0], k.feet[1], nl, names);
        }
    }
    for (int i = 0; i < 2; ++i) {  // gestures: the arms' bones, and the places hands go to: a top's bones, else trousers', else the skin's
        static const char* const kArm[10] = {"skel_%c_clavicle", "skel_%c_upperarm", "skel_%c_forearm", "skel_%c_hand", "rb_%c_wrist01", "rb_%c_wrist02", "rb_%c_wrist03", "rb_%c_shoulder01", "rb_%c_shoulder02", "rb_%c_shoulder03"};
        static const char* const kSpot[4][4] = {{"gm_u01_c_spine0_cf", "gm_l01_c_spine0_cf", "bm_stomach", "bm_stomach_low"}, {"gm_u01_c_spine0_%cf", "gm_l01_c_spine0_%cf", "bm_%c_spine0", "bm_stomach_%c_low"},
                                                {"gm_u01_c_pelvis_%cf", "gm_l01_c_pelvis_%cf", "bm_stomach_%c_low", "bm_%c_spine0"}, {"gm_u01_c_spine0_%cb", "gm_l01_c_spine0_%cb", "bm_%c_spine0", ""}};
        const char c = i == 0 ? 'l' : 'r';
        char name[40];
        for (int j = 0; j < 10; ++j) snprintf(name, sizeof name, kArm[j], c), k.armBone[i][j] = k.played ? boneIndex(s.obj, name) : -1;
        for (int j = 0; j < 4; ++j) {
            k.armSpot[i][j] = -1;
            for (int t = 0; t < 4 && k.played && k.armSpot[i][j] < 0; ++t)
                if (kSpot[j][t][0]) snprintf(name, sizeof name, kSpot[j][t], c), k.armSpot[i][j] = boneIndex(s.obj, name), k.armOff[j] = t < 2 ? 0.f : j == 3 ? 0.10f : 0.03f;
        }
    }
    if (k.played) bindTouch(s, k);
    for (int i = 0; i < 2; ++i) {  // the fingers: how they are at rest, and which way they bend, from the bones' own rest
        char name[32];
        const char c = i == 0 ? 'l' : 'r';
        float hand[7], agree = 1.f;
        bool ok = k.played && k.armBone[i][3] >= 0 && restOf(s, k.armBone[i][3], hand);
        for (int j = 0; j < kFingers; ++j) {
            snprintf(name, sizeof name, "skel_%c_finger%d%d", c, j / 3, j / 3 == 0 ? j % 3 : j % 3 + 1);  // (a finger's first bone lies in the palm: left alone)
            const int bone = k.fingerBone[i][j] = ok ? boneIndex(s.obj, name) : -1, up = bone >= 0 ? parentOf(s, bone) : -1;
            float r[7], p[7], x[3], x0[3], n[3], ax[3], l[3];
            ok = ok && bone >= 0 && restOf(s, bone, r) && up >= 0 && restOf(s, up, p) && unit(r) && unit(p);
            if (!ok) break;
            const float ex[3] = {1, 0, 0}, palm[3] = {0, 0, i == 0 ? 1.f : -1.f}, back[4] = {-r[0], -r[1], -r[2], r[3]}, pb[4] = {-p[0], -p[1], -p[2], p[3]};
            rotate(r, ex, x), rotate(p, ex, x0), rotate(hand, palm, n);
            if (j < 3) ax[0] = ax[1] = 0, ax[2] = -1.f, memcpy(k.fingerAxis[i][j], ax, 12);  // the thumb bends across: about its own axis
            else {
                arms::cross(x, n, ax);
                ok = arms::norm(ax);
                rotate(back, ax, l), memcpy(k.fingerAxis[i][j], l, 12), agree = std::min(agree, -l[2]);
            }
            float o[3];  // towards the thumb
            const float thumb[3] = {0, 1, 0};
            rotate(hand, thumb, o), arms::cross(x, o, l), ok = ok && arms::norm(l);
            rotate(back, l, k.fingerOut[i][j]);
            float cr[3];
            if (j % 3 == 0) k.fingerBent[i][j] = std::asin(std::min(1.f, std::max(-1.f, arms::dot(x, n))));
            else arms::cross(x0, x, cr), k.fingerBent[i][j] = std::atan2(arms::dot(cr, ax), arms::dot(x0, x));
            quatMul(pb, r, k.fingerRest[i][j]), arms::one(k.fingerRest[i][j]);
            ok = ok && std::isfinite(k.fingerBent[i][j]) && std::fabs(k.fingerBent[i][j]) < 1.2f;
        }
        k.fingers[i] = ok;
        static int told = 0;
        if (k.played && told < 4) ++told, logf("fingers, %s: %s; bent at rest %.0f %.0f %.0f deg (middle finger), axes agree %.2f", i ? "right" : "left", ok ? "found" : "left to the game", k.fingerBent[i][6] / kDeg, k.fingerBent[i][7] / kDeg, k.fingerBent[i][8] / kDeg, agree);
    }
    if (k.played) {
        static int told = -1;
        int have = 0;
        for (int i = 0; i < 2; ++i) { for (int b : k.armBone[i]) have += b >= 0; for (int b : k.armSpot[i]) have += 100 * (b >= 0); }
        if (told != have) told = have, logf("gestures: %d of 20 arm bones, %d of 8 places for hands", have % 100, have / 100);
    }
    const BellyMove* m[2] = {&chest, &butt};
    for (int g = 0; g < 2; ++g) {
        k.bAmt[g] = g_bellyOn ? m[g]->swing * 0.01f : 0.f;
        k.bHz[g] = 6.0f - 3.5f * m[g]->soft * 0.01f, k.bZeta[g] = 0.45f - 0.37f * m[g]->rest * 0.01f;
    }
    k.bAmt[2] = k.bAmt[3] = g_bellyOn ? limbs : 0.f;
    k.head = boneIndex(s.obj, "skel_head");
    if (float h[7]; k.head >= 0 && restOf(s, k.head, h) && unit(h)) memcpy(k.headRest, h, sizeof h); else k.headRest[3] = 9.f;
    k.jaw = boneIndex(s.obj, "FB_Jaw"), k.jawUp = boneIndex(s.obj, "FB_Root");
    k.torso[0] = boneIndex(s.obj, "skel_pelvis"), k.torso[1] = boneIndex(s.obj, "skel_neck1");  // (the belly goes by them too)
    if ((k.bAmt[0] <= 0 && k.bAmt[1] <= 0 && limbs <= 0 && !k.life) || !swing) return;
    k.swing = swing;
    static const char* const kAnchor[kSprings] = {"sec_l_full_breast", "sec_r_full_breast", "bm_l_butt", "bm_r_butt", "bm_l_thigh", "bm_r_thigh", "bm_l_tricep", "bm_r_tricep"};
    auto taken = [&](int bone) {
        for (int i = 0; i < k.nw; ++i) if (k.w[i].bone == bone) return true;  // the belly's already
        for (int i = 0; i < k.nb; ++i) if (k.b[i].bone == bone) return true;
        return false;
    };
    auto add = [&](int bone, int spring, float share) {
        const int up = parentOf(s, bone);
        if (bone < 0 || up < 0 || k.nb >= kBobs || k.bAmt[spring / 2] <= 0 || taken(bone)) return;
        Bob& b = k.b[k.nb++];
        b = Bob{};
        b.bone = bone, b.parent = up, b.spring = spring, b.share = share;
    };
    for (int i = 0; i < kSprings; ++i) {
        k.bAnchor[i] = boneIndex(s.obj, kAnchor[i]), k.bAbove[i] = k.bAnchor[i] >= 0 ? parentOf(s, k.bAnchor[i]) : -1;
        if (k.bAbove[i] >= 0) add(k.bAnchor[i], i, 1.f);
    }
    static const struct { const char* name; int spring; float share; } kAround[] = {{"bm_l_quadriceps", 4, 0.6f}, {"bm_r_quadriceps", 5, 0.6f},  // (thighinner hangs on the thigh's and goes along)
        {"bm_l_hamstrings", 4, 0.6f}, {"bm_r_hamstrings", 5, 0.6f}, {"bm_l_bicep", 6, 0.6f}, {"bm_r_bicep", 7, 0.6f},
        {"bm_l_upperarmlo", 6, 0.7f}, {"bm_r_upperarmlo", 7, 0.7f}, {"bm_l_upperarm", 6, 0.5f}, {"bm_r_upperarm", 7, 0.5f}};
    for (const auto& a : kAround)
        if (k.bAbove[a.spring] >= 0) add(boneIndex(s.obj, a.name), a.spring, a.share);
    int behindBones = 0;
    eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) {
        char text[32];
        float share = 0;
        if (!boneName(list, text, sizeof text) || !garmentName(text)) return;
        for (uint32_t j = 0; j < n && first + j < s.count; ++j)
            if (boneName(list + size_t(j) * 0x50, text, sizeof text)) {
                int sp = bobOf(text, share);
                // (0.73.3) Room Behind by place as well as by name: the butt's furthest point back, and an arc around it fading out. Before, only the
                // bones named for the pelvis and the thigh-butt took it, and a long top or robe has only the pelvis ones: the top of the butt alone moved.
                float tip = 0, x = 0;
                if (sp < 0 || (sp >= 2 && sp <= 5))
                    if (float o7[7]; restOf(s, int(first + j), o7) && o7[5] > 0.02f) {
                        x = o7[4];
                        const float dx = (std::fabs(o7[4]) - 0.08f) / 0.11f, dy = (o7[5] - 0.10f) / 0.10f, dz = (o7[6] + 0.17f) / 0.10f;  // (0.73.7: the tip, lower; the top of the butt gets little)
                        tip = std::exp(-(dx * dx + dy * dy + dz * dz));
                        if (tip < 0.08f) tip = 0;
                    }
                if (sp < 0 && tip > 0) sp = x >= 0 ? 2 : 3, share = 0.5f + 0.4f * tip;
                const int had = k.nb;
                if (sp >= 0) add(int(first + j), sp, share);
                if (k.nb > had && (sp == 2 || sp == 3 || ((sp == 4 || sp == 5) && tip > 0))) {  // (0.73.7: the backs of the thighs' bones too, by place)
                    k.b[had].room = std::max(roomOf(text, loose), tip * (loose ? 1.f : 0.5f)) * (0.5f + 0.5f * part), behindBones += k.b[had].room > 0;
                    if (tip > 0 && std::fabs(x) < 0.02f && k.bAbove[3] >= 0 && k.b[had].also < 0) k.b[had].also = 3, k.b[had].alsoShare = 0.45f;  // (the middle: both sides)
                }
                if (k.nb > had && sp == 2 && (strstr(text, "Pelvis_CB") || strstr(text, "pelvis_cb")) && k.bAbove[3] >= 0) k.b[had].also = 3, k.b[had].alsoShare = 0.45f;
                // the back of a trouser leg lies over both: the butt's share and the thigh's
                if (k.nb > had && (sp == 2 || sp == 3) && k.bAmt[2] > 0 && k.bAbove[sp + 2] >= 0 && (strstr(text, "Thigh01_CB") || strstr(text, "thigh01_cb")))
                    k.b[had].share = 0.6f, k.b[had].also = sp + 2, k.b[had].alsoShare = 0.8f;
            }
    });
    if (static int told = -1; k.played && told != behindBones * 2 + loose) told = behindBones * 2 + loose, logf("clothes behind: %d bones over the butt%s", behindBones, loose ? " (a dress or skirt)" : "");
    if (!k.npc) {   // what spreads on a seat (0.38.0): butt and thighs as they swing, and the sides of the hips, which don't
        for (int i = 0; i < k.nb; ++i) if (k.b[i].spring / 2 == 1 || k.b[i].spring / 2 == 2) k.b[i].seat = std::min(1.f, k.b[i].share + (k.b[i].also >= 0 ? 0.45f : 0.f));
        auto only = [&](int bone, int spring, float share) {
            const int up = parentOf(s, bone);
            if (bone < 0 || up < 0 || k.nb >= kBobs) return;
            for (int i = 0; i < k.nb; ++i) if (k.b[i].bone == bone) return;
            Bob& b = k.b[k.nb++];
            b = Bob{}, b.bone = bone, b.parent = up, b.spring = spring, b.seat = share;
        };
        only(boneIndex(s.obj, "mh_l_hipside"), 2, 0.7f), only(boneIndex(s.obj, "mh_r_hipside"), 3, 0.7f);
        eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) {
            char t[32];
            if (!boneName(list, t, sizeof t) || !garmentName(t)) return;
            for (uint32_t j = 0; j < n && first + j < s.count; ++j) {
                if (!boneName(list + size_t(j) * 0x50, t, sizeof t)) continue;
                const size_t l = strlen(t);
                if (l > 9 && (_stricmp(t + l - 9, "_Pelvis_L") == 0 || _stricmp(t + l - 9, "_Pelvis_R") == 0)) only(int(first + j), t[l - 1] == 'L' || t[l - 1] == 'l' ? 2 : 3, 0.7f);
            }
        });
        // one that hangs on another that spreads goes along already
        for (int i = 0; i < k.nb; ++i)
            for (int up = k.b[i].parent, deep = 0; up >= 0 && deep < 12; up = parentOf(s, up), ++deep)
                for (int j = 0; j < k.nb; ++j) if (j != i && k.b[j].bone == up && (k.b[j].spring / 2 == 1 || k.b[j].spring / 2 == 2) && k.b[j].parent >= 0) k.b[i].seat = 0;
    }
    if (k.played && k.touch.ok) {  // where the skin of each bone lies, from the points it carries (press.inc)
        auto middle = [&](int bone, float* mid) {
            float all = 0, sum[3] = {};
            for (int r = 0; r < arms::kTouchRows; ++r) for (int c = 0; c < k.touch.cols[r]; ++c) {
                const arms::TouchPoint& p = k.touch.p[r][c];
                for (int b = 0; b < p.n; ++b) if (k.touch.bone[p.bone[b]] == bone) { const float w = p.share[b] * p.share[b]; all += w; for (int a = 0; a < 3; ++a) sum[a] += p.at[b][a] * w; }
            }
            for (int a = 0; a < 3; ++a) mid[a] = all > 0.02f ? sum[a] / all : 0.f;
        };
        auto under = [&](int bone, arms::TouchNear& o) {  // the four points of the skin nearest to a garment's bone, the nearer the more
            float g[7], far2[4] = {9, 9, 9, 9}, all = 0;
            o = arms::TouchNear{};
            if (!restOf(s, bone, g)) return;
            for (int r = 0; r < arms::kTouchRows; ++r) for (int c = 0; c < k.touch.cols[r]; ++c) {
                const float* p = k.touch.p[r][c].rest;
                float d = (p[0] - g[4]) * (p[0] - g[4]) + (p[1] - g[5]) * (p[1] - g[5]) + (p[2] - g[6]) * (p[2] - g[6]);
                int rr = r, cc = c;
                for (int j = 0; j < 4; ++j) if (d < far2[j]) { std::swap(d, far2[j]); const int r2 = o.row[j], c2 = o.col[j]; o.row[j] = int8_t(rr), o.col[j] = int8_t(cc), rr = r2, cc = c2; }
            }
            if (far2[0] > 0.16f * 0.16f) return;
            for (int j = 0; j < 4; ++j) o.share[j] = 1.f / (far2[j] + 0.0004f), all += o.share[j];
            for (float& q : o.share) q /= all;
            o.n = 4;
        };
        auto ofSkin = [&](int bone) { for (int i = 0; i < k.touch.nb; ++i) if (k.touch.bone[i] == bone) return true; return false; };
        for (int i = 0; i < k.nw; ++i) {
            Wob& w = k.w[i];
            if (ofSkin(w.bone)) middle(w.bone, w.mid), w.press = w.over >= 0 || w.share > 0.8f ? 1.f : w.mix >= 1.f ? 0.75f : 0.85f;
            else under(w.bone, w.skin);
        }
        for (int i = 0; i < k.nb; ++i) if (k.b[i].spring / 2 == 1) { if (ofSkin(k.b[i].bone)) middle(k.b[i].bone, k.b[i].mid); else under(k.b[i].bone, k.b[i].skin); }
    }
    if (k.life) addAir(s, k);
    // what hangs on a bone we make larger swings that much further: taken back, or the clothes over it stay behind
    for (int i = 0; i < k.nb; ++i)
        for (int j = 0; j < k.nx; ++j)
            if (k.x[j].bone == k.b[i].parent && k.x[j].larger) for (int a = 0; a < 3; ++a) k.b[i].less[a] = 1.f / std::max(0.3f, 1.f + k.x[j].ds[a]);
    k.mom = chest.mom * 0.01f, k.grav = chest.grav * 0.01f, k.sway = chest.sway * 0.01f;
    {   // a rounder breast is a firmer one: it hangs and drags less (0.36.0)
        float ball = 0;
        for (int i = 0; i < k.nx; ++i) ball = std::max(ball, k.x[i].ball);
        k.grav *= 1.f - 0.5f * ball, k.mom *= 1.f - 0.25f * ball;
    }
    static bool said = false;
    if (!said) said = true, logf("soft body: %d bones (anchors: chest %d %d, butt %d %d, thighs %d %d, arms %d %d)", k.nb, k.bAnchor[0], k.bAnchor[1], k.bAnchor[2], k.bAnchor[3], k.bAnchor[4], k.bAnchor[5], k.bAnchor[6], k.bAnchor[7]);
}

bool g_on = true;
std::map<uintptr_t, float> g_love;      // per ped: the love handles its clothes take back, percent
float loveOf(uintptr_t ped) {
    auto it = g_love.find(ped);
    return it != g_love.end() ? it->second * 0.01f : 0.f;
}
const char* wornName(int layer);
Dressed g_dressed;                      // what the menu shows: the wardrobe's double when there is one, else the played ped
std::string g_said[2];                  // per character
float g_want[3] = {-1.f, 0.f, 0.f};            // what's bound now: {g_version, shoulder width cm, arms out degrees}
struct Want { uintptr_t ped; int who, stage; };  // a ped to dress; the played one first, then its twins, then the other character
// What a set was bound to: a skeleton is the same object while clothes stream in (a load, a change of clothes), but
// its bone count grows, so the count is part of it; and every few seconds it's bound again anyway (cheap).
struct Bound {
    uintptr_t ped, skel;
    int slots;  // not compared: they change with the light skeleton, and everything is bound by bone
    uint32_t count;
    uint64_t sig;
    int who, stage;
    bool operator==(const Bound& o) const { return who == o.who && stage == o.stage && ped == o.ped && skel == o.skel && count == o.count && sig == o.sig; }
};
std::vector<Bound> g_bound;
double g_retired[3] = {-1, -1, -1};  // when each set stopped being the one in use
double g_checkAt = 0, g_bindAt = -1, g_refreshAt = 0, g_sayAt = -1, g_settleUntil = 0;
bool g_saidFault = false;

void unbind() {
    if (Set* was = g_live.exchange(nullptr)) g_retired[was - g_sets] = g_now;
    g_bound.clear();
    g_want[0] = -1, g_want[1] = g_want[2] = 0;
    g_said[0].clear(), g_said[1].clear();
    g_dressed = {};
    g_love.clear();
    g_moved.store(0.f), g_sunk.store(0.f);
    g_sayAt = -1;
}
const char* wornName(int layer) { return g_dressed.owner[layer].c_str(); }
// Those at a stage of the game's own (or off): nothing.
#include "cloth_tick.inc"
#include "tight.inc"  // (0.73.41) Room in Clothes on the vertices of clothes hung on the skin's bones
void tick(std::vector<Want> peds) {
    if (g_fault.load()) {
        if (!g_saidFault) g_saidFault = true, logf("clothes: a fault while posing: clothes size and shoulder width are off until restart");
        return unbind();
    }
    if (const double at = g_brAskAt.load(); at >= 0 && g_now - at > 3.0) {  // (0.73.28) the breasts' upper and lower bones, 3 s after what the mod asks changed
        g_brAskAt.store(-1);
        static const char* const kN[4] = {"left upper", "left lower", "right upper", "right lower"};
        for (int j = 0; j < 4; ++j) {
            const uint32_t n = g_brPoses[j].exchange(0);
            float g[6], o[6];
            for (int a = 0; a < 6; ++a) g[a] = g_brGame[j][a].load(), o[a] = g_brOurs[j][a].load();
            if (!n) { logf("breast parts, %s (bone %d): not in the poses (the mod writes nothing there)", kN[j], g_brBone[j].load()); continue; }
            logf("breast parts, %s (bone %d), the last pose: the game's place %.1f/%.1f/%.1f mm size %.3f/%.3f/%.3f; ours place %.1f/%.1f/%.1f mm size %.3f/%.3f/%.3f (%u poses in 3 s)", kN[j], g_brBone[j].load(),
                 g[0] * 1000.f, g[1] * 1000.f, g[2] * 1000.f, g[3], g[4], g[5], o[0] * 1000.f, o[1] * 1000.f, o[2] * 1000.f, o[3], o[4], o[5], n);
        }
    }
    float want[3] = {};
    const int played = g_pedWho;
    want[0] = float(g_version) + (played >= 0 ? 0.5f * partFor(played, bodyStage(played)) + 0.25f * g_past.load() : 0.f);  // (the body between two sizes: bound again for each small step)
    for (const Want& w : peds)
        if (w.who == played && w.stage > kVanillaMax) want[1] = stageShoulder(w.who, w.stage), want[2] = stageArmsOut(w.who, w.stage);
    peds.erase(std::remove_if(peds.begin(), peds.end(), [](const Want& w) { return w.who < 0 || w.stage <= kVanillaMax; }), peds.end());
    if (!g_on || peds.empty()) return unbind();
    if (!g_why.empty()) return;
    if (!g_hook || !g_hook->installed || g_hook->cb != reinterpret_cast<void*>(&poseCb)) {
        if (g_now < g_retryAt) return;
        const std::string why = install();
        if (!why.empty()) {
            if (++g_tries < 4 && why.find("stayed inside") != std::string::npos) {
                g_retryAt = g_now + 5.0;
                return;
            }
            g_why = why;
            logAlways("clothes size and shoulder width can't run: %s", why.c_str());
            return;
        }
    }
    bool again = memcmp(want, g_want, sizeof want) != 0;
    // Other clothes are other bones, and until they are bound nothing of ours is on the body: seen at once (0.34.2; up to a quarter of a second
    // before, and the body jumped to the game's shape and back).
    bool dressed = false;
    for (const Bound& b : g_bound) {
        uint32_t parts = 0, count = 0;
        uint64_t part[48] = {};
        if (!rd(b.skel + 0x14, parts) || parts == 0 || parts > 48 || !rd(b.skel + 0x1D4, count) || !peek(b.skel + 0x18, part, parts * 8)) continue;
        dressed = dressed || count != b.count || partsSig(part, parts) != b.sig;
    }
    bool fresh = false;  // somebody not bound yet: the wardrobe's double
    static double freshAt = 0;
    for (const Want& p : peds) {
        bool known = false;
        for (const Bound& b : g_bound) known = known || b.ped == p.ped;
        fresh = fresh || !known;
    }
    if (fresh && g_now < freshAt) fresh = false;
    if (fresh) freshAt = g_now + 0.05;
    if (dressed || fresh) g_dressedUntil = g_now + 4.0;
    if (dressed) g_twinScanAt = std::min(g_twinScanAt, g_now);
    if (g_now >= g_checkAt || again || dressed || fresh) {  // a skeleton changes with a load, a model change, other clothes
        g_checkAt = g_now + 0.25;
        // (0.71.4) how long each step of binding takes, for the log when it's slow (it was 13 ms every 45 s)
        enum { kOpen, kWorn, kGarm, kLife, kBelly, kShape, kSpan, kBobs, kKeep, kSteps };
        static const char* const kStep[kSteps] = {"skeletons", "what they wear", "garments and skin", "body movement", "belly", "shape", "span and front", "bobs", "carried over"};
        double took[kSteps] = {};
        double mark = realNow();
        const double began = mark;
        ++g_restEpoch;  // (0.73.79) the rest places read afresh for this binding
        auto lap = [&](int i) { const double n = realNow(); took[i] += n - mark; mark = n; };
        std::vector<Bound> now;
        for (const Want& p : peds) {
            Skel s;
            if (now.size() < size_t(kSkels) && openSkel(p.ped, s)) now.push_back({p.ped, s.obj, s.n, s.count, s.sig, p.who, p.stage});
        }
        lap(kOpen);
        if (now != g_bound) again = true;
        static int muscle[2] = {-1, -1};  // (the arms' gap goes by it)
        for (int w = 0; w < 2; ++w) if (muscle[w] != g_st[w].muscle) muscle[w] = g_st[w].muscle, again = true;
        const bool changed = again;
        // Bound again anyway now and then: every 3 s for a while after a change (clothes come in late, and what they are is
        // known later still), then every 15 s (0.30.8; every 3 s before).
        if (again) g_settleUntil = g_now + 12.0;
        if (g_now >= g_refreshAt) again = true;
        if (again) g_refreshAt = g_now + (g_now < g_settleUntil ? 3.0 : 45.0);
        if (!again) return;
        // (0.71.4) Only the 45 s look again, nothing changed and what each wears the same as when bound: nothing to read again.
        static uint64_t wornSig = 0;
        static int skipped = 0, bindN = 0;
        uint64_t sig = 1469598103934665603ull;
        for (const Bound& b : now) {
            sig = (sig ^ b.ped) * 1099511628211ull;
            for (const WornItem& w : wornBy(b.ped)) sig = (sig ^ (uint64_t(w.item) << 32 | w.cat)) * 1099511628211ull;
        }
        lap(kWorn);
        if (!changed && !dressed && !fresh && !g_halfBuilt && g_now >= g_settleUntil && sig == wornSig) { ++skipped; return; }
        if (g_now - g_retired[g_next] < 0.1) return;  // a set a pose thread may still read is never the one refilled
        // what she wears is known a little later than its bones; and a skeleton read too early is read again
        if (dressed || fresh) g_refreshAt = g_now + 0.3;
        g_halfBuilt = false;
        const double gone = g_bindAt;
        g_bindAt = g_now;
        Set* live = g_live.load();
        Set* S = &g_sets[g_next];
        g_next = (g_next + 1) % 3;
        S->wide = false, S->ns = 0;
        int ents = 0;
        g_love.clear();
        Dressed dress[2];  // per character: the last of its peds (the played one's double, when there is one)
        int stages[2] = {-1, -1};
        g_dressed = {};
        std::vector<uintptr_t> skels;  // those in use: bound before or now
        for (const Bound& b : now) skels.push_back(b.skel);
        if (live)
            for (int i = 0; i < live->ns; ++i) skels.push_back(live->s[i].skel);
        for (auto& pk : now) {
            Skel s;
            if (!openSkel(pk.ped, s)) continue;
            SkelSet& k = S->s[S->ns++];
            k.skel = s.obj, k.sig = s.sig, k.count = s.count, k.n = 0, k.rig = 0;
            rd(s.obj + 0x1D0, k.rig);
            uintptr_t before = 0;
            for (const Bound& b : g_bound) if (b.ped == pk.ped && b.skel != s.obj) before = b.skel;
            k.shoulder = stageShoulder(pk.who, pk.stage) * 0.01f, k.turn = stageArmsOut(pk.who, pk.stage) * kDeg;
            addHips(s, k, g_hipsOn ? stageHips(pk.who, pk.stage) : kNoGap, pk.who);
            S->wide = S->wide || k.shoulder != 0 || k.turn > 0 || k.gap > kNoGap;
            if (k.shoulder != 0 || k.turn > 0 || k.gap > kNoGap)
                for (const char* b : {"skel_l_upperarm", "skel_r_upperarm"}) {
                    const int bone = boneIndex(s.obj, b);
                    float r[12] = {};
                    eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) {
                        if (bone >= int(first) && bone < int(first + n)) peek(list + size_t(bone - first) * 0x50, r, sizeof r);
                    });
                    if (bone < 0 || r[4] == 0) continue;
                    Ent& e = k.e[k.n++];
                    e = Ent{};
                    e.arm = true, e.bone = bone, e.side = b[5] == 'l' ? 1.f : -1.f, e.fore = boneIndex(s.obj, b[5] == 'l' ? "skel_l_forearm" : "skel_r_forearm");
                    memcpy(e.t0, r + 4, 12);
                }
            lap(kOpen);
            Dressed& d = dress[pk.who];
            d = dressedAs(s, wornBy(pk.ped), pk.ped);
            stages[pk.who] = pk.stage;
            if (pk.who == played) g_dressed = d;  // the Clothes page
            if (d.love > 0) g_love[pk.ped] = d.love;
            lap(kWorn);
            addGarments(s, d, k), addSkin(s, d, k);
            if (k.shoulder != 0) addShoulders(s, k);
            lap(kGarm);
            // The played body alone, not a double of it (0.34.3): the lean, the steps, the breath and the body's movement are kept once. With the
            // wardrobe's or a scene's double posed in turn with her, one body's feet were taken for the other's and the torso shook.
            k.played = pk.who == played && pk.ped == g_main.ped;
            if (const uintptr_t fp = cloth::g_folPed.load(); fp) k.fol = pk.ped == fp;  // (0.73.46) the wardrobe's double: the follow works on the body shown
            else k.fol = k.played;
            k.life = pk.who == played ? lifeOf(s.obj, pk.ped, skels) : nullptr;
            lap(kLife);
            addBelly(s, k, stageBelly(pk.who, pk.stage), swingOf(s.obj, skels, before));
            lap(kBelly);
            {
                const bool roomy = pk.stage > kVanillaMax && g_body[pk.who].s.ok;
                const room::Each more = roomy ? roomsFor(g_body[pk.who].s.room, d.owner) : room::Each{};
                RoomsBy by = roomy ? roomsByGarment(d.owner, d.others, d.worn) : RoomsBy{};
                // (0.73.89) a vest without values of its own takes the general ones, never its layer's: since 0.73.85 the shirt under it owns the
                // top layer, so the shirt's own values reached the vest too (it hangs on the skin's bones, moved by its vertices with its layer's
                // values). The user: "the top detects the shirt, but the sliders still change the vest, not the shirt underneath".
                if (roomy && !d.vest.empty()) {
                    const std::string vg = garmentOf(d.vest);
                    bool had = false;
                    for (const auto& e : by) had = had || e.first == vg;
                    if (!had) {
                        room::Vals v = g_body[pk.who].s.room;
                        if (const int tip = room::tipRow(); tip >= 0) v[size_t(tip)] = 0.f;  // a vest doesn't follow the butt
                        by.emplace_back(vg, v);
                    }
                }
                addShape(s, k, stageShape(pk.who, pk.stage), pk.who, k.swing, more, by);
                if (k.played) tight::want(s, more, by, d.bare);  // (0.73.41) the same values, on the vertices of clothes hung on the skin's bones (0.73.60: and those with no part)
            }
            if (pk.who == played && g_listAsk.exchange(false)) listDrawn(s, pk.ped, &k);  // (0.73.8: after the shape, for Butt Follow's bones)
            if (k.played) {  // (0.73.8) Butt Follow, once per outfit: how many bones follow; the skin's furthest out a few seconds later (tick)
                int nb[LAYERS] = {}, pc = 0;
                float most[LAYERS] = {};
                for (int i = 0; i < k.nx; ++i)
                    if (const Shp& e = k.x[i]; e.bt > 0 && e.nf) {
                        char t[32] = {};
                        eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) { if (e.bone >= int(first) && e.bone < int(first) + n) boneName(list + size_t(e.bone - int(first)) * 0x50, t, sizeof t); });
                        const int l = t[0] ? layerOf(t) : TOP;
                        ++nb[l], most[l] = std::max(most[l], e.bt);
                    }
                char line[200];
                snprintf(line, sizeof line, "top %d bones (%.0f %%), bottoms %d (%.0f %%); worn: %s / %s", nb[TOP], most[TOP] * 100.f, nb[BOTTOM], most[BOTTOM] * 100.f,
                         d.owner[TOP].empty() ? "-" : garmentOf(d.owner[TOP]).c_str(), d.owner[BOTTOM].empty() ? "-" : garmentOf(d.owner[BOTTOM]).c_str());
                for (int i = 0; i < k.nx; ++i)
                    if (const Shp& e = k.x[i]; e.pn >= 0 && e.pn < 64) {
                        char t[32] = {};
                        eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t first) { if (e.bone >= int(first) && e.bone < int(first) + n) boneName(list + size_t(e.bone - int(first)) * 0x50, t, sizeof t); });
                        snprintf(g_probeNames[e.pn], sizeof g_probeNames[e.pn], "%s", t[0] ? t : "?"), pc = std::max(pc, e.pn + 1);
                    }
                g_probeN.store(pc);
                if (line != g_buttSaid) g_buttSaid = line, g_buttLogAt = g_now + 3.0, g_buttSkin.store(0.f), g_buttOut.store(0.f);
            }
            if (k.fol && cloth::wanted()) followList(s, k);  // (0.73.13) Cloth Follows Body's (0.73.46: on the body it works on)
            else k.follow.n = 0;
            if (k.played && cloth::wanted()) clothList(s, k);  // (0.73.12) the cloth probe's bones
            else k.cloth.n = 0;
            lap(kShape);
            addSpan(s, k, pk.who == LUCIA && pk.stage > kVanillaMax && g_body[pk.who].s.ok ? partFor(pk.who, pk.stage) : 0.f);
            addFront(s, k, wornBy(pk.ped));
            bool loose = false;
            for (int l : {int(TOP), int(BOTTOM)})
                for (const char* p : {"dress", "shirtdress", "skirt", "towel", "jacketrobe", "robe"}) loose = loose || starts(kindOf(d.owner[l]), p);  // (0.73.1: robes too)
            k.whom = pk.who == JASON ? 0 : 1;
            lap(kSpan);
            addBobs(s, k, stagePhys(pk.who, pk.stage, &ShapeFile::chest), stagePhys(pk.who, pk.stage, &ShapeFile::butt), stageLimbs(pk.who, pk.stage), swingOf(s.obj, skels), loose, partOf(pk.stage),
                    std::max(d.has[TOP] ? d.fit[TOP].behind : -1.f, d.has[BOTTOM] ? d.fit[BOTTOM].behind : -1.f));  // (0.73.3: the garment's own Room Behind)
            lap(kBobs);
            if (live)  // what the pose threads saw so far stays (a bone that isn't set again holds our last value)
                for (int i = 0; i < live->ns; ++i) {
                    const SkelSet& o = live->s[i];
                    if (o.skel != k.skel) continue;
                    // other clothes: the body's own bones keep their numbers, the clothes' don't. (A Keep only ever gives back a place that
                    // is exactly the one we wrote.)
                    const int same = o.sig == k.sig && o.count == k.count ? 4097 : int(std::min(o.rig, k.rig));
                    static int16_t at[4097];  // (a skeleton has no more bones: openSkel)
                    memset(at, 0xFF, sizeof at);
                    for (int j = 0; j < o.n; ++j) if (o.e[j].bone < same) at[o.e[j].bone] = int16_t(j);
                    for (int j = 0; j < k.n; ++j)
                        if (const int f = at[k.e[j].bone]; f >= 0) k.e[j].t = o.e[f].t, k.e[j].s = o.e[f].s;
                    for (int j = 0; j < k.nx; ++j)
                        for (int f = 0; f < o.nx; ++f)
                            if (o.x[f].bone == k.x[j].bone && o.x[f].bone < same) {
                                Shp &a = k.x[j];
                                const Shp& b = o.x[f];
                                a.t = b.t, a.s = b.s, a.qseen = b.qseen, memcpy(a.qb, b.qb, 16), memcpy(a.ql, b.ql, 16);
                                if (a.nf && b.nf && (a.bt > 0) == (b.bt > 0)) a.cov = b.cov;  // (0.73.8: how far out over the belly or the butt, kept: bound again, no jump back)
                                break;
                            }
                    for (int j = 0; j < k.join.n && j < o.join.n; ++j) for (int q = 0; q < 3; ++q)
                        if (k.join.j[j].b[q].bone >= 0 && k.join.j[j].b[q].bone == o.join.j[j].b[q].bone && k.join.j[j].b[q].bone < same) k.join.j[j].b[q].t = o.join.j[j].b[q].t;
                    for (int l = 0; l < 3; ++l) for (int v = 0; v < 3; ++v) for (int e = 0; e < 3; ++e)
                        if (k.span.b[l][v][e].bone >= 0 && k.span.b[l][v][e].bone == o.span.b[l][v][e].bone && o.span.b[l][v][e].bone < same) k.span.b[l][v][e].t = o.span.b[l][v][e].t;
                    for (int j = 0; j < k.nw; ++j)
                        for (int f = 0; f < o.nw; ++f)
                            if (o.w[f].bone == k.w[j].bone && o.w[f].bone < same) { k.w[j].t = o.w[f].t; break; }
                    for (int j = 0; j < k.nb; ++j)
                        for (int f = 0; f < o.nb; ++f)
                            if (o.b[f].bone == k.b[j].bone && o.b[f].bone < same) { k.b[j].t = o.b[f].t; break; }
                }
            ents += k.n;
            lap(kKeep);
        }
        g_live.store(S, std::memory_order_release);
        wornSig = sig, ++bindN;
        if (const double all = (realNow() - began) * 1000.0; all > 4.0) {
            static int told = 0;
            if (told < 60) {
                ++told;
                char line[512];
                int at = snprintf(line, sizeof line, "bones: bound in %.1f ms (%s; %d skeleton%s, %d bones; bound %d times, %d looks again skipped):", all,
                                  changed ? "a change" : dressed || fresh ? "clothes" : g_now < g_settleUntil ? "settling after a change" : "the 45 s look again",
                                  S->ns, S->ns == 1 ? "" : "s", ents, bindN, skipped);
                for (int i = 0; i < kSteps; ++i)
                    if (took[i] * 1000.0 >= 0.2 && at > 0 && at < int(sizeof line)) at += snprintf(line + at, sizeof line - at, " %s %.1f,", kStep[i], took[i] * 1000.0);
                logf("%s", line);
            }
        }
        if (live) g_retired[live - g_sets] = g_now;
        if (g_halfBuilt && g_now < g_dressedUntil) g_refreshAt = std::min(g_refreshAt, g_now + 0.1);
        static int dressLogs = 0;
        if ((dressed || fresh) && dressLogs < 40) ++dressLogs, logf("clothes: %s%s%s: bound at once (%d skeletons%s), last bound %.2f s ago", dressed ? "changed" : "", dressed && fresh ? " and " : "", fresh ? "somebody new" : "",
                                                                    S->ns, g_halfBuilt ? ", one still being put together" : "", g_now - gone);
        for (int w = 0; w < 2; ++w) {
        if (stages[w] < 0) { g_said[w].clear(); continue; }
        const Dressed& d = dress[w];
        char line[640];
        int at = snprintf(line, sizeof line, "%s stage %s: shoulder width %.2f cm, arms out %.1f deg, arm gap %s, belly physics %.0f%% (by stage: %.0f%%)", whoName(w), kStageName[stages[w]], stageShoulder(w, stages[w]), stageArmsOut(w, stages[w]), !g_hipsOn || stageHips(w, stages[w]) == kNoGap ? "off" : std::to_string(stageHips(w, stages[w])).substr(0, 4).c_str(), g_bellyOn ? stageBelly(w, stages[w]).swing : 0.f, g_bellyOn ? stageBelly(w, stages[w]).swing * cfit::curveBy(partOf(stages[w])) : 0.f);
        static const char* const kLayer[LAYERS] = {"top", "bottoms", "bra"};
        for (int l = 0; l < LAYERS; ++l)
            if (d.has[l] && at > 0 && at < int(sizeof line))
                at += snprintf(line + at, sizeof line - at, ", %s %s%s%s +%.1f%% belly +%.1f%%", kLayer[l], d.owner[l].empty() ? "?" : d.owner[l].c_str(),
                               d.others[l].empty() ? "" : " with ", d.others[l].c_str(), d.fit[l].size, d.fit[l].belly);
        if (at > 0 && at < int(sizeof line)) snprintf(line + at, sizeof line - at, ", under: belly -%.1f%% chest -%.1f%% butt -%.1f%% arms -%.1f%%, hips -%.1f%%, love handles -%.1f%%", d.in[BELLY],
                                                        d.in[CHEST], d.in[BUTT], d.in[ARMS], std::max(0.f, d.fit[BOTTOM].hips), d.love);
        if (g_said[w] != line || now.size() != g_bound.size()) {
            g_said[w] = line;
            logf("clothes: %s (%d skeleton%s, %d bones)", line, S->ns, S->ns == 1 ? "" : "s", ents);
            g_sayAt = g_now + 1.5;
        }
        }
        memcpy(g_want, want, sizeof want);
        if (now != g_bound) {
            uintptr_t keep[kSkels];
            size_t nk = 0;
            for (const Bound& a : now)
                for (const Bound& b : g_bound)  // (other parts: its frames are laid out anew)
                    if (a.skel == b.skel && a.sig == b.sig && a.count == b.count && nk < size_t(kSkels)) { keep[nk++] = a.skel; break; }
            forgetOwners(keep, nk);
        }
        g_bound = now;
    }
    if (g_sayAt > 0 && g_now >= g_sayAt) {
        g_sayAt = -1;
        logf("clothes: moved off the body by up to %.1f mm, the skin under them in by up to %.1f mm; arms in the frame: %d, in copies: %d, turned: %d, belly swung by up to %.1f mm%s%s", g_moved.load() * 1000.f, g_sunk.load() * 1000.f, g_inFrame.load(),
             g_copies.load(), g_turned.load(), g_swung.exchange(0.f) * 1000.f, g_sharedOwner.load() ? " (an owner is shared)" : "", g_copyFault.load() ? " (a fault: copies left alone)" : "");
    }
}
}  // namespace cfit

// ---- the face's own shape, fatter by stage ----
// A person's face is offsets on the shared head mesh (.#fid: 1, min xyz, scale xyz, 0, then 8 bytes a vertex), in a streamed
// buffer. The layer copies such a buffer to the card once, when it is made (vodka pieces.rs), and again only after one of
// three game functions has run, for the buffer its object points to (pieces::filled). So: a dummy object, and a few bytes
// behind the layer's detour of game+9B1CC0 that return at once for it. The layer then sends our range again.
namespace face {
constexpr uint32_t kFill = 0x009B1CC0, kBehind = kFill + 8;
const uint8_t kSig[16] = {0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0x38, 0x01, 0x00, 0x00, 0x48, 0x89, 0x4C, 0x24, 0x70};  // four pushes; sub rsp,138h; mov [rsp+70h],rcx
struct Page { uint8_t code[64]; alignas(16) uint8_t owner[64], copy[64], buffer[64]; };
Page* g_page = nullptr;
bool g_in = false;
bool install() {
    if (g_in) return true;
    uint8_t first = 0;
    if (!rd(g_base + kFill, first) || first != 0xE9 || !sigOk(kBehind, kSig, sizeof kSig)) return logf("face: game+%X isn't as expected (the layer's detour, 1.0.2.1)", kFill), false;
    if (!g_page) g_page = static_cast<Page*>(VirtualAlloc(nullptr, sizeof(Page), MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));  // (never freed)
    if (!g_page) return false;
    memset(g_page, 0, sizeof *g_page);
    uint8_t* c = g_page->code;
    const uint64_t owner = uint64_t(g_page->owner), back = g_base + kBehind + sizeof kSig;
    *c++ = 0x48, *c++ = 0xB8, memcpy(c, &owner, 8), c += 8;                  // mov rax, the dummy
    for (uint8_t b : {0x48, 0x39, 0xC1, 0x75, 0x09, 0x41, 0x5C, 0x41, 0x5D, 0x41, 0x5E, 0x41, 0x5F, 0xC3}) *c++ = b;  // cmp rcx,rax; jne +9; pop r12..r15; ret
    memcpy(c, kSig, sizeof kSig), c += sizeof kSig;
    for (uint8_t b : {0xFF, 0x25, 0x00, 0x00, 0x00, 0x00}) *c++ = b;         // jmp back
    memcpy(c, &back, 8);
    uintptr_t to = uintptr_t(g_page->copy);
    memcpy(g_page->owner + 32, &to, 8);
    to = uintptr_t(g_page->buffer), memcpy(g_page->copy + 32, &to, 8);
    FlushInstructionCache(GetCurrentProcess(), g_page, sizeof *g_page);
    uint8_t patch[16] = {0xFF, 0x25, 0, 0, 0, 0};
    const uint64_t code = uint64_t(g_page->code);
    memcpy(patch + 6, &code, 8), patch[14] = patch[15] = 0x90;
    for (int i = 0; i < 20 && !g_in; ++i) g_in = patchQuiet(reinterpret_cast<uint8_t*>(g_base + kBehind), patch, 16);
    logf("face: the way to send a buffer again %s", g_in ? "is in" : "couldn't be put in");
    return g_in;
}
// (0.73.41) A buffer of the game's sent again whole, as its object (count of elements +8, their size +0xC, the memory +0x18) has it:
// a garment's vertices (cfit::tight). The object's first 64 bytes are copied into ours for the call, then ours is cleared again.
void sendLike(uintptr_t object) {
    uint8_t b[64];
    if (!peek(object, b, sizeof b)) return;
    memcpy(g_page->buffer, b, sizeof b);
    reinterpret_cast<uint64_t (*)(void*, uint64_t, uint64_t, uint64_t)>(g_base + kFill)(g_page->owner, 0, 0, 0);
    memset(g_page->buffer, 0, sizeof g_page->buffer);
}
void sendAgain(uintptr_t memory, uint32_t len) {
    const uint32_t count = len / 8;
    const uint16_t stride = 8;
    memcpy(g_page->buffer + 8, &count, 4), memcpy(g_page->buffer + 0xC, &stride, 2), memcpy(g_page->buffer + 0x18, &memory, 8);
    reinterpret_cast<uint64_t (*)(void*, uint64_t, uint64_t, uint64_t)>(g_base + kFill)(g_page->owner, 0, 0, 0);
}
// faces.bin (research/face/pack.py, then strip.py): for Jason and Lucia, each at four levels of detail, how the game's own buffer is told (its
// length, entries, first entry and a hash of header and entries) and for each vertex our three shapes at 100 %, in micrometres:
// fat of the cheeks, the jaw and under the chin; which vertex is which in a buffer is known exactly (a mesh less the base
// head is its .#fid). The game's buffers themselves aren't in it: they are taken from the game's memory when first seen, before
// anything is written, and kept in memory that outlives the addon (an Insert reload can find ours in place).
struct Shape { std::vector<uint8_t> own; std::vector<float> at; std::vector<int16_t> fat; uint32_t len = 0, n = 0; uint64_t first = 0, hash = 0; };
Shape g_shape[2][4];
int g_loaded = 0;  // 1 there, -1 not
constexpr const char* kKeptEnv = "WEIGHTSTAGES_FACES";
constexpr uint64_t kKeptMagic = 0x3230454341465357ull;  // "WSFACE02"
constexpr size_t kKeptEach = 0x40000;
struct Kept { uint64_t magic; uint64_t there[2][4]; };  // then 8 x kKeptEach bytes
uint8_t* g_kept = nullptr;
uint64_t hashOf(const uint8_t* b, size_t n) {
    uint64_t h = 1469598103934665603ull, v;
    for (size_t i = 0; i + 8 <= n; i += 8) memcpy(&v, b + i, 8), h = (h ^ v) * 1099511628211ull;
    return h;
}
constexpr uint32_t kOurs = 0x57530000u;  // in the header's last four bytes (0 in the game's): ours, | who << 4 | level
// The x and y of an offset have 24 bits, z 16: x in bits 8-31, y's low byte in 0-7 and the rest in 32-47, z in 48-63.
void unpack(const uint8_t* b, uint32_t n, float* at) {
    float h[6];
    memcpy(h, b + 4, 24);
    for (uint32_t i = 0; i < n; ++i) {
        uint64_t v;
        memcpy(&v, b + 0x20 + size_t(i) * 8, 8);
        const uint32_t q[3] = {uint32_t(v >> 8) & 0xFFFFFF, uint32_t(v & 0xFF) | (uint32_t(v >> 32) & 0xFFFF) << 8, uint32_t(v >> 48)};
        for (int a = 0; a < 3; ++a) at[i * 3 + a] = float(double(h[a]) + double(q[a]) * double(h[3 + a]));
    }
}
void pack(const std::vector<float>& at, uint32_t n, uint8_t* b) {
    const double most[3] = {16777215.0, 16777215.0, 65535.0};
    float h[6];
    for (int a = 0; a < 3; ++a) {
        float lo = 1e9f, hi = -1e9f;
        for (uint32_t i = 0; i < n; ++i) lo = std::min(lo, at[i * 3 + a]), hi = std::max(hi, at[i * 3 + a]);
        h[a] = lo, h[3 + a] = float(std::max(1e-6, double(hi) - double(lo)) / most[a]);
    }
    memcpy(b + 4, h, 24);
    for (uint32_t i = 0; i < n; ++i) {
        uint64_t q[3];
        for (int a = 0; a < 3; ++a) q[a] = uint64_t(std::min(most[a], std::max(0.0, std::floor((double(at[i * 3 + a]) - double(h[a])) / double(h[3 + a]) + 0.5))));
        const uint64_t v = q[0] << 8 | (q[1] & 0xFF) | (q[1] >> 8) << 32 | q[2] << 48;
        memcpy(b + 0x20 + size_t(i) * 8, &v, 8);
    }
}
bool take(int w, int l, const uint8_t* b) {  // the game's own buffer, if that's what it is
    Shape& k = g_shape[w][l];
    if (hashOf(b, 0x20 + size_t(k.n) * 8) != k.hash) return false;
    k.own.assign(b, b + k.len), k.at.resize(size_t(k.n) * 3);
    unpack(k.own.data(), k.n, k.at.data());
    return true;
}
void findKept() {
    char v[40] = {};
    uint64_t magic = 0;
    if (GetEnvironmentVariableA(kKeptEnv, v, sizeof v)) {
        const auto a = uintptr_t(_strtoui64(v, nullptr, 16));
        if (a && rd(a, magic) && magic == kKeptMagic) g_kept = reinterpret_cast<uint8_t*>(a);
    }
    if (!g_kept) {
        g_kept = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x1000 + 8 * kKeptEach, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));  // (never freed)
        if (!g_kept) return;
        reinterpret_cast<Kept*>(g_kept)->magic = kKeptMagic;
        snprintf(v, sizeof v, "%llx", (unsigned long long)uintptr_t(g_kept));
        SetEnvironmentVariableA(kKeptEnv, v);
        return;
    }
    for (int w = 0; w < 2; ++w)
        for (int l = 0; l < 4; ++l)
            if (reinterpret_cast<Kept*>(g_kept)->there[w][l]) take(w, l, g_kept + 0x1000 + size_t(w * 4 + l) * kKeptEach);
}
bool capture(int w, int l, uintptr_t a) {  // a: one of the game's, untouched
    Shape& k = g_shape[w][l];
    if (!k.own.empty()) return true;
    std::vector<uint8_t> b(k.len);
    if (!peek(a, b.data(), b.size()) || !take(w, l, b.data())) return false;
    if (g_kept) memcpy(g_kept + 0x1000 + size_t(w * 4 + l) * kKeptEach, b.data(), b.size()), reinterpret_cast<Kept*>(g_kept)->there[w][l] = 1;
    return true;
}
bool load() {
    if (g_loaded) return g_loaded > 0;
    g_loaded = -1;
    std::ifstream f(wpath(g_dir + "faces.bin"), std::ios::binary);
    char id[8] = {};
    if (!f.read(id, 8) || memcmp(id, "WSFACE02", 8) != 0) return logf("face: faces.bin isn't there: faces keep their own shape"), false;
    for (int w = 0; w < 2; ++w)
        for (Shape& k : g_shape[w]) {
            uint32_t len[2] = {};
            uint64_t tell[2] = {};
            if (!f.read(reinterpret_cast<char*>(len), 8) || !f.read(reinterpret_cast<char*>(tell), 16) || len[0] < 0x28 || len[0] > kKeptEach || len[1] == 0 || len[1] > (len[0] - 0x20) / 8) return logf("face: faces.bin is damaged"), false;
            k.len = len[0], k.n = len[1], k.first = tell[0], k.hash = tell[1], k.fat.resize(size_t(k.n) * 9);
            if (!f.read(reinterpret_cast<char*>(k.fat.data()), std::streamsize(k.fat.size() * 2))) return logf("face: faces.bin is damaged"), false;
        }
    findKept();
    g_loaded = 1;
    return true;
}
std::vector<uint8_t> shaped(int w, int l, const Face& f) {
    const Shape& k = g_shape[w][l];
    std::vector<uint8_t> b = k.own;
    if (f[0] == 0 && f[1] == 0 && f[2] == 0) return b;
    std::vector<float> at = k.at;
    for (int p = 0; p < NF; ++p)
        for (size_t i = 0; i < at.size(); ++i) at[i] += f[p] * 0.01f * 1e-6f * float(k.fat[size_t(p) * at.size() + i]);
    pack(at, k.n, b.data());
    const uint32_t mark = kOurs | uint32_t(w) << 4 | uint32_t(l);
    memcpy(b.data() + 0x1C, &mark, 4);
    return b;
}
// The game's store of loaded faces: +0x20 a pointer for each file it knows (0: not loaded), +0x70 their number; a face: +0x88
// its buffer. Looked through every two seconds, the ones found more often.
constexpr uint32_t kStore = 0x0875A098;
struct Seen { uint32_t index; uintptr_t at; int w, l; Face is{}; bool ours; };
std::vector<Seen> g_seen;
double g_lookAt = 0, g_nextAt = 0;
bool whose(uintptr_t a, int* w, int* l, bool* ours) {
    uint32_t one = 0, mark = 0;
    uint64_t v = 0;
    if (!rd(a, one) || one != 1 || !rd(a + 0x1C, mark)) return false;
    if ((mark & 0xFFFFFF00u) == kOurs && (mark >> 4 & 15) < 2 && (mark & 15) < 4) return *w = int(mark >> 4 & 15), *l = int(mark & 15), *ours = true;
    if (mark != 0 || !rd(a + 0x20, v)) return false;
    for (int i = 0; i < 2; ++i)
        for (int j = 0; j < 4; ++j)
            if (g_shape[i][j].first == v) return *w = i, *l = j, *ours = false, true;
    return false;
}
bool write(uintptr_t a, const std::vector<uint8_t>& b) {
    __try {
        memcpy(reinterpret_cast<void*>(a), b.data(), b.size());
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
void tick(bool off = false) {
    if (!off && g_now < g_nextAt) return;
    // Looking down pushes up a double chin (0.51.0): only the nearest detail of the one played, a few steps while the head moves
    const float chin = !off && g_enabled && cfit::g_chinOn.load(std::memory_order_relaxed) ? cfit::g_chinDown.load(std::memory_order_relaxed) : 0.f;
    static float chinIs = 0;
    if (std::fabs(chin - chinIs) > 0.04f) chinIs = chin;
    else if (chin < 0.02f) chinIs = 0;
    g_nextAt = g_now + (cfit::g_chinOn.load(std::memory_order_relaxed) ? 0.066 : 0.25);
    if (g_loaded < 0 || !load()) return;
    uintptr_t slots = 0;
    uint32_t count = 0;
    if (!rd(g_base + kStore + 0x20, slots) || !slots || !rd(g_base + kStore + 0x70, count) || count == 0 || count > 20000) return;
    if (g_now >= g_lookAt) {
        g_lookAt = g_now + 2.0;
        std::vector<Seen> now;
        for (uint32_t i = 0; i < count; ++i) {
            uintptr_t o = 0, a = 0;
            Seen e{i, 0, 0, 0, {}, false};
            if (!rd(slots + size_t(i) * 8, o) || !o || !rd(o + 0x88, a) || a < 0x10000 || !whose(a, &e.w, &e.l, &e.ours)) continue;
            e.at = a;
            e.is = {-1000.f, 0, 0};  // not known: as it may be from before a reload
            for (const Seen& was : g_seen) if (was.index == i && was.at == a && was.ours == e.ours) e.is = was.is;
            if (!e.ours) e.is = Face{};
            now.push_back(e);
        }
        if (now.size() != g_seen.size()) logf("face: %d of Jason's and Lucia's face files loaded", int(now.size()));
        g_seen = now;
    }
    for (Seen& e : g_seen) {
        Face want = off || !g_enabled ? Face{} : cfit::stageFace(e.w, shownStage(e.w));
        // (0.73.72) every level of detail, not the nearest alone: at 242 % (the 0.73.71 log) the user still saw nothing, and the game may draw
        // her head from a further level at the camera's distance
        const bool chins = chinIs > 0 && e.w == cfit::g_chinWho.load(std::memory_order_relaxed);
        if (chins) want[2] = std::max(want[2], std::min(255.f, want[2] + 100.f * (float(cfit::g_chinBy.load(std::memory_order_relaxed)) / 100.f) * chinIs * std::max(0.6f, std::min(1.f, partFor(e.w, shownStage(e.w))))));  // (0.73.71: 100 % = all of the chin shape, looking right down; at least 60 % of it from the first stages)
        uintptr_t o = 0, a = 0;
        int w = 0, l = 0;
        bool ours = false;
        if (!rd(slots + size_t(e.index) * 8, o) || !o || !rd(o + 0x88, a) || a != e.at || !whose(a, &w, &l, &ours) || w != e.w || l != e.l) { g_lookAt = 0; continue; }
        if (ours != e.ours) e.is = ours ? Face{-1000.f, 0, 0} : Face{}, e.ours = ours;  // loaded anew in the same place
        if (std::fabs(want[0] - e.is[0]) < 0.05f && std::fabs(want[1] - e.is[1]) < 0.05f && std::fabs(want[2] - e.is[2]) < 0.05f) continue;
        if (g_shape[e.w][e.l].own.empty() && (ours || !capture(e.w, e.l, a))) {
            static bool said = false;
            if (!said) said = true, logf("face: %s's face (detail %d) isn't the game's own as known: left alone", whoName(e.w), e.l);
            continue;
        }
        if (!install()) { g_loaded = -1; return; }
        const double began = cfit::clockNow();
        const std::vector<uint8_t> b = shaped(e.w, e.l, want);
        if (!write(a, b)) continue;
        sendAgain(a, uint32_t(b.size()));
        e.is = want, e.ours = want[0] != 0 || want[1] != 0 || want[2] != 0;
        if (chins) {  // what it costs, for the log
            static int times = 0;
            static double most = 0, sayAt = 0;
            most = std::max(most, cfit::clockNow() - began), ++times;
            if (g_now >= sayAt) sayAt = g_now + 20.0, logf("face: looking down: chin %.0f%% (level %d; %d updates, %.2f ms at most)", want[2], e.l, times, most * 1000.0), times = 0, most = 0;
        } else if (e.l == 0) logf("%s's face: cheeks %.0f%%, jaw %.0f%%, chin %.0f%%", whoName(e.w), want[0], want[1], want[2]);
    }
}
void remove() {
    if (!g_in) return;
    for (int i = 0; i < 200 && g_in; ++i) g_in = !patchQuiet(reinterpret_cast<uint8_t*>(g_base + kBehind), kSig, 16);
}
}  // namespace face

void clothesRows();
// ---- scenes (0.34.1) ----
// While the game plays one with the character (sleeping, getting up, a cutscene) it moves the body on a clock of its own: our pace on top made
// the animation fall behind and jump. So what we do to the movement rests until it is over.
double g_sceneOver = -100;                   // when the last one ended
int g_sceneNo = 0, g_sceneWhy = 0;
double g_sceneSince = 0;  // (0.73.67) when the one now began           // (0.73.8) scenes seen since the start, and what told the one now (as "scene: over" says)
bool g_stageDue[2] = {};                     // a change of size that waits for it
namespace fx { bool sceneMayBe(); bool moveInput(); }
void sceneTick(const Ped& me, bool there) {
    static double since = 0, seen = -100, walked = -1;
    static int logs = 0, why = 0;
    static bool animBad = false;
    int now = 0;
    // (0.71.4) The game says nothing when a scene starts, so it is looked for; outside one, only the camera every frame (it tells the cut
    // nearly always), the fade, the switch and the animated scene four times a second (they last much longer). In one: all, every frame.
    static double fullAt = 0;
    const bool full = g_scene || g_now >= fullAt;
    if (full) fullAt = g_now + 0.25;
    if (full) {
        g_sceneBlack = CAM::IS_SCREEN_FADED_OUT() != FALSE;
        if (g_sceneBlack || CAM::IS_SCREEN_FADING_OUT()) now |= 1;
        if (STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS()) now |= 2;
    }
    if (there) {
        if (!CAM::IS_GAMEPLAY_CAM_RENDERING() && !CAM::IS_CINEMATIC_CAM_RENDERING()) now |= 4;
        if (full && !animBad && fx::sceneMayBe() && ANIMSCENE::IS_ENTITY_PLAYING_ANIM_SCENE(me, 0, Entity{})) now |= 8;
        // the last one isn't documented: if it says so while the player walks about freely, it means something else
        if (now == 8 && fx::moveInput() && ENTITY::GET_ENTITY_SPEED(me) > 0.8f) {
            if (walked < 0) walked = g_now;
            else if (g_now - walked > 2.0) animBad = true, now = 0, logAlways("scene: the game's answer for animated scenes is no use: left out");
        } else if (full && now != 8) walked = -1;  // (between the full looks the animated scene isn't asked)
    }
    if (now) {
        seen = g_now, why |= now, g_sceneWhy = why;
        if (!g_scene) g_scene = true, since = g_now, g_sceneSince = g_now, ++g_sceneNo;
    } else if (g_scene && g_now - seen > 0.4) {
        g_scene = false, g_sceneOver = g_now;
        if (logs < 60) ++logs, logf("scene: over after %.1f s (told by %d: 1 fade, 2 switch, 4 camera, 8 animated scene)", g_now - since, why);
        why = 0;
    }
}
#include "effects.inc"
// (0.73.8) Tools > Free Look in Scenes, an experiment. 0.73.8 only let the look controls free each frame: the user found it did nothing
// ("This does not work"), as the scenes show a camera of their own. (0.73.63) Now our own camera: made where the scene's camera is, it
// circles her with the look controls (the right stick, or the mouse), pointed at her chest; L2 and R2 zoom in and out (0.73.64). The move
// stick, or her walking off, gives the game's camera back (0.73.64: ours kept the scene "on", as the game's camera wasn't showing). The scene goes on under it. It is let go as
// soon as the scene is over, the toggle is off, the character is gone, or on Insert (freeLookOff, from the unload handler): the game's
// own camera comes back. Kerosene's Freecam renders a script camera the same way.
std::atomic<bool> g_freeLook{false};
int g_flCam = 0;
void freeLookOff(const char* why) {
    if (!g_flCam) return;
    CAM::SET_CAM_ACTIVE(g_flCam, FALSE);
    CAM::DESTROY_CAM(g_flCam, FALSE);
    g_flCam = 0;
    CAM::RENDER_SCRIPT_CAMS(FALSE, FALSE, 0, TRUE, FALSE, 0);
    logf("free look: let go (%s)", why);
}
void freeLookTick(const Ped& me, bool there) {
    static int scene = -1, logs = 0;
    static float yaw = 0, pitch = 0, dist = 2.f;
    if (!g_freeLook.load(std::memory_order_relaxed) || !g_enabled || !g_scene || !there || !fx::alive(me)) {
        freeLookOff(!g_freeLook.load(std::memory_order_relaxed) || !g_enabled ? "switched off" : !g_scene ? "the scene is over" : "no character");
        scene = g_scene ? scene : -1;
        return;
    }
    const Hash lr = Hash(cfit::joaat("INPUT_LOOK_LR")), ud = Hash(cfit::joaat("INPUT_LOOK_UD"));
    PAD::ENABLE_CONTROL_ACTION(0, lr, TRUE), PAD::ENABLE_CONTROL_ACTION(0, ud, TRUE);
    // (0.73.64) The user: when the scene ended the camera stayed. A scene is told mostly by the game's camera not showing, and ours is one
    // that isn't the game's: once it showed, the scene never ended. So while ours shows, the scene's end is told by her: the move stick
    // pushed, or her walking off (over 0.8 m/s), hands the view back at once; the game's camera is there again.
    if (g_flCam && (fx::moveInput() || ENTITY::GET_ENTITY_SPEED(me) > 0.8f)) {
        freeLookOff(fx::moveInput() ? "the move stick: the view goes back" : "she walks off: the scene is over");
        return;
    }
    const Vector3 at = ENTITY::GET_ENTITY_COORDS(me, FALSE);
    const Vector3 aim = fx::vec3(at.x, at.y, at.z + 0.35f);
    if (!g_flCam || !CAM::DOES_CAM_EXIST(g_flCam)) {
        if (scene == g_sceneNo && !g_flCam) return;  // (made once a scene: if it went, the game took it)
        // (0.73.67) Only a scene with a camera of its own, and never a load. The user's load (2026-12-28 10:42): the fade of the load began a
        // "scene", our camera took over in it, and as ours isn't the game's camera the scene never ended: 2+ minutes in which the mod held
        // its pose changes back, with her arm through her body. So: not while the screen fades or the character is switched, nor in a
        // scene that began with either (a load, a cut), and only after the scene's camera has shown for a second.
        if ((g_sceneWhy & 3) || !(g_sceneWhy & 4) || g_now - g_sceneSince < 1.0) return;
        scene = g_sceneNo;
        const Vector3 c = CAM::GET_FINAL_RENDERED_CAM_COORD();
        const float dx = c.x - aim.x, dy = c.y - aim.y, dz = c.z - aim.z, flat = std::sqrt(dx * dx + dy * dy);
        // (0.73.64) at least 2 m off (the shower's camera was 1.2 m: her hair and skin at full detail over the whole screen kept the card
        // 100 % busy; L2 brings it nearer when wanted)
        dist = std::min(4.f, std::max(2.0f, std::sqrt(dx * dx + dy * dy + dz * dz)));
        yaw = flat > 0.05f ? std::atan2(dy, dx) : ENTITY::GET_ENTITY_HEADING(me) / fx::kRad - 1.5708f;
        pitch = std::min(1.1f, std::max(-0.6f, std::atan2(dz, std::max(0.05f, flat))));
        g_flCam = CAM::CREATE_CAMERA(0x019286A9u, FALSE);  // (Kerosene's freecam type on larp)
        if (!g_flCam) { if (logs++ < 20) logf("free look: no camera could be made"); return; }
        CAM::SET_CAM_FOV(g_flCam, std::min(70.f, std::max(30.f, CAM::GET_FINAL_RENDERED_CAM_FOV())));
        CAM::SET_CAM_ACTIVE(g_flCam, TRUE);
        CAM::RENDER_SCRIPT_CAMS(TRUE, FALSE, 0, TRUE, FALSE, 0);
        if (logs++ < 40) logf("free look: scene %d: our camera %.1f m from her (told by %d: 1 fade, 2 switch, 4 camera, 8 animated scene)", g_sceneNo, dist, g_sceneWhy);
    }
    const float dt = std::min(0.1f, std::max(0.f, float(fx::g_frameDt)));
    float x = PAD::GET_CONTROL_UNBOUND_NORMAL(0, lr), y = PAD::GET_CONTROL_UNBOUND_NORMAL(0, ud);
    if (!std::isfinite(x)) x = 0;
    if (!std::isfinite(y)) y = 0;
    yaw -= 2.6f * x * dt, pitch = std::min(1.1f, std::max(-0.6f, pitch + 1.6f * y * dt));
    {   // (0.73.64) zoom: L2 in, R2 out, as far as each is pressed; 0.6 to 5 m. The two are kept from the game while our camera shows (no aim or shot in a scene)
        const Hash l2 = Hash(cfit::joaat("INPUT_AIM")), r2 = Hash(cfit::joaat("INPUT_ATTACK"));
        PAD::DISABLE_CONTROL_ACTION(0, l2, TRUE), PAD::DISABLE_CONTROL_ACTION(0, r2, TRUE);
        float zin = PAD::GET_CONTROL_UNBOUND_NORMAL(0, l2), zout = PAD::GET_CONTROL_UNBOUND_NORMAL(0, r2);
        if (!std::isfinite(zin)) zin = 0;
        if (!std::isfinite(zout)) zout = 0;
        dist = std::min(5.f, std::max(0.6f, dist * std::exp((std::max(0.f, zout) - std::max(0.f, zin)) * 1.2f * dt)));
    }
    const float cp = std::cos(pitch);
    float px = aim.x + dist * cp * std::cos(yaw), py = aim.y + dist * cp * std::sin(yaw), pz = aim.z + dist * std::sin(pitch);
    {   // not through a wall: as near as what is in the way, less 15 cm
        float p[3], n[3];
        if (fx::ray(aim, fx::vec3(px, py, pz), me, p, n)) {
            const float l = std::sqrt((p[0] - aim.x) * (p[0] - aim.x) + (p[1] - aim.y) * (p[1] - aim.y) + (p[2] - aim.z) * (p[2] - aim.z)), k = std::max(0.25f, l - 0.15f) / dist;
            px = aim.x + (px - aim.x) * k, py = aim.y + (py - aim.y) * k, pz = aim.z + (pz - aim.z) * k;
        }
    }
    CAM::SET_CAM_COORD(g_flCam, fx::vec3(px, py, pz), FALSE);
    CAM::POINT_CAM_AT_COORD(g_flCam, aim);
}
#include "lifestyle.inc"
#include "playthrough.inc"  // (0.73.55)
// (0.63.0) Fitness App Details: the lines under the body line, each started with ~n~. False: nothing to add.
bool fitDetails(int who, char* o, size_t n) {
    if (who < 0) return false;
    size_t k = 0;
    auto add = [&](const char* f, auto... a) { if (k < n) k += std::max(0, snprintf(o + k, n - k, f, a...)); };
    const float past = g_past.load();
    if (past > 0) add("~n~Preview - Max +%.0f%%", past * 100.f);
    if (life::weighs() && life::kgOf(who) > 0) {
        add("~n~Weight - %.1f %s", wtv(life::kgOf(who)), wtu());
        add("~n~Full - %.0f%%", life::fullness(who) * life::fullLimit(who) * 100.f);
    }
    // (0.73.75) More of what the app can tell (the user: "Needs more information"): the next stage and how far, this week, the waist
    if (life::weighs() && life::kgOf(who) > 0 && (who == JASON || who == LUCIA)) {
        const int s = stageOf(who);
        if (s >= 0 && s + 1 < kStages) {
            const float up = life::stageKg(who, s + 1) - life::kgOf(who);
            if (up > 0.05f) add("~n~Next - %s in %.1f %s", kStageName[s + 1], wtv(up), wtu());
        }
        const std::vector<life::Tape> had = life::tapesOf(who, 40);
        const life::Tape* then = nullptr;
        for (const life::Tape& t : had) { if (t.v[0] > 0) then = &t; if (then && t.ago >= 7) break; }
        if (then && then->ago > 0) add("~n~%s - %+.1f %s", then->ago >= 7 ? "This week" : then->ago == 1 ? "Since yesterday" : "Lately", wtv(life::kgOf(who) - then->v[0]), wtu());
        if (const float cm = life::sizeNow(who, 2); cm > 0) add("~n~Waist - about %.0f cm", cm);
    }
    add("~n~Conditioning - %.0f", life::cond(who));
    const fx::Kept& kk = fx::g_kept[fx::moodWho(who)];
    const float m = kk.mood;
    add("~n~Mood - %s", m < 30.f ? "Low" : m < 45.f ? "Down" : m < 60.f ? "Fine" : m < 75.f ? "Good" : "Great");
    add("~n~Sleep - %s", kk.sleep < 35.f ? "Poor" : kk.sleep < 55.f ? "Restless" : kk.sleep < 75.f ? "Fair" : "Good");
    if (kk.strain > 20.f) add("~n~Out of Shape - %s", kk.strain < 45.f ? "A little" : kk.strain < 70.f ? "Noticeably" : "Very");
    if (life::weighs()) add("~n~Today - %.0f kcal in, %.0f used", life::g_today[who].eaten, life::g_today[who].used);
    if (g_hold) add("~n~Holding this size");
    return k > 0 && k < n;
}
#include "npc.inc"

void editTick(int who);
namespace cfit {
// The played body's movement for the chest (Motion).
void motionTick(const Ped& me, bool there, float dt) {
    static MotionSum sum;
    static Ped last;
    static double logAt = 0;
    static int logs = 0;
    if (!there || PED::IS_PED_RAGDOLL(me)) {  // (a ragdoll's own space doesn't go with the way it faces)
        sum.have = false;
        g_motion.on.store(false);
        return;
    }
    if (me != last) last = me, sum.have = false;
    if (!(dt > 0.0005f)) return;
    const Vector3 c = ENTITY::GET_ENTITY_COORDS(me, FALSE), f = ENTITY::GET_ENTITY_FORWARD_VECTOR(me);
    const float at[3] = {c.x, c.y, c.z}, fl = std::sqrt(f.x * f.x + f.y * f.y);
    if (!std::isfinite(c.x + c.y + c.z + fl) || fl < 0.1f) return;
    const float fwd[2] = {f.x / fl, f.y / fl};
    const bool goes = sum.step(at, fwd, dt, g_scene);
    for (int a = 0; a < 3; ++a) g_motion.v[a].store(sum.v2[a], std::memory_order_relaxed);
    g_motion.turn.store(sum.w2, std::memory_order_relaxed);
    for (int a = 0; a < 2; ++a) g_motion.fwd[a].store(fwd[a], std::memory_order_relaxed);
    if (!goes || !g_motion.on.load()) g_motion.epoch.fetch_add(1);
    g_motion.on.store(true);
    static double limbAt = 0;
    static int limbLogs = 0;
    if (g_now >= limbAt && limbLogs < 20 && g_limbed[0].load() + g_limbed[1].load() > 0.003f) {
        limbAt = g_now + 30.0, ++limbLogs;
        logf("thighs and arms: furthest jiggle %.1f cm and %.1f cm", g_limbed[0].exchange(0.f) * 100, g_limbed[1].exchange(0.f) * 100);
    }
    static double jumpAt = 0;
    static int jumpLogs = 0;
    if (g_now >= jumpAt && jumpLogs < 40 && (g_jumps.ours.load() || g_jumps.game.load())) {
        jumpAt = g_now + 5.0, ++jumpLogs;
        const int ours = g_jumps.ours.exchange(0), game = g_jumps.game.exchange(0);
        const float a = g_jumps.most.exchange(0.f), b = g_jumps.gameMost.exchange(0.f);
        const int s0 = g_spineJumps[0].exchange(0), s1 = g_spineJumps[1].exchange(0), s2 = g_spineJumps[2].exchange(0);
        logf("torso: jumped %d times by our lean (%.1f deg at most), %d times by the animation (%.1f deg); %d doubles%s; our part alone over 1.5 deg a frame: spine %d/%d/%d (%.1f deg at most)", ours, a, game, b, int(g_twins.size()), g_scene ? ", in a scene" : "", s0, s1, s2, g_spineMost.exchange(0.f));
    }
    static double armAt = 0;
    static int armLogs = 0;
    if (g_now >= armAt && armLogs < 60 && g_armJumps.n.load()) {
        armAt = g_now + 5.0, ++armLogs;
        static const char* kArm[10] = {"clavicle", "upper arm", "forearm", "hand", "wrist roll 1", "wrist roll 2", "wrist roll 3", "shoulder roll 1", "shoulder roll 2", "shoulder roll 3"};
        char by[200] = "";
        int w = 0;
        for (int j = 0; j < 10; ++j) if (const int c = g_armJumps.bone[j].exchange(0); c && w >= 0 && w < int(sizeof by)) w += snprintf(by + w, sizeof by - w, "%s%s %d", w ? ", " : "", kArm[j], c);
        const int fr = g_armJumps.frames.exchange(0), cf = g_armJumps.copyFrames.exchange(0);
        logf("arms: our part jumped %d times over 2.5 deg in a frame (%.1f at most; %d of them from a frame copy; %d hand frames, %d from a copy; Hair Follows Lean %s): %s; speed %.1f m/s, gesture %d/%d, carriage %.2f",
             g_armJumps.n.exchange(0), g_armJumps.most.exchange(0.f), g_armJumps.copies.exchange(0), fr, cf, g_leanCopies.load() ? "on" : "off", by, std::hypot(g_motion.v[0].load(), g_motion.v[1].load()), g_gesture[0].load(), g_gesture[1].load(), g_carry.load());
    }
    static double hipAt = 0;
    static int hipLogs = 0;
    {   // (0.73.10) Tools > Test Butt Bones: all of Butt Follow's bones 10 cm out for 8 s, then each alone for 5 s, named; pressed again: stops
        static double probeAt = 0;
        const int n = g_probeN.load();
        if (g_probeAsk.exchange(false)) {
            if (g_probe.load() != -2) g_probe.store(-2), notifyf("Test Butt Bones: stopped");
            else if (n <= 0) notifyf("Test Butt Bones: no clothes bones below the waist now (Body Physics on?)");
            else g_probe.store(-1), probeAt = g_now + 8.0, notifyf("Test Butt Bones: all %d of them 10 cm out", n), logf("test butt bones: all %d 10 cm out", n);
        } else if (const int at = g_probe.load(); at != -2 && g_now >= probeAt) {
            if (at + 1 >= n) g_probe.store(-2), notifyf("Test Butt Bones: done"), logf("test butt bones: done");
            else g_probe.store(at + 1), probeAt = g_now + 3.0, notifyf("Test Butt Bones %d of %d: %s", at + 2, n, g_probeNames[at + 1]),
                 logf("test butt bones: %d of %d: %s 10 cm out", at + 2, n, g_probeNames[at + 1]);
        }
    }
    if (g_buttLogAt >= 0 && g_now >= g_buttLogAt) {  // (0.73.8) once per outfit
        g_buttLogAt = -1;
        logf("butt follow: %s; the skin under them up to %.1f mm out, the cloth taken out up to %.1f mm", g_buttSaid.c_str(), g_buttSkin.load() * 1000.f, g_buttOut.load() * 1000.f);
    }
    { static double coverAt = 0; static int coverLogs = 0;
      if (g_now >= coverAt && coverLogs < 20 && g_covered.load() > 0.001f) coverAt = g_now + 20.0, ++coverLogs, logf("cover belly: a garment taken out over the belly by up to %.1f mm (the skin below it %.1f mm out, the garment itself %.1f mm)", g_covered.exchange(0.f) * 1000.f, g_coverSkin.load() * 1000.f, g_coverNow.load() * 1000.f); }
    if (g_now >= hipAt && hipLogs < 20 && g_hipIn.load() != 0) hipAt = g_now + 20.0, ++hipLogs, logf("hip round: the side of the hip is %.1f cm out, its bone taken %.1f cm", g_hipOut.load() * 100, g_hipIn.exchange(0.f) * 100);
    static double buttAt = 0;
    static int buttLogs = 0;
    if (g_now >= buttAt && buttLogs < 20 && g_butted.load() > 0.003f) {
        buttAt = g_now + 20.0, ++buttLogs;
        logf("butt: furthest swing %.1f cm, the clothes over it %.1f cm", g_butted.exchange(0.f) * 100, g_clothed.exchange(0.f) * 100);
    }
    if (g_now >= logAt && logs < 12 && g_bobbed.load() > 0.005f) {
        logAt = g_now + 15.0, ++logs;
        if (cfit::g_spanDip.load() > 0 || cfit::g_spanHang.load() > 0)
            logf("cloth stretch: the middle lay up to %.0f mm back, brought %.0f mm out; below, up to %.0f mm out; the clothes around went along by up to %.0f mm; a jacket's edges by up to %.0f mm", cfit::g_spanDip.exchange(0.f) * 1000, cfit::g_spanGo.load() * 1000, cfit::g_spanHang.exchange(0.f) * 1000, cfit::g_joinGo.exchange(0.f) * 1000, cfit::g_frontGo.exchange(0.f) * 1000);
        logf("chest: furthest swing %.1f cm; body %.1f m/s, up and down %.1f; torso up %.2f %.2f %.2f; left to right %.2f %.2f %.2f", g_bobbed.exchange(0.f) * 100,
             std::sqrt(sum.v2[0] * sum.v2[0] + sum.v2[1] * sum.v2[1]), sum.v2[2], g_feelUp[0].load(), g_feelUp[1].load(), g_feelUp[2].load(),
             g_feelSide[0].load(), g_feelSide[1].load(), g_feelSide[2].load());
    }
}
}  // namespace cfit
bool g_hookTried = false, g_attrTried = false;
DWORD g_tickThread = 0;  // the game's script thread
// Does the game's own time stand still (0.52.0)? Its timer against the real clock, a sixth of a second at a time; as soon as it goes on, so does everything here.
bool stillTick() {
    static int last = 0, from = 0;
    static double fromAt = 0;
    static bool ran = false, was = false;
    static int told = 0;
    const double real = cfit::realNow();
    const int t = MISC::GET_GAME_TIMER();
    if (!fromAt) fromAt = real, from = last = t;
    const int step = t - last;
    last = t;
    bool still = was;
    if (step != 0 && !was) ran = true;
    if (real - fromAt > 0.16) {
        const double rate = double(t - from) / 1000.0 / (real - fromAt);
        still = ran && rate > -0.04 && rate < 0.04, from = t, fromAt = real;
    } else if (was && step > 3) still = false, from = t, fromAt = real;
    still = still && cfit::g_photoStill.load();
    if (still) cfit::clockStop(real);
    else cfit::clockGo(real);
    cfit::g_beat.store(int64_t(real * 1e6));
    if (still != was && told < 60) ++told, logf(still ? "still: the game's time stands: breathing and all the rest stop" : "still: the game's time goes on");
    return was = still;
}
// (0.70.0) The performance report: every 10 s for the first 5 minutes, then every minute. Per frame of the game (one tick of ours):
// the time and the calls into the game, the whole tick and its parts; calls made outside the tick (other threads, hooks); and the
// natives called most, by their id.
double g_frameMs[6] = {};
uint64_t g_frameCalls[6] = {};
bool g_frameParts = false;
void tickBody(void*, double dt);
bool fxOffGuarded();
void tick(void* u, double dt) {
    struct Win { int frames = 0, parted = 0; double ms = 0, msMax = 0, partMs[6] = {}, partMax[6] = {}, at = -1; uint64_t calls = 0, callsMax = 0, partCalls[6] = {}, outside = 0; };
    static Win w;
    static uint64_t lastEnd = callcount::g_total.load();
    static int reports = 0;
    const uint64_t c0 = callcount::g_total.load(std::memory_order_relaxed);
    w.outside += c0 - lastEnd;
    const int64_t t0 = perf::ticks();
    g_frameParts = false;
    if (g_frameLockInit) EnterCriticalSection(&g_frameLock);  // (0.73.54) a save in the pause menu waits for the frame to end
    const double waited = perf::msOf(perf::ticks() - t0);  // (0.73.87) for a save in the pause menu
    if (waited > 20.0) logf("slow update: %.1f ms waited for a save being kept", waited);
    once::open();  // (0.73.87) an answer of the game's holds for the whole update
    tickBody(u, dt);
    once::shut();
    if (g_frameLockInit) LeaveCriticalSection(&g_frameLock);
    const double ms = perf::msOf(perf::ticks() - t0);
    const uint64_t c1 = callcount::g_total.load(std::memory_order_relaxed), calls = c1 - c0;
    lastEnd = c1;
    if (w.at < 0) w.at = g_now;
    ++w.frames, w.ms += ms, w.msMax = std::max(w.msMax, ms), w.calls += calls, w.callsMax = std::max(w.callsMax, calls);
    if (g_frameParts) {
        ++w.parted;
        for (int i = 0; i < 6; ++i) w.partMs[i] += g_frameMs[i], w.partMax[i] = std::max(w.partMax[i], g_frameMs[i]), w.partCalls[i] += g_frameCalls[i];
    }
    const double span = g_now - w.at, every = reports < 30 ? 10.0 : reports < 60 ? 60.0 : 300.0;  // (0.71.13) after the first hour: every 5 minutes
    if (span < every || w.frames < 2) return;
    ++reports;
    const double f = double(w.frames);
    const uint64_t kept = once::g_saved.exchange(0);
    logf("perf: %.0f s, %d frames (%.0f a second): a tick %.2f ms on average, %.2f at most; %.0f calls into the game a frame on average, %llu at most, "
         "%.0f a second; outside the tick %.0f a second; %.0f a frame answered from the same update", span, w.frames, f / span, w.ms / f, w.msMax, double(w.calls) / f, (unsigned long long)w.callsMax,
         double(w.calls) / span, double(w.outside) / span, double(kept) / f);
    if (w.parted > 0) {
        static const char* kPart[6] = {"effects", "lifestyle", "body", "doubles", "bones", "the rest"};
        char b[480];
        size_t k = 0;
        for (int i = 0; i < 6 && k < sizeof b; ++i)
            k += snprintf(b + k, sizeof b - k, "%s%s %.2f ms (%.2f at most), %.0f calls", i ? "; " : "", kPart[i], w.partMs[i] / w.parted, w.partMax[i],
                          double(w.partCalls[i]) / w.parted);
        logf("perf: a frame in parts (%d of %d frames got that far): %s", w.parted, w.frames, b);
    }
    {   // the game's animation workers: our two hooks there, how often and how long
        double n[2], ms[2], mx[2];
        for (int k = 0; k < 2; ++k)
            n[k] = double(cfit::g_hookN[k].exchange(0)), ms[k] = perf::msOf(int64_t(cfit::g_hookTicks[k].exchange(0))), mx[k] = perf::msOf(int64_t(cfit::g_hookMax[k].exchange(0)));
        logf("perf: in the game's animation workers: posing %.0f a second (%.1f a frame), %.3f ms each on average, %.3f at most, %.2f ms a frame in all; "
             "copying %.0f a second (%.1f a frame), %.3f ms each, %.3f at most, %.2f ms a frame in all", n[0] / span, n[0] / f, n[0] ? ms[0] / n[0] : 0, mx[0], ms[0] / f,
             n[1] / span, n[1] / f, n[1] ? ms[1] / n[1] : 0, mx[1], ms[1] / f);
    }
    {   // the natives called most, a second, then counted afresh
        struct Top { uint64_t id; uint32_t n; } top[16] = {};
        for (uint32_t i = 0; i < callcount::kSlots; ++i) {
            const uint32_t n = callcount::g_n[i].exchange(0, std::memory_order_relaxed);
            if (!n) continue;
            const uint64_t id = callcount::g_id[i].load(std::memory_order_relaxed);
            for (int j = 0; j < 16; ++j) if (n > top[j].n) { for (int m = 15; m > j; --m) top[m] = top[m - 1]; top[j] = Top{id, n}; break; }
        }
        char b[480];
        size_t k = 0;
        for (int j = 0; j < 16 && top[j].n && k < sizeof b; ++j) k += snprintf(b + k, sizeof b - k, "%s%016llX %.0f", j ? ", " : "", (unsigned long long)top[j].id, top[j].n / span);
        logf("perf: the natives called most, a second: %s", b);
    }
    w = Win{};
}

// (0.73.0) Tools > Test Game Subtitles: ViceHook's own subtitle function (hudSubtitle, hudSubtitleClear, hudSubtitleCount; ViceHook 0.14.0 on),
// looked up at run time so that an older ViceHook still loads the mod. A test only: speech lines still go through sayOver and drawSaid. The button
// only asks; the steps run here, on the script thread, about 3 s apart, each written to the log with its handle and the count before and after.
namespace subtest {
using Sub = uint32_t (*)(const char*, int);
using Clear = BOOL (*)(uint32_t);
using Count = int (*)();
std::atomic<bool> g_ask{false};
Sub g_sub = nullptr;
Clear g_clear = nullptr;
Count g_count = nullptr;
int g_step = -1;
double g_at = 0;
uint32_t g_last = 0;
void onAsk(void*) { g_ask.store(true); }
void tick() {
    if (g_ask.exchange(false)) {
        const HMODULE vh = GetModuleHandleW(L"ViceHook.dll");
        g_sub = vh ? reinterpret_cast<Sub>(GetProcAddress(vh, "hudSubtitle")) : nullptr;
        g_clear = vh ? reinterpret_cast<Clear>(GetProcAddress(vh, "hudSubtitleClear")) : nullptr;
        g_count = vh ? reinterpret_cast<Count>(GetProcAddress(vh, "hudSubtitleCount")) : nullptr;
        if (!g_sub || !g_clear || !g_count) {
            logf("subtitles: not in this ViceHook (%s%s%s%s): no test", vh ? "" : "ViceHook.dll not found; ", g_sub ? "" : "hudSubtitle missing ", g_clear ? "" : "hudSubtitleClear missing ", g_count ? "" : "hudSubtitleCount missing");
            notifyf("Living Large: this ViceHook has no subtitle function: nothing to test");
            g_step = -1;
            return;
        }
        notifyf("Living Large: subtitle test: watch the bottom of the screen for about 15 s");
        logf("subtitles: test asked for; the renderer has given out %d so far", g_count());
        g_step = 0, g_at = g_now + 1.5;
    }
    if (g_step < 0 || g_now < g_at) return;
    const int before = g_count();
    switch (g_step) {
        case 0: {
            const uint32_t h = g_sub("Stranger: Test one. A plain line.", 3000);
            logf("subtitles: A (plain, 3000 ms): handle %u, count %d -> %d", h, before, g_count());
            g_step = 1, g_at = g_now + 3.0;
            break;
        }
        case 1: {
            const uint32_t h1 = g_sub("Stranger: Test two, the first.", 3000);
            const int mid = g_count();
            const uint32_t h2 = g_sub("Passer-by: Test two, the second.", 3000);
            logf("subtitles: B (two straight after each other, 3000 ms each): handles %u and %u, count %d -> %d -> %d: look whether they stack, replace or queue", h1, h2, before, mid, g_count());
            g_step = 2, g_at = g_now + 3.5;
            break;
        }
        case 2: {
            const uint32_t h = g_sub("Stranger: ~y~Test three~s~ with colour, and accents: a\xC3\xA7\xC3\xA3o, caf\xC3\xA9.", 3000);
            logf("subtitles: C (~y~ colour code and accents, 3000 ms): handle %u, count %d -> %d", h, before, g_count());
            g_step = 3, g_at = g_now + 3.0;
            break;
        }
        case 3: {
            g_last = g_sub("Stranger: Test four, cleared after one second.", 5000);
            logf("subtitles: D (5000 ms, to be cleared after 1 s): handle %u, count %d -> %d", g_last, before, g_count());
            g_step = 4, g_at = g_now + 1.0;
            break;
        }
        default: {
            const BOOL ok = g_last ? g_clear(g_last) : FALSE;
            logf("subtitles: D cleared after 1 s: hudSubtitleClear(%u) says %d, count %d -> %d. Test over", g_last, int(ok), before, g_count());
            g_step = -1, g_last = 0;
            break;
        }
    }
}
}  // namespace subtest
// (0.73.1) Tools > Test Game Notices: the game's own tip, toast and hint boxes (ViceHook's hudNotice and hudHint, looked up at run time), and the
// colour codes this game's text knows (found in the game: its own "~HC_0x%08x~%s:~s~ %s" for a speaker's name), on subtitles, a hint and a toast.
// Each step is lettered on screen and in the log ("notices:"); about 4 s apart, some 50 s in all. Only while the game is in play.
namespace notest {
using Notice = int (*)(int, const char*, float);
using Hint = int (*)(const char*, const char*, float);
using Status = int (*)(int);
using HintClear = void (*)(int);
std::atomic<bool> g_ask{false};
Notice g_notice = nullptr;
Hint g_hint = nullptr;
Status g_status = nullptr;
HintClear g_hintClear = nullptr;
int g_step = -1, g_hintId = 0;
double g_at = 0;
void onAsk(void*) { g_ask.store(true); }
void tick() {
    if (g_ask.exchange(false)) {
        const HMODULE vh = GetModuleHandleW(L"ViceHook.dll");
        g_notice = vh ? reinterpret_cast<Notice>(GetProcAddress(vh, "hudNotice")) : nullptr, g_hint = vh ? reinterpret_cast<Hint>(GetProcAddress(vh, "hudHint")) : nullptr;
        g_status = vh ? reinterpret_cast<Status>(GetProcAddress(vh, "hudMessageStatus")) : nullptr, g_hintClear = vh ? reinterpret_cast<HintClear>(GetProcAddress(vh, "hudHintClear")) : nullptr;
        if (!subtest::g_sub) subtest::g_sub = vh ? reinterpret_cast<subtest::Sub>(GetProcAddress(vh, "hudSubtitle")) : nullptr;
        if (!g_notice || !g_hint || !g_status || !g_hintClear || !subtest::g_sub) {
            logf("notices: not all in this ViceHook (notice %d, hint %d, status %d, hint clear %d, subtitle %d): no test", int(!!g_notice), int(!!g_hint), int(!!g_status), int(!!g_hintClear), int(!!subtest::g_sub));
            notifyf("Living Large: this ViceHook lacks the game's notice functions: nothing to test");
            g_step = -1;
            return;
        }
        notifyf("Living Large: notice test: about 50 s. Each one is lettered; note which letters show, where, and in colour");
        logf("notices: test asked for");
        g_step = 0, g_at = g_now + 2.0;
    }
    if (g_step < 0 || g_now < g_at) return;
    double next = 4.0;
    switch (g_step) {
        case 0: logf("notices: 1 (a tip, 6 s): id %d", g_notice(4, "Test 1: a tip from Living Large", 6.f)); break;
        case 1: logf("notices: 2 (a toast, 5 s): id %d", g_notice(11, "Test 2: a toast from Living Large", 5.f)); break;
        case 2: {
            const int a = g_notice(11, "Test 3a: the first of two toasts", 5.f), b = g_notice(11, "Test 3b: the second of two toasts", 5.f);
            logf("notices: 3 (two toasts straight after each other): ids %d and %d: look whether they stack, replace or queue", a, b);
            next = 6.0;
            break;
        }
        case 3:
            g_hintId = g_hint("Living Large", "Test 4: a hint box with a title. A ripped outfit is mended once you change clothes.", 8.f);
            logf("notices: 4 (a hint with a title, 8 s): id %d, status %d", g_hintId, g_hintId ? g_status(g_hintId) : -1);
            next = 3.0;
            break;
        case 4: logf("notices: 4 after 3 s: status %d", g_hintId ? g_status(g_hintId) : -1), next = 6.0; break;
        case 5: {
            const int id = g_hint("Living Large", "Test 5: this hint goes away after one second.", 8.f);
            logf("notices: 5 (a hint, cleared after 1 s): id %d", id);
            g_hintId = id, next = 1.0;
            break;
        }
        case 6: if (g_hintId) g_hintClear(g_hintId); logf("notices: 5 cleared"); next = 3.0; break;
        case 7: logf("subtitles: colour A (~HC_0x96085f9c~ = COLOR_YELLOW's hash, the game's own form): handle %u", subtest::g_sub("~HC_0x96085f9c~Stranger:~s~ Colour test A, the game's own form.", 3500)); break;
        case 8: logf("subtitles: colour B (~COLOR_YELLOW~): handle %u", subtest::g_sub("~COLOR_YELLOW~Stranger:~s~ Colour test B, by name.", 3500)); break;
        case 9: logf("subtitles: colour C (~COLOR_ORANGE~): handle %u", subtest::g_sub("~COLOR_ORANGE~Stranger:~s~ Colour test C, orange by name.", 3500)); break;
        case 10: logf("subtitles: colour D (<font color>): handle %u", subtest::g_sub("<font color='#FFD464'>Stranger:</font> Colour test D, a font tag.", 3500)); break;
        case 11: logf("subtitles: E (~strike~, ~n~: does the box read codes at all?): handle %u", subtest::g_sub("Stranger: Test E, ~strike~struck through~strike~ and~n~a second line.", 3500)); break;
        case 12:
            logf("notices: 6 (colour A and B in a hint): id %d", g_hint("~HC_0x96085f9c~Living Large~s~", "Test 6: ~COLOR_YELLOW~a yellow word~s~ in a hint.", 7.f));
            next = 5.0;
            break;
        case 13: logf("notices: 7 (colour A in a toast): id %d", g_notice(11, "~HC_0x96085f9c~Test 7:~s~ a toast with a yellow start.", 5.f)); break;
        default: logf("notices: test over"); notifyf("Living Large: notice test over. Which letters showed, and which in colour?"); g_step = -1; return;
    }
    ++g_step, g_at = g_now + next;
}
}  // namespace notest
#include "newstick.inc"  // (0.73.5)
void tickBody(void*, double dt) {
    g_tickThread = GetCurrentThreadId();
    {  // (0.73.54) the last frame; (0.73.55) a stand of 5 s or more: a loading screen or the pause menu (playthrough.inc tells them apart)
        const ULONGLONG at = GetTickCount64(), was = g_lastFrameAt.exchange(at);
        if (was && at - was >= 5000) g_gapEndAt = at, g_gapLen = at - was, g_gapFaded = false;
    }
    // (0.73.87) the steps before the timed parts, for a slow one: an update of 608 ms on 2026-12-30, just after an autosave, was in none of the parts
    struct Lead {
        int64_t last = perf::ticks();
        double ms[5] = {};
        void mark(int i) { const int64_t n = perf::ticks(); ms[i] += perf::msOf(n - last), last = n; }
        void tell() const {
            static int told = 0;
            const double all = ms[0] + ms[1] + ms[2] + ms[3] + ms[4];
            if (all > 20.0 && told++ < 40) logf("slow update before its parts, %.1f ms: menu and clock %.1f, state file %.1f, saves kept %.1f, playthrough and hooks %.1f, who is played %.1f", all, ms[0], ms[1], ms[2], ms[3], ms[4]);
        }
    } lead;
    menuTickOver();
    g_now += dt;
    const bool stands = stillTick();
    cfit::bellyTypeTick(float(dt));  // (0.73.0)
    {   // (0.73.0) what each feature did: every 10 minutes of play since the last line, every hour the session's totals
        static double tenAt = 600.0, hourAt = 3600.0;
        if (g_now >= tenAt) tenAt = g_now + 600.0, act::report("activity (10 min)", true);
        if (g_now >= hourAt) hourAt = g_now + 3600.0, act::report("activity (session so far)", false);
    }
    static double saveAt = 0;
    lead.mark(0);
    if (g_dirty && g_now >= saveAt) {
        saveState();
        saveAt = g_now + 2.0;
    }
    lead.mark(1);
    if (!gameOk()) {
        // (0.71.13) a fault switches the mod off for the session: what the effects hold on the character (a slowdown's top
        // speed above all) is let go once, first, instead of staying until Insert or a restart
        static bool offDone = false;
        if (g_fault && !offDone) offDone = true, fxOffGuarded();
        if (subtest::g_step >= 0) subtest::g_step = -1, logf("subtitles: test stopped (the game is loading, or the mod is off)");
        if (notest::g_step >= 0) notest::g_step = -1, logf("notices: test stopped (the game is loading, or the mod is off)");
        news::drop("the game is loading, or the mod is off");  // (0.73.5)
        return;
    }
    subtest::tick();  // (0.73.0) Tools > Test Game Subtitles: only while the game is in play
    notest::tick();  // (0.73.1) Tools > Test Game Notices
    g_lastPlayAt.store(GetTickCount64());  // (0.73.54) a frame in play: a save after it, in the pause menu, is kept at once
    if (g_evLockInit) takeSaveEvents();
    lead.mark(2);
    playTick();  // (0.73.55) a new game, and Tools > Start a New Playthrough
    if (!g_hookTried) {
        g_hookTried = true;
        if (hookSetter()) logf("body values go in as the game writes them (setter hooked)");
        else logAlways("setter hook failed: body values are put back after the game writes them");
        if (!hookRow()) logf("pause menu: game+%X isn't what 1.0.2.1 has: Body Fat stays the game's", kRowField);
        if (!hookMakeText()) logf("the page's weight: game+%X isn't what 1.0.2.1 has: the pause menu shows the game's weight", kMakeText);
    }
    struct Publish {  // whatever way the tick ends, the hook gets the values held now (none when nothing is held)
        ~Publish() { if (g_setHooked) publishSubs(!g_enabled); }
    } publish;

    lead.mark(3);
    Ped me;
    const int who = playedWho(me);
    const uintptr_t ped = who >= 0 ? guardedResolve(me.a, me.b) : 0;
    if (ped != g_main.ped || who != g_pedWho) {
        if (g_main.ped && ped == g_main.ped) restoreHold(g_main, storeOf(g_main.ped));
        // a new played ped (after the world reloaded, the ped may be gone for a while in between)
        static uintptr_t lastPed = 0;
        if (ped && ped != lastPed) pedChanged(), lastPed = ped;
        // the peds may live on as the other character (or come back as the played one) with our values on them
        for (auto* v : {&g_twins, &g_others}) {
            for (auto& t : *v) if (!t.written.empty()) g_parked.push_back(t);
            v->clear();
        }
        if (g_main.ped && !g_main.written.empty()) g_parked.push_back(g_main);
        if (g_parked.size() > 16) g_parked.erase(g_parked.begin(), g_parked.end() - 16);
        g_main = Hold{};
        g_main.ped = ped;
        g_main.model = modelRecord(ped);
        if (who >= 0 && g_main.model) g_model[who] = g_main.model;
        g_twinScanAt = 0;
        g_pedWho = who;
    }
    ++cfit::g_restEpoch;  // (0.73.79) restOf's kept places: afresh each update
    lead.mark(4), lead.tell();
    // a slow update says which part it was
    struct Parts {
        int64_t from = perf::ticks(), last = from;
        double ms[6] = {};
        uint64_t cl = callcount::g_total.load(std::memory_order_relaxed), calls[6] = {};
        void mark(int i) {
            const int64_t n = perf::ticks();
            const uint64_t c = callcount::g_total.load(std::memory_order_relaxed);
            ms[i] += perf::msOf(n - last), last = n, calls[i] += c - cl, cl = c;
        }
        ~Parts() {
            static int logs = 0;
            static double next = 0;
            mark(5);
            for (int i = 0; i < 6; ++i) g_frameMs[i] = ms[i], g_frameCalls[i] = calls[i];
            g_frameParts = true;
            const double all = perf::msOf(last - from);
            if (all < 5.0 || logs >= 80 || g_now < next) return;
            ++logs, next = g_now + 2.0;  // (0.73.79: every 2 s, up to 80; was 5 s, 40)
            logf("slow update, %.1f ms: effects %.1f, lifestyle %.1f, body %.1f, doubles %.1f, bones %.1f, the rest %.1f%s", all, ms[0], ms[1], ms[2], ms[3], ms[4], ms[5], g_scene ? " (in a scene)" : "");
            if (ms[0] >= 3.0 && fx::g_nSect > 0) {  // (0.73.79) the effects' slowest parts
                int ix[32];
                const int n = std::min(fx::g_nSect, 32);
                for (int i = 0; i < n; ++i) ix[i] = i;
                std::sort(ix, ix + n, [](int a, int b) { return fx::g_sect[a].ms > fx::g_sect[b].ms; });
                char t[300] = {};
                for (int i = 0; i < std::min(n, 4); ++i)
                    snprintf(t + strlen(t), sizeof t - strlen(t), "%s%s %.1f ms (%llu calls)", i ? ", " : "", fx::g_sect[ix[i]].name, fx::g_sect[ix[i]].ms, (unsigned long long)fx::g_sect[ix[i]].calls);
                logf("slow update: the effects' slowest parts: %s", t);
            }
        }
    } parts;
    sceneTick(me, who >= 0 && ped);
    freeLookTick(me, who >= 0 && ped);  // (0.73.8)
    // (0.71.0) Quiet: a scene (a cutscene, a fade, a switch, the game's own camera as in the wardrobe or a salon) or a double of the
    // character (the wardrobe's preview). Our pose changes rest: the arms' angles, arms and legs, the lean, waddle and posture, the hiccup
    // and the easing, and none of them goes into the copies the hair is worked from: the doubles never had them, which made the hair and
    // the animation hitch. The physics, the shape and everything else go on. It starts and ends at the camera's cut.
    {
        const bool q = g_enabled && (g_scene || !g_twins.empty());
        // (0.73.46) Cloth Follows Body works on the double while one is there and no scene plays (the wardrobe shows the double, the newest when two
        // overlap); the cloth tick eases out on the old body before it moves over
        cfit::cloth::g_folWant.store(g_enabled && !g_scene && !g_twins.empty() ? g_twins.back().ped : 0);
        static bool was = false;
        static int told = 0;
        if (q != was) {
            cfit::g_poseQuiet.store(q);
            if (told++ < 80) logf("quiet: %s (%s)", q ? "a scene or the wardrobe: our pose changes rest, the physics go on" : "gameplay again: our pose changes back",
                                  g_scene ? "scene" : !g_twins.empty() ? "a double of the character" : "none");
            was = q;
        }
    }
    news::tick(me, who >= 0 && ped ? who : -1, dt, stands);  // (0.73.5) the game's notices at the side, and the tips
    for (int w = 0; w < 2; ++w)
        if (g_stageDue[w] && (!g_scene || g_sceneBlack)) g_stageDue[w] = false, life::toStage(w);
    editTick(who >= 0 && ped ? who : -1);
    if (!stands && g_enabled) cfit::motionTick(me, who >= 0 && ped, float(dt));  // (0.71.4: Enabled off: nothing of ours)
    cfit::clothTick(me, g_enabled && who >= 0 && ped);  // (0.73.12) Probe Cloth Copies; (0.73.13) Cloth Follows Body
    if (!stands && who >= 0 && ped) fx::leftOnUndo(me);  // (0.73.5) whatever an earlier copy left on, Effects on or off
    if (!stands) fx::tick(me, who >= 0 && ped ? who : -1, dt);  // (with Enabled off it lets go of everything; only the read-only probes look on)  // (0.52.0: in the photo mode nothing goes on)  // (0.52.0: in the photo mode nothing goes on)
    fx::sect(nullptr);  // (0.73.79) the effects' last part closed
    parts.mark(0);
    if (who >= 0 && ped && g_enabled) fx::shop::tick(me, who, g_loadedSlot, life::g_day, std::max(0, std::min(23, int(CLOCK::GET_CLOCK_HOURS()))), g_enabled && g_profile == 0 && gameOk() && !stands, g_scene);
    if (who >= 0 && ped && g_enabled && g_profile == 0 && gameOk() && !stands) {  // (0.61.0) perks, once a second
        static double next = 0;
        if (g_now >= next) {
            next = g_now + 1.0;
            const int i = fx::moodWho(who), h = std::max(0, std::min(23, int(CLOCK::GET_CLOCK_HOURS()))), m = std::max(0, std::min(59, int(CLOCK::GET_CLOCK_MINUTES())));
            const Vector3 at = ENTITY::GET_ENTITY_COORDS(me, FALSE);
            int places = 0;
            bool nearby = false;
            fx::shop::knownPlaces(at.x, at.y, places, nearby);
            if (const char* p = fx::perk::tick(i, life::g_day, h * 60 + m, life::weighs() ? life::fullness(who) : 0.f, fx::g_kept[i].mood, stageOf(who), fx::winded(), places, nearby)) {
                logf("perks: %s", p);
                if (fx::on(fx::NOTICES)) newsf(news::TOAST, "Living Large: %s", p);
            }
            fx::perk::save();
        }
    }
    fx::food::priceTick(g_now, g_enabled && g_profile == 0 && gameOk());
    {   // (0.73.38) what she wears on her feet, for Room in Clothes' For: Footwear
        static double footAt = 0;
        if (g_now >= footAt) footAt = g_now + 0.5, skinmask::g_footNow = who >= 0 && ped ? skinmask::footOf(ped) : std::string();
    }
    if (who == 0 || who == 1) {  // (0.73.81) the played character's own Body Under Clothes and Keep Its Skin Mask
        skinmask::g_want.store(skinmask::g_wantOf[who].load());
        if (skinmask::g_keepWho != who) skinmask::g_keep = skinmask::g_keepOf[who], skinmask::g_keepWho = who;
    }
    if (skinmask::g_want.load() && !skinmask::g_keep.empty() && ped && GetTickCount64() >= skinmask::g_nextLook)
        skinmask::g_names = cfit::garmentModels(ped);  // (0.73.36) her garments' models, fresh for each look of the test
    // (0.73.30; 0.73.31: what the played character wears; 0.73.32: followed while on; 0.73.42: Room in Clothes > Body Under Clothes, saved:
    // it rests while the mod is off, and a notice comes only for a change made in the menu)
    skinmask::tick(ped, g_enabled, (g_api->get_state(C()) & KEROSENE_STATE_MENU_OPEN) != 0);
    // (0.73.42) Not while the screen fades or is black, the game switches characters or its time stands (a load, a pause): she is built
    // once that is over. Now that the setting applies from the start, a build would otherwise come in the middle of a load.
    // (0.73.92) Nor while a scene plays, nor for 1.5 s after one: the build copies her look from her outfit record, and a scene (the shower)
    // dresses her in an outfit of its own that the record doesn't hold, so a build in the middle of it put her own clothes back on for a
    // few seconds (2026-12-30 18:08:04, the shower: outfit FD375F91 between the shower's A714BF1A and E2C176D8). The game builds her
    // itself as the scene ends.
    const bool inScene = g_scene || g_now - g_sceneOver < 1.5;
    const bool loading = skinmask::g_rebuildDue && (stands || inScene || CAM::IS_SCREEN_FADED_OUT() || CAM::IS_SCREEN_FADING_OUT() || CAM::IS_SCREEN_FADING_IN() ||
                                                    STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS());
    {
        static bool toldWait = false;
        if (loading && inScene && !toldWait) toldWait = true, logAlways("skin masks: her look is built again once the scene is over (a scene dresses her in its own outfit)");
        if (!skinmask::g_rebuildDue) toldWait = false;
    }
    if (skinmask::g_rebuildDue && !loading && GetTickCount64() >= skinmask::g_rebuildDue) {  // (0.73.39) her look built again from the kit as the test left it
        skinmask::g_rebuildDue = 0;
        static uint64_t burstAt = 0;  // at most 3 in 30 s, should the game ever put masks back after each build
        static int burst = 0;
        const uint64_t t = GetTickCount64();
        if (t - burstAt > 30000) burstAt = t, burst = 0;
        if (burst >= 3) {  // (0.73.42) not dropped: built once the 30 s are over (a wardrobe's quick changes)
            skinmask::g_rebuildDue = burstAt + 30001;
            static uint64_t toldAt = 0;
            if (t - toldAt > 30000) toldAt = t, logf("skin masks: her look built again 3 times in 30 s already: once more in %.0f s", double(burstAt + 30001 - t) / 1000.0);
        } else if (skinmask::g_rebuildOn.load() && who >= 0 && ped) {
            ++burst;
            const char* why = "";
            const bool ok = lookbuild::rebuild(me, ped, &why);
            logf("skin masks: her look built again: %s", ok ? "started" : why);
        }
    }
    if (!g_enabled) life::pause();  // (0.71.4) weight, hunger, the game's balance, notices: all rest
    else if (!stands) life::tick(who >= 0 && ped ? who : -1), life::chartTick();
    parts.mark(1);
    if (who < 0 || !ped) {
        cfit::tick({});
        if (g_setHooked) drainSetLog();
        liveTick(-1);
        return;
    }
    if (!g_attrTried) {
        g_attrTried = true;
        if (hookAttrThunk()) logf("fat level report hooked (game+%X)", kAttrThunk);
        else logAlways("fat level report: game+%X isn't what 1.0.2.1 has: the game's level can't be held at High", kAttrThunk);
    }
    if (g_attrHooked) drainAttr();
    drainWeights();
    rowTick();
    liveTick(who);
    {
        namesTick(who);
    }
    const uintptr_t store = storeOf(ped);
    g_main.store = store;
    Vec now;
    if (!store || !readDofs(store, now)) return;
    if (g_main.own.empty() && adopt(g_main, who, now)) logf("%s: the body was ours already", whoName(who));
    {
        bool changed = g_setHooked && drainSetLog();
        changed = syncOwn(g_main, now) || changed;
        static double classifyAt = -1;
        if (changed) {
            classifyAt = g_now + 1.5;  // the game blends to a new body over a second or so: read it once it holds
        }
        if (classifyAt > 0 && g_now >= classifyAt) {
            classifyAt = -1;
            classify(who);
        }
    }

    {
        face::tick();
        cfit::tight::tick(!g_enabled);  // (0.73.41) tight clothes' vertices: put back when the mod is off
    }
    if (!g_enabled) {
        cfit::tick({});
        restoreHold(g_main, store);
        for (auto& t : g_twins) restoreHold(t, storeOf(t.ped));
        for (auto& t : g_others) restoreHold(t, modelRecord(t.ped) == t.model ? storeOf(t.ped) : 0);
        npcBack("the mod is off");
        cityBack("the mod is off");
        npcPhysOff();
        g_others.clear();
        g_parked.clear();
        return;
    }
    const int stage = shownStage(who);
    applyHold(g_main, store, now, targets(who, stage, g_main.own, cfit::loveOf(ped)));

    static double forcedAt = -1;
    if (g_otherBuild && g_now - forcedAt > 0.05) {  // the game just dressed another body: look for a twin now
        g_twinScanAt = 0;
        forcedAt = g_now;
        g_otherBuild = false;
    }
    parts.mark(2);
    scanTwins();
    parts.mark(3);
    for (auto& t : g_twins) {
        const uintptr_t ts = storeOf(t.ped);
        t.store = ts;
        Vec tn;
        if (!ts || !readDofs(ts, tn)) continue;
        syncOwn(t, tn);
        applyHold(t, ts, tn, targets(who, stage, t.own, cfit::loveOf(t.ped)));
    }
    // The other character: its body is compared a few times a second only (the setter hook puts our values in as the game
    // writes them), but that it is still there every time, as the hook goes by the store's address.
    const int other = 1 - who, otherStage = shownStage(other);
    const bool look = g_now >= g_otherAt;
    if (look) g_otherAt = g_now + 0.25;
    for (auto it = g_others.begin(); it != g_others.end();) {
        Hold& t = *it;
        const uintptr_t ts = modelRecord(t.ped) == t.model ? storeOf(t.ped) : 0;
        if (!ts) {
            logf("%s's ped %llX gone", whoName(other), (unsigned long long)t.ped);
            it = g_others.erase(it);
            continue;
        }
        ++it;
        if (!look && ts == t.store) continue;
        t.store = ts;
        Vec tn;
        if (!readDofs(ts, tn)) continue;
        syncOwn(t, tn);
        applyHold(t, ts, tn, targets(other, otherStage, t.own, cfit::loveOf(t.ped)));
    }
    npcTick(me);
    npcRestTick(me, float(dt));
    cityTick();
    npcPhysTick(me, float(dt));
    {
        std::vector<cfit::Want> peds{{ped, who, stage}};
        for (auto& t : g_twins) peds.push_back({t.ped, who, stage});
        for (auto& t : g_others) peds.push_back({t.ped, other, otherStage});
        parts.mark(5);
        cfit::tick(peds);
        parts.mark(4);
        clothesRows();
    }
    if (g_fault) {
        logf("a game call faulted: Living Large is off until restart");
        notifyf("Living Large: a game call failed, switched off (ViceHook.log)");
        return;
    }
    // stage changes are only logged: the game's own notification and the Fitness app (stage names) show them
    if (!g_preview && !g_edit.on && stage >= 0 && stage != g_shownStage[who]) {
        logf("%s: stage %s (vanilla %d, extra %d)", whoName(who), kStageName[stage], g_st[who].vanilla, g_st[who].extra);
        g_shownStage[who] = stage;
    }
}

// ============================================================================================
//  Menu
// ============================================================================================
int menuWho() { return g_pedWho >= 0 ? g_pedWho : LUCIA; }

void txtWho(void*, char* o, uint32_t n) { snprintf(o, n, "%s", g_pedWho < 0 ? "not Jason or Lucia" : whoName(g_pedWho)); }
void txtOther(void*, char* o, uint32_t n) {
    const int w = 1 - menuWho(), s = stageOf(w);
    snprintf(o, n, "%s: %s%s", whoName(w), s < 0 ? "level not known" : kStageName[s], g_others.empty() ? "" : " (here)");
}
void txtStage(void*, char* o, uint32_t n) {
    const int s = stageOf(menuWho());
    if (s >= 0 && g_profile == 2) return (void)snprintf(o, n, "%s (shown: %s, Static Body)", kStageName[s], kStageName[kStages - 1]);
    snprintf(o, n, "%s", s < 0 ? "waiting for the game's level (load a save)" : kStageName[s]);
}
void txtDetail(void*, char* o, uint32_t n) {
    const State& s = g_st[menuWho()];
    snprintf(o, n, "the game's %s, %+d stage%s added", s.vanilla < 0 ? "?" : kVanillaName[s.vanilla], s.extra, std::abs(s.extra) == 1 ? "" : "s");
}
void txtSlot(void*, char* o, uint32_t n) {
    if (g_loadedSlot < 0) snprintf(o, n, "none loaded yet (playthrough %d)", g_play);
    else snprintf(o, n, "slot %d (playthrough %d)", g_loadedSlot, g_play);
}

void onGain(void*) {
    State& s = g_st[menuWho()];
    if (s.vanilla < 0) return notifyf("The game's fat level isn't known yet");
    if (stageOf(menuWho()) >= kStages - 1) return notifyf("Living Large: already at Max");
    ++s.extra, g_dirty = true;
}
void onLose(void*) {
    State& s = g_st[menuWho()];
    if (s.vanilla < 0) return notifyf("The game's fat level isn't known yet");
    if (stageOf(menuWho()) <= 0) return notifyf("Living Large: already at the lightest stage");
    --s.extra, g_dirty = true;
}
void onResetExtra(void*) { g_st[menuWho()].extra = 0, g_dirty = true; }
void onEnabled(void*, int32_t v) { g_enabled = v != 0; }
void onProfile(void*, int32_t v) { g_profile = std::max(0, std::min(2, int(v))); }
void onHold(void*, int32_t v) {
    const bool was = g_hold;
    g_hold = v != 0;
    if (g_hold && !was) logf("hold: Hold This Size on");
}
void txtHold(void*, char* o, uint32_t n) {
    const int w = menuWho(), s = stageOf(w);
    if (!g_hold) return (void)snprintf(o, n, "off: the body follows the weight");
    if (s < 0) return (void)snprintf(o, n, "on");
    const float kg = life::kgOf(w);
    kg > 0 ? snprintf(o, n, "held at %s, %.1f %s", kStageName[s], wtv(kg), wtu()) : snprintf(o, n, "held at %s", kStageName[s]);
}
void onNames(void*, int32_t v) {
    if (v && !g_namesOn && g_namesMissing) g_namesMissing = 0, g_txt.state = 0, g_dirty = true;  // turned on by hand: search again
    g_namesOn = v != 0;
}
KeroItem g_previewRow{};  // (0.71.13) so Turn Everything Off can show it off
void onPreview(void*, int32_t v) { g_preview = v != 0; }
void onListDrawn(void*) { cfit::g_listAsk = true, ++cfit::g_version, cfit::g_refreshAt = 0; notifyf("Living Large: what is drawn goes to the log"); }
void onPast(void*, int32_t v) {
    v = std::max(0, std::min(3, int(v)));
    g_past.store(0.5f * float(v)), g_pastCapped = 0;
    logf("preview: past Max %s", v ? (std::to_string(50 * v) + " %").c_str() : "off");
}
void txtPast(void*, char* o, uint32_t n) {
    const float p = g_past.load();
    if (p <= 0) return (void)snprintf(o, n, "off");
    if (g_pastCapped) snprintf(o, n, "Max +%.0f%%: %d slider%s at the most the mod allows (300%%)", p * 100.f, g_pastCapped, g_pastCapped == 1 ? "" : "s");
    else snprintf(o, n, "Max +%.0f%%: nothing at its limit", p * 100.f);
}
void onFit(void*, int32_t v) { cfit::g_on = v != 0; }
void txtFit(void*, char* o, uint32_t n) {
    if (!cfit::g_why.empty()) return (void)snprintf(o, n, "off: %s", cfit::g_why.c_str());
    if (cfit::g_fault.load()) return (void)snprintf(o, n, "off after a fault (restart)");
    const float* w = cfit::g_want;
    if (w[0] < 0) return (void)snprintf(o, n, cfit::g_on ? "none at this stage" : "switched off");
    snprintf(o, n, "off the body %.1f mm, skin in %.1f mm, shoulders %+.1f cm, arms out %.0f deg", cfit::g_moved.load() * 1000.f, cfit::g_sunk.load() * 1000.f, w[1], w[2]);
}
void onBelly(void*, int on) {
    if (cfit::g_bellyOn != (on != 0)) cfit::g_bellyOn = on != 0, ++cfit::g_version;
}
void onHips(void*, int on) {
    if (cfit::g_hipsOn != (on != 0)) cfit::g_hipsOn = on != 0, ++cfit::g_version;
}
// The Clothes page: a name, a size and (not for the bra) a belly row per layer, for what is worn now.
struct SlotRows { KeroItem head = 0, name = 0, size = 0, belly = 0, under = 0, chest = 0, butt = 0, hips = 0, love = 0, arms = 0, behind = 0; std::string shown; int version = -1; int visible = -1; };
SlotRows g_rows[cfit::LAYERS];
bool g_filling = false;  // the rows are set by the mod, not by the user
int slotIn(void* u) { return int(reinterpret_cast<intptr_t>(u)); }
void txtGarment(void* u, char* o, uint32_t n) {
    const int l = slotIn(u);
    const cfit::Dressed& d = cfit::g_dressed;
    if (d.owner[l].empty()) return (void)snprintf(o, n, "not known");
    snprintf(o, n, "%s%s%s", cfit::garmentOf(d.owner[l]).c_str(), d.others[l].empty() ? "" : " with ", d.others[l].c_str());
}
void setFit(int l, float v, float cfit::Fit::*which, float most) {
    const std::string& m = cfit::g_dressed.owner[l];
    if (g_filling || m.empty() || !std::isfinite(v) || std::fabs(cfit::fitOf(m).*which - v) < 0.01f) return;
    cfit::g_fits[cfit::garmentOf(m)].*which = std::min(most, std::max(0.f, v));
    cfit::g_fitsDirty = true, ++cfit::g_version;
}
void onGarmentSize(void* u, float v) { setFit(slotIn(u), v, &cfit::Fit::size, 10.f); }
void onGarmentBelly(void* u, float v) { setFit(slotIn(u), v, &cfit::Fit::belly, 15.f); }
void onGarmentUnder(void* u, float v) { setFit(slotIn(u), v, &cfit::Fit::under, cfit::kUnderMost); }
void onGarmentChest(void* u, float v) { setFit(slotIn(u), v, &cfit::Fit::chest, cfit::kUnderMost); }
void onGarmentButt(void* u, float v) { setFit(slotIn(u), v, &cfit::Fit::butt, cfit::kButtMost); }
void onGarmentHips(void* u, float v) { setFit(slotIn(u), v, &cfit::Fit::hips, cfit::kUnderMost); }
void onGarmentLove(void* u, float v) { setFit(slotIn(u), v, &cfit::Fit::love, 100.f); }
void onGarmentArms(void* u, float v) { setFit(slotIn(u), v, &cfit::Fit::arms, cfit::kUnderMost); }
void onGarmentBehind(void* u, float v) { setFit(slotIn(u), v, &cfit::Fit::behind, 15.f); }
void onGarmentReset(void*) {
    for (const std::string& m : cfit::g_dressed.owner)
        if (!m.empty() && cfit::g_fits.erase(cfit::garmentOf(m))) cfit::g_fitsDirty = true;
    ++cfit::g_version;
}
// On the tick: the rows follow what is worn; sizes are saved a moment after the last change.
void clothesRows() {
    const cfit::Dressed& d = cfit::g_dressed;
    g_filling = true;
    for (int l = 0; l < cfit::LAYERS; ++l) {
        SlotRows& s = g_rows[l];
        // a dress fills both layers: one set of rows does for it
        const bool twice = l == cfit::BOTTOM && !d.owner[l].empty() && cfit::garmentOf(d.owner[l]) == cfit::garmentOf(d.owner[cfit::TOP]);
        const int vis = d.has[l] && !d.owner[l].empty() && !twice;
        if (vis != s.visible) {
            s.visible = vis;
            for (KeroItem i : {s.head, s.name, s.under, s.chest, s.butt, s.hips, s.love, s.arms, s.size, s.belly, s.behind})
                if (i) g_api->item_set_visible(C(), i, vis);
        }
        if (vis && (s.shown != d.owner[l] || s.version != cfit::g_version)) {
            s.shown = d.owner[l], s.version = cfit::g_version;
            const cfit::Fit f = cfit::fitOf(d.owner[l]);
            g_api->item_set_float(C(), s.size, f.size);
            if (s.belly) g_api->item_set_float(C(), s.belly, f.belly), g_api->item_set_float(C(), s.under, f.under);
            if (s.chest) g_api->item_set_float(C(), s.chest, f.chest);
            if (s.arms) g_api->item_set_float(C(), s.arms, f.arms);
            if (s.butt) g_api->item_set_float(C(), s.butt, f.butt), g_api->item_set_float(C(), s.hips, f.hips), g_api->item_set_float(C(), s.love, f.love);
            if (s.behind) g_api->item_set_float(C(), s.behind, f.behind >= 0 ? f.behind : cfit::g_behind.load() * 100.f);  // (unset: the general one)
        }
    }
    g_filling = false;
    static double saveAt = 0;
    static int seen = 0;
    if (seen != cfit::g_version) seen = cfit::g_version, saveAt = g_now + 2.0;
    if (cfit::g_fitsDirty && g_now >= saveAt) cfit::saveFits(), saveAt = g_now + 2.0;
}
// ---- Body Shapes ----------------------------------------------------------------------------------------------------
// The body at Max of the character played: one page, and pages of sliders by part of the body.
// Kerosene says nothing of a page being opened or left, but asks for the text of the rows it draws: each of these pages has such a
// row where it is always in view, and that is how the body knows to follow the sliders (g_edit), and when to stop and save.
void shapesChanged() { ++cfit::g_version, publishWeights(); }
struct Slider { std::string key; KeroItem item; bool whole; };
constexpr int kParts = 9, kSidesPart = 8;
const char* const kPartName[kParts] = {"Chest", "Belly and Waist", "Hips and Butt", "Legs", "Arms and Shoulders", "Back and Neck", "Face", "Pose, Physics, Weight", "Chest: Left and Right"};
struct PartRow { int part; const char* key; const char* label; };
const PartRow kPartRows[] = {  // the labels of Kerosene's Body Shape
    {0, "chest_fat", "Chest Fat"}, {0, "chest_muscle", "Chest Muscle"}, {0, "breast_size", "Breast Size"}, {0, "breast_height", "Breast Height"},
    {0, "breast_spacing", "Breast Spacing"}, {0, "breast_round", "Breast Roundness"}, {0, "cleavage", "Cleavage"}, {0, "chest_height", "Chest Height"},
    {1, "belly_fat", "Belly Fat"}, {1, "belly_muscle", "Belly Muscle"}, {1, "belly_round", "Belly Roundness"}, {1, "love_handles", "Love Handles"},
    {1, "love_handles_muscle", "Love Handles Muscle"},
    {2, "hip_fat", "Hip Fat"}, {2, "hip_muscle", "Hip Muscle"}, {2, "hip_width", "Hip Width"}, {2, "hip_height", "Hip Height"}, {2, "butt_fat", "Butt Fat"},
    {2, "butt_muscle", "Butt Muscle"}, {2, "butt_size", "Butt Size"},
    {3, "thigh_fat", "Thigh Fat"}, {3, "thigh_muscle", "Thigh Muscle"}, {3, "calf_fat", "Calf Fat"}, {3, "calf_muscle", "Calf Muscle"},
    {4, "shoulder_fat", "Shoulder Fat"}, {4, "shoulder_muscle", "Shoulder Muscle"}, {4, "upper_arm_fat", "Upper Arm Fat"}, {4, "upper_arm_muscle", "Upper Arm Muscle"},
    {4, "biceps", "Biceps"}, {4, "triceps", "Triceps"}, {4, "forearm_fat", "Forearm Fat"}, {4, "forearm_muscle", "Forearm Muscle"},
    {5, "back_fat", "Back Fat"}, {5, "back_muscle", "Back Muscle"}, {5, "neck_fat", "Neck Fat"}, {5, "neck_muscle", "Neck Muscle"}};
KeroMenu g_bodyPage = 0, g_partPage[kParts] = {}, g_defaultsPage = 0;
std::vector<KeroItem> g_bodyRows;  // those there is no use for without a body
std::vector<Slider> g_sliders, g_roomSliders;
KeroMenu g_roomPage = 0, g_roomPart[kParts] = {};
std::vector<KeroItem> g_roomRows;
KeroItem g_keepItem = 0;  // (0.73.36) Keep Its Skin Mask
KeroItem g_underItem = 0;  // (0.73.81) Body Under Clothes
std::vector<Default> g_defaults;
int g_pagesWho = -2;        // whose body the pages show; -1 nobody's, -2 to be made anew
double g_bodySaveAt = 0;    // when changes are written, at the latest
std::string stageText(int stage) { return std::to_string(stage + 1) + " - " + kStageName[stage]; }

float sliderVal(const Vals& v, const std::string& key) {
    if (key == "physics.belly_soft" || key == "physics.belly_rest" || key == "physics.chest_soft" || key == "physics.chest_rest" || key == "physics.butt_soft" ||
        key == "physics.butt_rest")
        return valOf(v, key, 50.f);
    if (key == "physics.belly_momentum" || key == "physics.belly_gravity" || key == "physics.belly_weight" || key == "physics.limbs") return valOf(v, key, 100.f);
    if (key == "physics.chest_momentum" || key == "physics.chest_gravity" || key == "physics.chest_sway") return valOf(v, key, 100.f);
    if (key == "fit.arm_gap") return valOf(v, key, kGapOff);
    if (key == "fit.arm_gap_no_muscle") return valOf(v, key, valOf(v, "fit.arm_gap", kGapOff));
    return valOf(v, key);
}
void fillSliders() {
    if (g_edit.who < 0) return;
    g_filling = true;
    for (const Slider& s : g_sliders) {
        const float v = sliderVal(g_body[g_edit.who].v, s.key);
        if (s.whole) g_api->item_set_int(C(), s.item, int(std::lround(v)));
        else g_api->item_set_float(C(), s.item, v);
    }
    g_filling = false;
}
// Whose room the sliders set (0.38.0): the garment worn in that place, or the general values every garment without its own has.
int g_roomFor = cfit::TOP;
constexpr int kRoomAll = cfit::LAYERS;
constexpr int kRoomJacket = kRoomAll + 1, kRoomFeet = kRoomAll + 2, kRoomVest = kRoomAll + 3;  // (0.73.85: Vest, last, so saved picks keep their place)  // (0.73.38) For: Jacket, Footwear
// (0.73.38) the sliders set the general values: All Other Clothes, and Footwear (a shoe has no bones of its own: its feet rows are the general ones)
bool roomGeneral() { return g_roomFor == kRoomAll || g_roomFor == kRoomFeet; }
std::string g_roomShown = "?";
Vals g_roomClip;
bool g_roomClipped = false;
// (0.73.47) the model For's pick stands for: Jacket the jacket, Top or Dress the top that is no jacket nor strap, the others their layer's
const std::string& roomModel() {
    if (g_roomFor == kRoomVest) return cfit::g_dressed.vest;  // (0.73.85)
    return g_roomFor == kRoomJacket ? cfit::g_dressed.jacket : g_roomFor == cfit::TOP ? cfit::g_dressed.top : cfit::g_dressed.owner[g_roomFor];
}
std::string roomGarment() {
    if (g_roomFor == kRoomAll) return "";
    if (g_roomFor == kRoomFeet) return skinmask::g_footNow;  // (0.73.38)
    const std::string& m = roomModel();
    if (m.empty() || cfit::accessory(m) || cfit::strapKind(m)) return "";  // (0.73.48) an accessory or a strap owning a layer alone: nothing to set there
    return cfit::garmentOf(m);
}
bool roomNone() { return g_roomFor != kRoomAll && roomGarment().empty(); }
const Vals& roomVals(int w) {
    if (g_roomFor == kRoomFeet) return g_body[w].v;  // (0.73.38)
    const std::string g = roomGarment();
    const auto it = cfit::g_rooms.find(g);
    return !g.empty() && it != cfit::g_rooms.end() ? it->second : g_body[w].v;
}
// (0.73.8) Butt Tip as it works for what is picked under For: its own value; else what roomsFor() would give it (loose clothes and long tops 100, or the general value)
float tipShown(int w) {
    const std::string key = std::string("room.") + room::kTipKey, g = roomGarment();
    const auto it = cfit::g_rooms.find(g);
    if (!g.empty() && it != cfit::g_rooms.end() && it->second.count(key)) return it->second.at(key);
    const auto gen = g_body[w].v.find(key);
    const float general = gen != g_body[w].v.end() ? gen->second : 100.f;
    if (roomGeneral()) return general;
    const std::string& owner = roomModel();
    if (cfit::looseKind(owner)) return general;
    return (g_roomFor == cfit::TOP || g_roomFor == kRoomJacket) && cfit::g_longTop.load() ? 100.f : 0.f;  // (0.73.9: as buttFollowOf has it; 0.73.38: a jacket as the top)
}
void fillRoom() {
    const int w = g_pagesWho;
    if (w < 0) return;
    g_filling = true;
    const Vals& v = roomVals(w);
    for (const Slider& s : g_roomSliders) g_api->item_set_int(C(), s.item, int(std::lround(s.key == std::string("room.") + room::kTipKey ? tipShown(w) : valOf(v, s.key))));
    if (g_keepItem) g_api->item_set_toggle(C(), g_keepItem, g_roomFor != kRoomAll && skinmask::g_keepOf[w ? 1 : 0].count(roomGarment()) ? 1 : 0);  // (0.73.36; 0.73.81: its own)
    if (g_underItem) g_api->item_set_list(C(), g_underItem, skinmask::g_wantOf[w ? 1 : 0].load());  // (0.73.81)
    g_filling = false;
}
void roomChanged(int w) {  // (the body stays as it is and at its stage: no editor)
    if (roomGeneral()) {
        g_body[w].s = compile(g_body[w].v, w);
        if (!g_bodyDirty[w]) g_bodyDirty[w] = true, g_bodySaveAt = g_now + 5.0;
    } else if (!cfit::g_roomsDirty) {
        cfit::g_roomsDirty = true, g_bodySaveAt = g_now + 5.0;
    }
    ++cfit::g_version;
}
// The values to change. A garment's first change makes it a set of its own, from what it had until then.
Vals* roomEdit(int w) {
    if (roomGeneral()) return &g_body[w].v;
    const std::string g = roomGarment();
    if (g.empty()) {
        static double said = -10;
        if (g_now - said > 4.0) said = g_now, notifyf("Room in Clothes: nothing known is worn there. Pick another under \"For\"");
        return nullptr;
    }
    auto it = cfit::g_rooms.find(g);
    if (it == cfit::g_rooms.end()) {
        Vals v;
        for (auto& r : g_body[w].v) if (r.first.compare(0, 5, "room.") == 0 && r.first != std::string("room.") + room::kTipKey) v[r.first] = r.second;  // (0.73.8: Butt Tip keeps its default by kind)
        it = cfit::g_rooms.emplace(g, v).first;
    }
    return &it->second;
}
bool roomReady() { return g_pagesWho >= 0 && g_body[g_pagesWho].s.ok; }
void onRoom(void* u, int32_t v) {
    const size_t i = size_t(slotIn(u));
    if (g_filling || i >= g_roomSliders.size() || !roomReady()) return;
    Vals* to = roomEdit(g_pagesWho);
    if (!to) return;
    (*to)[g_roomSliders[i].key] = float(v);
    roomChanged(g_pagesWho);
}
void onRoomFor(void*, int32_t i) { g_roomFor = std::max(0, std::min(kRoomVest, int(i))), g_roomShown = "?"; }
// (0.73.36) Keep Its Skin Mask, for the garment picked under For: Body Under Clothes (0.73.42; was Tools > Test Skin Masks) leaves its masks as the game has them
void onRoomKeep(void*, int32_t v) {
    if (g_filling) return;
    const std::string g = roomGarment();
    if (g.empty()) {
        g_filling = true, g_api->item_set_toggle(C(), g_keepItem, 0), g_filling = false;
        return notifyf("Pick a garment you wear under \"For\" first");
    }
    const int kw = g_pagesWho > 0 ? 1 : 0;  // (0.73.81) the character the pages show
    if (v) skinmask::g_keepOf[kw].insert(g);
    else skinmask::g_keepOf[kw].erase(g);
    skinmask::g_keepWho = -1;  // the played one's copied in again
    cfit::g_fitsDirty = true;
    // (0.73.49) and whether Body Under Clothes clears that half at all: on Upper Body the legs stay hidden under any garment, whatever this says (the
    // user turned this off for the story jeans and saw no legs: Body Under Clothes had gone to Upper Body)
    const int want = skinmask::g_wantOf[kw].load(), half = g_roomFor == cfit::BOTTOM || g_roomFor == kRoomFeet ? 2 : g_roomFor == cfit::TOP ? 3 : 1;  // (2: legs; 1: upper body; 3: either, a dress)
    static const char* const kWantShown[4] = {"Off", "Upper Body", "Legs", "Both"};
    const char* why = want == 0 ? "the body stays hidden under all clothes" : (want & half) ? nullptr : half == 2 ? "the legs stay hidden under all clothes" : "the upper body stays hidden under all clothes";
    if (v) notifyf("%s keeps its skin mask: the body under it stays hidden", g.c_str());
    else if (why) notifyf("%s: Body Under Clothes would draw the body under it, but it is set to %s: %s", g.c_str(), kWantShown[std::max(0, std::min(3, want))], why);
    else notifyf("%s: Body Under Clothes draws the body under it with the rest again", g.c_str());
}
void onRoomZero(void*) {
    if (!roomReady()) return;
    Vals* to = roomEdit(g_pagesWho);
    if (!to) return;
    for (const Slider& s : g_roomSliders) to->erase(s.key);
    roomChanged(g_pagesWho), fillRoom();
    notifyf("Room in Clothes: all back to 0 for %s%s", roomGeneral() ? "all other clothes" : roomGarment().c_str(),
            !roomGeneral() && tipShown(g_pagesWho) > 0 ? " (Butt Tip still follows the skin: set it to 0 to stop that)" : "");
}
void onRoomForget(void*) {
    if (!roomReady()) return;
    if (g_roomFor == kRoomAll) return notifyf("Pick a garment under \"For\" first");
    if (g_roomFor == kRoomFeet) return notifyf("Footwear has no values of its own: its sliders set All Other Clothes' values");
    if (!cfit::g_rooms.erase(roomGarment())) return notifyf("This garment has no values of its own");
    roomChanged(g_pagesWho), fillRoom();
    notifyf("Room in Clothes: %s has the general values again", roomGarment().c_str());
}
void onRoomCopy(void*) {
    if (!roomReady() || roomNone()) return;
    g_roomClip.clear();
    for (auto& r : roomVals(g_pagesWho)) if (r.first.compare(0, 5, "room.") == 0) g_roomClip[r.first] = r.second;
    g_roomClipped = true;
    notifyf("Copied. Change clothes or pick another under \"For\", then Paste");
}
void onRoomPaste(void*) {
    if (!roomReady()) return;
    if (!g_roomClipped) return notifyf("Nothing copied yet");
    Vals* to = roomEdit(g_pagesWho);
    if (!to) return;
    for (const Slider& s : g_roomSliders) to->erase(s.key);
    for (auto& r : g_roomClip) (*to)[r.first] = r.second;
    roomChanged(g_pagesWho), fillRoom();
    notifyf("Pasted");
}
void txtRoom(void*, char* o, uint32_t n) {
    if (!roomReady()) { snprintf(o, n, "play as Jason or Lucia"); return; }
    if (roomNone()) { snprintf(o, n, "nothing known worn there"); return; }
    int set = 0;
    const Vals& v = roomVals(g_pagesWho);
    for (const Slider& s : g_roomSliders) set += valOf(v, s.key) != 0;
    const std::string g = roomGarment();
    if (g_roomFor == kRoomAll) snprintf(o, n, "All other clothes: %d changed", set);
    else if (g_roomFor == kRoomFeet) snprintf(o, n, "Footwear %s: the sliders set All Other Clothes' values, %d changed", g.c_str(), set);  // (0.73.38)
    else snprintf(o, n, "%s: %s, %d changed", g.c_str(), cfit::g_rooms.count(g) ? "its own" : "general", set);
}
void txtRooms(void*, char* o, uint32_t n) { snprintf(o, n, "%d garments", int(cfit::g_rooms.size())); }
void roomTick() {  // other clothes, or another choice: the sliders show what it has
    static double at = 0;
    if (g_now < at && g_roomShown != "?") return;
    at = g_now + 0.25;
    const std::string g = roomGarment(), now = std::to_string(g_roomFor) + g + (cfit::g_rooms.count(g) ? "*" : "");
    if (now != g_roomShown) {
        g_roomShown = now, fillRoom();
        // (0.73.84) what the page reads, for the log: the user, "Nothing is being detected in Lucia's Top and dress tab"
        static int told = 0;
        if (told++ < 60) {
            const cfit::Dressed& d = cfit::g_dressed;
            logf("room in clothes: pages for %s, For %d: model \"%s\" -> garment \"%s\" (top \"%s\", top layer \"%s\", bottoms \"%s\", jacket \"%s\", %d worn)", g_pagesWho == 0 ? "Jason" : g_pagesWho == 1 ? "Lucia" : "no one",
                 g_roomFor, roomModel().c_str(), g.c_str(), d.top.c_str(), d.owner[cfit::TOP].c_str(), d.owner[cfit::BOTTOM].c_str(), d.jacket.c_str(), int(d.worn.size()));
            if (!d.vest.empty()) logf("room in clothes: vest \"%s\"", d.vest.c_str());
        }
    }
}
void saveNow() {
    for (int w = 0; w < 2; ++w) if (g_bodyDirty[w]) saveBody(w);
    if (cfit::g_roomsDirty) cfit::saveRooms();
}
void changed() {
    const int w = g_edit.who;
    g_body[w].s = compile(g_body[w].v, w);
    if (!g_bodyDirty[w]) g_bodyDirty[w] = true, g_bodySaveAt = g_now + 5.0;
    shapesChanged();
}
void editEnd() {
    if (g_edit.on) logf("editor: %s's body closed", whoName(g_edit.who)), g_edit.on = false, ++cfit::g_version;
    saveNow();
}
// One of the pages is in view. False: there is no body to change.
bool editBeat() {
    const int w = g_pagesWho;
    if (w < 0 || w != g_pedWho || !g_body[w].s.ok) return false;
    if (!g_edit.on || g_edit.who != w) {
        g_edit.was = g_body[w].v;
        g_edit.on = true, g_edit.who = w;
        logf("editor: %s's body opened", whoName(w));
        ++cfit::g_version;
        fillSliders();
    }
    g_edit.beat = g_now;
    return true;
}
void txtBody(void*, char* o, uint32_t n) {
    if (!editBeat()) snprintf(o, n, g_pagesWho < 0 ? "play as Jason or Lucia" : "none: defaults missing");
    else if (!g_enabled) snprintf(o, n, "none: Enabled is off");
    else snprintf(o, n, "%s at %s", whoName(g_edit.who), stageText(kStages - 1).c_str());
}
void slide(void* u, float v) {
    const size_t i = size_t(slotIn(u));
    if (g_filling || i >= g_sliders.size() || !std::isfinite(v) || !editBeat()) return;
    Vals& to = g_body[g_edit.who].v;
    const std::string& key = g_sliders[i].key;
    if (key.compare(0, 11, "fit.arm_gap") == 0)  // each a row of its own from now on: one no longer stands for both
        for (const char* k : {"fit.arm_gap_no_muscle", "fit.arm_gap"}) to[k] = sliderVal(to, k);
    to[key] = v;
    changed();
}
void onSlideInt(void* u, int32_t v) { slide(u, float(v)); }
void onSlideFloat(void* u, float v) { slide(u, v); }
void onUndo(void*) {
    if (!editBeat()) return;
    g_body[g_edit.who].v = g_edit.was;
    changed();
    fillSliders();
    fillRoom();
    notifyf("Back to how it was when you opened it");
}
void onLoadDefault(void* u) {
    const size_t i = size_t(slotIn(u));
    if (i >= g_defaults.size() || !editBeat()) return;
    Vals v = g_defaults[i].v;
    for (auto& r : g_body[g_edit.who].v) if (r.first.compare(0, 5, "room.") == 0) v[r.first] = r.second;  // (a default is a body: the clothes' room stays)
    g_body[g_edit.who].v = v;
    changed();
    fillSliders();
    notifyf("%s loaded", g_defaults[i].name.c_str());
}
// The pages of sliders: which a character has and how far each goes is their own.
void makeParts(int who) {
    void* c = C();
    g_sliders.clear(), g_roomSliders.clear();
    for (KeroMenu m : g_partPage) g_api->menu_clear(c, m);
    for (KeroMenu m : g_roomPart) if (m) g_api->menu_clear(c, m);
    g_api->menu_clear(c, g_defaultsPage);
    g_defaults.clear();
    if (who < 0) return;
    for (KeroMenu m : g_partPage) g_api->add_info(c, m, "Body Shown", "The body you are changing. It is saved when you go back.", txtBody, nullptr);
    // Room in Clothes: the same names, for the clothes only
    for (KeroMenu m : g_roomPart) if (m) g_api->add_info(c, m, "Room Now", "These move the clothes only, never the skin. Clothes that hang on the body's own bones (tight ones: leggings, sports bottoms, t-shirts, bandeaus) "
                                                     "move by their own vertices instead; those are the model's, so anyone else wearing the same one gets the same room.", txtRoom, nullptr);
    auto extra = [&](int part, const std::string& key, const char* label) {
        const KeroItem i = g_api->add_int(c, g_roomPart[part], label, "The clothes there, on top of where they are: above 0 further out (or the way the name says), below 0 closer. 100 is about 3 cm. The skin stays as it is.",
                                          0, -200, 200, 5, "%d%%", onRoom, reinterpret_cast<void*>(intptr_t(g_roomSliders.size())));
        g_roomSliders.push_back({"room." + key, i, true});
    };
    auto next = [] { return reinterpret_cast<void*>(intptr_t(g_sliders.size())); };
    auto whole = [&](int part, const std::string& key, const char* label, const char* desc, int lo, int hi, int step, const char* fmt) {
        const KeroItem i = g_api->add_int(c, g_partPage[part], label, desc, std::min(hi, std::max(lo, 0)), lo, hi, step, fmt, onSlideInt, next());
        g_sliders.push_back({key, i, true});
    };
    auto fine = [&](int part, const std::string& key, const char* label, const char* desc, float hi, float step, const char* fmt) {
        const KeroItem i = g_api->add_float(c, g_partPage[part], label, desc, 0.f, 0.f, hi, step, fmt, onSlideFloat, next());
        g_sliders.push_back({key, i, false});
    };
    {   // (0.73.7) Butt Tip; (0.73.8) Butt Follow's strength for this garment
        const KeroItem i = g_api->add_int(c, g_roomPart[2], "Butt Tip", "How far the cloth over the butt and the tops of the backs of the thighs follows the skin out, for this garment: 100 keeps it as far out "
                                          "as the skin under it has come, and 4 mm more; 200 another 3 cm; 0 not at all. Dresses, skirts, robes, towels and long tops follow at 100 until given a value; "
                                          "trousers and short tops only with one of their own. The skin stays as it is.", 0, 0, 200, 5, "%d%%", onRoom, reinterpret_cast<void*>(intptr_t(g_roomSliders.size())));
        g_roomSliders.push_back({std::string("room.") + room::kTipKey, i, true});
    }
    {   // (0.73.23, 0.73.24) Lower Sternum: the clothes' bones over the lower sternum ahead, by hand; with Cloth Follows Belly also its simulated cloth there
        const KeroItem i = g_api->add_int(c, g_roomPart[1], "Lower Sternum", "The clothes over the lower sternum, where the chest meets the top of the belly, further ahead for this garment, "
                                          "so the skin there doesn't come through as she breathes and moves. 100 is about 3 cm. While Clothes > Cloth Follows Belly is above 0 a hoodie's "
                                          "simulated cloth at the lower sternum goes along by this room alone (eased in). Below 0: closer. The skin stays as it is.", 0, -200, 200, 5, "%d%%", onRoom, reinterpret_cast<void*>(intptr_t(g_roomSliders.size())));
        g_roomSliders.push_back({std::string("room.") + room::kSternumKey, i, true});
    }
    {   // (0.73.39) for a body under the clothes at all times: the clothes there, out of the way of skin that comes through. The skin stays as it is.
        struct Fix { int part; const char* key; const char* label; const char* desc; };
        static const Fix kFix[] = {
            {3, "clothes.thigh_inner", "Inner Thigh Depth", "The clothes on the inside of the thighs further out from the leg, for this garment, where the inner thighs come through. 100 is about 3 cm. Below 0: closer. "
                                                             "Trousers move by their own thigh bones; tight clothes (leggings, sports bottoms) by their own vertices on the inner side. Set it under For on the garment itself when it has its own values."},
            {3, "clothes.thigh_outer", "Outer Thigh Depth", "The clothes on the outside of the thighs further out from the leg, for this garment. 100 is about 3 cm. Below 0: closer. "
                                                             "Trousers move by their own thigh bones; tight clothes by their own vertices on the outer side."},
            {2, "clothes.pelvis_size", "Pelvis Size", "The clothes all round the pelvis (hips and groin) further out, for this garment. 100 is about 3 cm. Below 0: closer. "
                                                       "Trousers move by their own bones there; tight clothes by their own vertices."},
            {2, "clothes.pelvis_height", "Pelvis Height", "The clothes around the pelvis higher, for this garment. 100 is about 3 cm. Below 0: lower."},
            {2, "clothes.waist_back", "Waistband Back", "The clothes at the back of the waist further back, away from the body, for this garment: a waistband the lower back or the "
                                                        "top of the butt comes through. 100 is about 3 cm. Below 0: closer. Fades out towards the hips' sides; the front stays. "
                                                        "Trousers move by their own bones there; tight bottoms by their own vertices."},  // (0.73.47)
            {4, "clothes.armpit", "Armpit Fix", "The clothes at the armpits down and out to the side, for this garment, where the skin comes through. 100 is about 3 cm. Below 0: up and in. "
                                                 "Tops hung on their own armpit bones (dresses, hoodies, jackets) move by those (the back of the shoulder less); a tight t-shirt by its own vertices around the armpit."},
            {4, "clothes.shoulder", "Shoulder Fix", "The clothes over the shoulders further out, for this garment, where the skin comes through. 100 is about 3 cm. Below 0: closer. "
                                                    "Tops hung on their own shoulder bones move by those (the top of the shoulders by the neck half as much); a tight t-shirt by its own vertices. "
                                                    "A tight garment's own vertices are the model's: anyone else wearing the same one gets the same room."}};
        for (const Fix& f : kFix) {
            if (!g_roomPart[f.part]) continue;
            const KeroItem i = g_api->add_int(c, g_roomPart[f.part], f.label, f.desc, 0, -200, 200, 5, "%d%%", onRoom, reinterpret_cast<void*>(intptr_t(g_roomSliders.size())));
            g_roomSliders.push_back({std::string("room.") + f.key, i, true});
        }
    }
    {   // (0.73.35) Chest Reach: how much of the cloth around the breast the breast rows below take, for this garment
        const KeroItem i = g_api->add_int(c, g_roomPart[0], "Chest Reach", "How much of the clothes around the breasts the breast rows below move, for this garment. 0: as before, mostly the "
                                          "front of the breast. 100: the whole breast, its top, its underside and its outer side up to the armpit too, as an open jacket's, shirt's or "
                                          "hoodie's panel needs; Breast Upper and Bottom each reach their own edge. 200: a little further. It moves nothing by itself. Clothes that hang "
                                          "on the body's own bones there (a bandeau) move by their own vertices. The skin stays as it is.", 0, 0, 200, 5, "%d%%", onRoom, reinterpret_cast<void*>(intptr_t(g_roomSliders.size())));
        g_roomSliders.push_back({std::string("room.") + room::kReachKey, i, true});
    }
    {   // (0.73.35) Body Shapes' Feet rows once more, for the shoes alone (the general values: a shoe is never a garment under For)
        static const char* const kLabel[5] = {"Shoes: Feet Size", "Shoes: Feet Length", "Shoes: Feet Width", "Shoes: Feet Height", "Shoes: Toes"};
        static const char* const kWhat[5] = {"The whole shoe larger or smaller", "Longer from heel to toe, on top of Shoes: Feet Size", "Wider, on top of Shoes: Feet Size",
                                             "Taller from the sole to the ankle, on top of Shoes: Feet Size; the sole stays on the ground", "The toes alone, on top of the rest"};
        static const std::array<std::string, 5> kDesc = [] {  // kept: the menu may hold on to the text
            std::array<std::string, 5> d;
            for (int j = 0; j < 5; ++j)
                d[size_t(j)] = std::string(kWhat[j]) + ", on top of what Body Shapes > Legs' Feet rows give it. Set these with For: All other clothes: a shoe has no bones of "
                               "its own, so it is never listed there, and every shoe takes these. They move the shoe bones every character has: a boot's or a heel's whole "
                               "foot, a flat shoe's toes. Bare feet and socks never move by them. There is no Ankle row: no shoe bone of its own is there.";
            return d;
        }();
        for (int j = 0; j < 5; ++j) {
            const KeroItem i = g_api->add_int(c, g_roomPart[3], kLabel[j], kDesc[size_t(j)].c_str(), 0, -50, 100, 5, "%d%%", onRoom, reinterpret_cast<void*>(intptr_t(g_roomSliders.size())));
            g_roomSliders.push_back({std::string("room.") + room::kFeetKeys[j], i, true});
        }
    }
    for (const PartRow& r : kPartRows)
        for (const Control& k : kControls) {
            if (strcmp(k.key, r.key) || !hasControl(who, k)) continue;
            extra(r.part, std::string("body.") + r.key, r.label);
            int lo, hi;
            controlRange(who, k, lo, hi);
            const char* own = who != LUCIA ? nullptr : !strcmp(r.key, "chest_fat") ? "Larger and heavier, the soft look. 0: the character's own size."
                              : !strcmp(r.key, "breast_size") ? "A fuller shape: larger, and more of it above. 0: the character's own size."
                              : !strcmp(r.key, "breast_round") ? "Pressed into a ball: fuller above, below and to the sides, blunt instead of pointed, and it hangs less. It never adds to the front. 0: the character's own shape." : nullptr;
            if (own) { whole(r.part, std::string("body.") + r.key, r.label, own, lo, hi, 1, "%d%%"); continue; }
            whole(r.part, std::string("body.") + r.key, r.label, k.kind == K_MUSCLE ? "On top of the muscle the character has now. 0: none added." : "0: the character's own size.", lo, hi, 1, "%d%%");
        }
    auto ours = [&](int part, int i, const char* label, const char* desc) { extra(part, shape::kRows[i].key, label), whole(part, shape::kRows[i].key, label, desc, int(shape::kRows[i].lo), int(shape::kRows[i].hi), 1, "%d%%"); };
    ours(2, shape::B_UP, "Butt Upper Size", "The upper half further out, towards the lower back. Clothes go along. Needs Clothes Fit on.");
    ours(2, shape::B_SIDE, "Butt Side Size", "Wider to the sides.");
    ours(2, shape::B_LOW, "Butt Bottom Size", "The lower half further out, down to the top of the thighs.");
    ours(2, shape::B_BACK, "Butt Back Size", "All of it further back.");
    ours(2, shape::B_UPH, "Butt Upper Height", "The upper half reaches higher. Below 0: lower.");
    ours(2, shape::B_LOWH, "Butt Bottom Height", "The lower half hangs lower. Below 0: higher.");
    ours(2, shape::H_ROUND, "Hip Round", "Large hips get an edge at the side: this spreads it over the waist and the thigh until it is a curve. 0: as it is.");
    ours(1, shape::BL_UNDER, "Belly Under", "The lower belly fuller and hanging lower, its underside further ahead, more with every stage. Clothes go along. Below 0: less. 0: as it is.");
    ours(1, shape::BL_ROUND, "Belly Under Round", "Smooths the edge along the bottom of the belly and its lower sides, over the groin and the top of the thighs, until it is a curve. 0: as it is.");
    if (who == LUCIA) {  // (0.73.21) the upper and the lower part of the breasts, both together
        ours(0, shape::C_UPS, "Breast Upper Size", "The upper part of the breasts fuller, from the top down to the middle. Clothes go along. Below 0: less. 0: as it is.");
        ours(0, shape::C_UPH, "Breast Upper Height", "The upper part sits higher. Below 0: lower. 0: as it is.");
        // (0.73.39) these two were Breast Bottom Size and Height: they bring the lower part ahead, so they are named for that (the same values)
        ours(0, shape::C_LOWS, "Breast Front Size", "The lower front of the breasts fuller and further ahead, towards a point. Clothes go along. Below 0: less. 0: as it is.");
        ours(0, shape::C_LOWH, "Breast Front Height", "The lower front sits higher. Below 0: lower. 0: as it is.");
        ours(0, shape::C_UNS, "Breast Bottom Size", "The underside's arc fuller and lower, all along the curve below the breasts, never further ahead: rounder, not pointed. "
                                                     "Clothes go along their underside. Below 0: less. 0: as it is.");
        ours(0, shape::C_UNH, "Breast Bottom Height", "Where the fold under the breasts sits: above 0 the underside is shorter and higher, below 0 taller and lower. "
                                                       "Clothes go along. 0: as it is.");
    }
    if (who == LUCIA)
        for (int i = 0; i < 2; ++i) {
            constexpr int kSide = shape::R_FAT - shape::L_FAT;
            const int o = i ? kSide : 0;
            static const char* const kName[2][kSide] = {{"Left Fat", "Left Size", "Left Roundness", "Left Height", "Left Spacing", "Left Upper Size", "Left Upper Height", "Left Front Size", "Left Front Height", "Left Bottom Size", "Left Bottom Height"},
                                                        {"Right Fat", "Right Size", "Right Roundness", "Right Height", "Right Spacing", "Right Upper Size", "Right Upper Height", "Right Front Size", "Right Front Height", "Right Bottom Size", "Right Bottom Height"}};
            static const char* const kDesc[kSide] = {"This side only, on top of Chest Fat: larger and heavier below.", "This side only, on top of Breast Size.", "This side only, on top of Breast Roundness.",
                                                     "This side only: higher or lower.", "This side only: further out to the side, or closer to the middle.",
                                                     "This side only, on top of Breast Upper Size.", "This side only, on top of Breast Upper Height.",
                                                     "This side only, on top of Breast Front Size.", "This side only, on top of Breast Front Height.",
                                                     "This side only, on top of Breast Bottom Size.", "This side only, on top of Breast Bottom Height."};
            for (int j = 0; j < kSide; ++j) ours(kSidesPart, shape::L_FAT + j + o, kName[i][j], kDesc[j]);
        }
    whole(6, "face.cheeks", "Cheeks", "Fuller cheeks.", 0, 200, 1, "%d%%");
    whole(6, "face.jaw", "Jowls", "Fuller along the jaw.", 0, 200, 1, "%d%%");
    whole(6, "face.chin", "Double Chin", "Below the chin.", 0, 200, 1, "%d%%");
    whole(3, "feet.size", "Feet Size", "The whole foot larger or smaller, toes and all. Plain size, not fat: the same at every stage from Chubby 1. Shoes go along.", -50, 100, 1, "%d%%");
    whole(3, "feet.length", "Feet Length", "Longer from heel to toe, on top of Feet Size.", -50, 100, 1, "%d%%");
    whole(3, "feet.width", "Feet Width", "Wider, on top of Feet Size.", -50, 100, 1, "%d%%");
    whole(3, "feet.height", "Feet Height", "Taller from the sole to the ankle, on top of Feet Size; the foot stays on the ground.", -50, 100, 1, "%d%%");
    whole(3, "feet.toes", "Toes", "The toes alone, on top of the rest.", -50, 100, 1, "%d%%");
    whole(3, "feet.ankle", "Ankle", "Thicker or thinner at the ankle, where the body has a bone for it (the log says).", -50, 100, 1, "%d%%");
    fine(7, "fit.shoulder_w", "Shoulder Width", "Each shoulder further out. Needs Clothes Fit on.", kShoulderMax, 0.25f, "%.2f cm");
    fine(7, "fit.arms_out", "Arms Out", "How much further than usual the arms hang away from the body, at least. Needs Clothes Fit on.", kArmsOutMax, 0.5f, "%.1f deg");
    whole(7, "fit.arm_gap", "Arm Gap With Muscle", "Room kept between an arm and the hip, butt and thigh, at Muscle Medium or higher. 0: they touch. Below 0: it may sink in. -11: never pushed.", int(kGapOff), 15, 1, "%d cm");
    whole(7, "fit.arm_gap_no_muscle", "Arm Gap Without Muscle", "The same at Muscle Low. -11: never pushed. Both need Arms Avoid Hips on.", int(kGapOff), 15, 1, "%d cm");
    whole(7, "physics.belly", "Belly Swing", "How far the belly swings. Needs Clothes Fit and Belly Physics on.", 0, int(kBellyMax), 1, "%d%%");
    whole(7, "physics.belly_soft", "Belly Softness", "Higher: slower and softer. Belly Type (Body in Motion) goes on top of this.", 0, 100, 1, "%d%%");
    whole(7, "physics.belly_rest", "Belly Settling", "Higher: it swings on for longer. Belly Type (Body in Motion) goes on top of this.", 0, 100, 1, "%d%%");
    whole(7, "physics.belly_weight", "Belly Weight", "How heavy the belly is: higher swings slower, further and for longer, more with every stage. 0: as light as before 0.31. Needs Belly Swing.", 0, 200, 5, "%d%%");
    whole(7, "physics.belly_momentum", "Belly Momentum", "How much the body's own movement throws it: setting off, stopping, turning, landing. 0: only the animation's bounce. Needs Belly Swing.", 0, 200, 5, "%d%%");
    whole(7, "physics.belly_gravity", "Belly Gravity", "How much it hangs towards the ground as the body bends or leans. 0: none. Needs Belly Swing.", 0, 200, 5, "%d%%");
    whole(7, "physics.limbs", "Thigh And Arm Jiggle", "How far the soft part of the thighs and upper arms swings. 0: none. Needs Clothes Fit and Body Physics on.", 0, 200, 5, "%d%%");
    whole(7, "physics.chest", "Chest Swing", "How far the breasts swing, on top of the game's own motion; the bra and top go along. Needs Clothes Fit and Body "
          "Physics on.", 0, int(kBellyMax), 1, "%d%%");
    whole(7, "physics.chest_soft", "Chest Softness", "Higher: slower and softer.", 0, 100, 1, "%d%%");
    whole(7, "physics.chest_rest", "Chest Settling", "Higher: they swing on for longer.", 0, 100, 1, "%d%%");
    whole(7, "physics.chest_momentum", "Chest Momentum", "How much the body's own movement throws them: setting off, stopping, turning, jumping, falling, landing, climbing. "
          "0: only the animation's bounce. Needs Chest Swing.", 0, 200, 5, "%d%%");
    whole(7, "physics.chest_gravity", "Chest Gravity", "How much they hang towards the ground as the body leans, climbs or lies down. Above 100 they also sag while "
          "standing. 0: none. Needs Chest Swing.", 0, 200, 5, "%d%%");
    whole(7, "physics.chest_sway", "Chest Side Sway", "How much the torso's own twisting and leaning throws them sideways and forward and back, as in a walk, a run or a "
          "climb. 0: as little as before 0.30.2. Needs Chest Swing.", 0, 300, 5, "%d%%");
    whole(7, "physics.butt", "Butt Swing", "How far the butt swings, on top of the game's own motion; the clothes over it go along. Needs Clothes Fit and Body "
          "Physics on.", 0, int(kBellyMax), 1, "%d%%");
    whole(7, "physics.butt_soft", "Butt Softness", "Higher: slower and softer.", 0, 100, 1, "%d%%");
    whole(7, "physics.butt_rest", "Butt Settling", "Higher: it swings on for longer.", 0, 100, 1, "%d%%");
    whole(7, "stats.weight", "Weight", "The weight the pause menu shows, in pounds. 0: the game's own number.", 0, 600, 1, "%d lb");
    fillRoom();
    g_api->add_info(c, g_defaultsPage, "Body Shown", "Loading one replaces every slider. Undo Changes takes it back.", txtBody, nullptr);
    g_defaults = listDefaults(who);
    for (size_t i = 0; i < g_defaults.size(); ++i)
        g_api->add_action(c, g_defaultsPage, g_defaults[i].name.c_str(), "Makes this the body at Max.", onLoadDefault, reinterpret_cast<void*>(intptr_t(i)));
}
void makePages(void* c, KeroMenu page) {
    g_bodyPage = g_api->menu_create(c, "Living Large Body Shapes");
    g_api->add_link(c, page, "Body Shapes", "Make the body at Max yourself. The stages below grow evenly towards it.", g_bodyPage);
    g_defaultsPage = g_api->menu_create(c, "Load a Default");
    for (int i = 0; i < kParts; ++i) g_partPage[i] = g_api->menu_create(c, kPartName[i]);
    g_api->add_info(c, g_bodyPage, "Body Shown", "While you are here, the character you play has the body at Max, whatever the stage. It is saved when you go back.", txtBody, nullptr);
    g_bodyRows = {g_api->add_link(c, g_bodyPage, "Load a Default", "Start from one of the ready-made bodies.", g_defaultsPage),
                  g_api->add_action(c, g_bodyPage, "Undo Changes", "Back to how this body was when you opened this page.", onUndo, nullptr)};
    for (int k = 0; k < kParts; ++k) g_bodyRows.push_back(g_api->add_link(c, g_bodyPage, kPartName[k], "", g_partPage[k]));
    g_roomPage = g_api->menu_create(c, "Room in Clothes");
    g_api->add_link(c, page, "Room in Clothes", "Body Shapes' sliders again, for the clothes alone: a little more room where skin shows through, a little less where they stand off. Independent of the body.", g_roomPage);
    {   // (0.73.42) the body under the clothes, drawn or hidden: a saved setting, at the page's top, shown whatever the stage (not one of g_roomRows)
        static const char* const kSkin[] = {"Off", "Upper Body", "Legs", "Both"};
        g_underItem = g_api->add_list(c, g_roomPage, "Body Under Clothes", "Each garment tells the game which areas of the skin not to draw under it. With this "
                                           "on, the game draws her body under what she wears, for the upper body, the legs or both: those masks are cleared for what the "
                                           "played character wears, from the start and whenever her clothes change, and her look is built again so it shows at once "
                                           "(Tools > Build Her Again). A garment with Keep Its Skin Mask on (below) keeps the skin under it hidden. Off: hidden, as the "
                                           "game has it. Rests while Enabled is off. Jason and Lucia each have their own: this is the played one's. Saved (garments.ini).", kSkin, 4, 0,
                                           [](void*, int32_t v) {
                                               if (g_filling || g_pagesWho < 0) return;
                                               skinmask::g_wantOf[g_pagesWho ? 1 : 0].store(std::max(0, std::min(3, int(v)))), cfit::g_fitsDirty = true;
                                           }, nullptr);
    }
    g_api->add_info(c, g_roomPage, "Room Now", "The garment the sliders set now, by its model's name, and whether it has values of its own. Added to where the clothes are now; from Chubby 1 on. Needs Clothes Fit on.", txtRoom, nullptr);
    static const char* const kFor[] = {"Top or Dress", "Bottoms", "Bra", "All Other Clothes", "Jacket", "Footwear", "Vest"};  // (0.73.85: Vest)  // (0.73.38: Jacket, Footwear)
    g_roomFor = cfit::TOP;
    g_roomRows = {g_api->add_list(c, g_roomPage, "For", "What the sliders below set. Wear a garment, pick its place here, and it gets values of its own with the first change, remembered for it alone. "
                                  "All Other Clothes: the general values, for every garment without its own. Jacket: a jacket, coat, cardigan or zip hoodie, "
                                  "even worn over a shirt (then it has values of its own, apart from the shirt's). Footwear: the shoes you wear, for Keep Its Skin "
                                  "Mask; shoes have no bones of their own, so the sliders there set All Other Clothes' values (Room: Legs' Shoes rows among them). "
                                  "Vest: body armour, a life vest or a waistcoat, worn over the top (then the top under it keeps its own values).",
                                  kFor, 7, 0, onRoomFor, nullptr),
                  g_api->add_action(c, g_roomPage, "Back to General", "Forgets this garment's own values: it has the general ones again.", onRoomForget, nullptr),
                  g_keepItem = g_api->add_toggle(c, g_roomPage, "Keep Its Skin Mask", "For Body Under Clothes, above. Jason and Lucia each have their own. While it draws the body under "
                                                 "your clothes, the garment picked under For keeps its mask: the skin under it stays hidden, as the game has it. For clothes that "
                                                 "sit right on the skin, such as the strapless bandeau: once the skin under it is drawn, the body's nipples stand out through it, "
                                                 "and the sliders here can't move it away from the skin. Off for every garment until you set it; remembered for this garment "
                                                 "alone (garments.ini).", 0, onRoomKeep, nullptr),
                  g_api->add_action(c, g_roomPage, "Copy", "Remembers the values shown, to paste them to another garment.", onRoomCopy, nullptr),
                  g_api->add_action(c, g_roomPage, "Paste", "Gives the copied values to the garment picked under For.", onRoomPaste, nullptr),
                  g_api->add_action(c, g_roomPage, "Set All to 0", "Takes all the extra room away, for what is picked under For.", onRoomZero, nullptr),
                  g_api->add_info(c, g_roomPage, "With Their Own Values", "How many garments have their own (rooms.ini).", txtRooms, nullptr)};
    for (int k = 0; k < kParts; ++k) {
        if (k == 6 || k == 7) continue;  // (no clothes on the face; the pose and the physics are the body's)
        g_roomPart[k] = g_api->menu_create(c, (std::string("Room: ") + kPartName[k]).c_str());
        g_roomRows.push_back(g_api->add_link(c, g_roomPage, kPartName[k], "", g_roomPart[k]));
    }
    g_pagesWho = -2, g_edit = Edit{};
}
// Every tick: whose pages they are, whether one is still open, and the saving.
void editTick(int who) {
    if (who != g_pagesWho) {
        editEnd();
        g_pagesWho = who;
        g_roomShown = "?";  // (0.73.81) the page filled again: the new one's Body Under Clothes and Keep Its Skin Mask
        makeParts(who);
        for (KeroItem i : g_bodyRows) g_api->item_set_visible(C(), i, who >= 0 && g_body[who].s.ok && (i != g_bodyRows.back() || who == LUCIA) ? 1 : 0);  // (the last: each breast)
        for (KeroItem i : g_roomRows) g_api->item_set_visible(C(), i, who >= 0 && g_body[who].s.ok && (i != g_roomRows.back() || who == LUCIA) ? 1 : 0);
    }
    if (g_edit.on && g_now - g_edit.beat > ((g_api->get_state(C()) & KEROSENE_STATE_MENU_OPEN) ? 1.0 : 0.3)) editEnd();
    roomTick();
    if ((g_bodyDirty[0] || g_bodyDirty[1] || cfit::g_roomsDirty) && g_now >= g_bodySaveAt) saveNow();
}
void onPreviewStage(void*, int32_t v) { g_previewStage = std::max(0, std::min(kStages - 1, v)); }
void onReload(void*) {
    editEnd();
    loadShapes();
    g_pagesWho = -2;
    cfit::g_fits.clear(), skinmask::g_keep.clear(), skinmask::g_keepOf[0].clear(), skinmask::g_keepOf[1].clear();
    cfit::loadFits(), cfit::loadRooms(), g_roomShown = "?";
    cfit::g_fitsDirty = false, ++cfit::g_version;
    fx::loadCfg(), fx::food::loadOwn(), fx::food::loadPts(), fx::perk::load();
    notifyf("Living Large: settings files reloaded");
}
void onEffectsOff(void*, const KeroEventV1*) {
    g_enabled = false;
    news::drop("Turn Everything Off");  // (0.73.5)
    g_preview = false;
    if (g_previewRow) g_api->item_set_toggle(C(), g_previewRow, 0);  // (0.71.13) the row said On meanwhile
    cfit::clothOff("Turn Everything Off");  // (0.73.12; 0.73.13: Cloth Follows Body stops at once, its slider stays)
}

// Everything of ours out of the game: no thread, hook or pointer of it leads here afterwards. Done once per run; how long
// it took.
bool g_running = false;
// (0.50.6) the effects taken off in a guard of their own: a fault in them never skips the rest of the clean-up (hooks, saving)
bool fxOffGuarded() {  // (0.71.13) the effects' let-go in a guard of its own: a fault in the face can't skip it
    __try {
        fx::off();
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
bool effectsOffGuarded() {
    const bool fx = fxOffGuarded();
    __try {
        face::tick(true);
        cfit::tight::off();  // (0.73.41) every garment's vertices as the game has them
        return fx;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
#include "menu.inc"
DWORD cleanUp() {
    if (!g_running) return 0;
    g_running = false;
    g_keepHere = false;  // (0.73.54) before anything is let go of
    const DWORD t0 = GetTickCount();
    cfit::clothOff("switching off");  // (0.73.12; the hooks are let go of right after, and the game copies its frames again)
    cfit::detach();
    liveStopFind();
    skinmask::stop();  // (0.73.30) the search stopped, the masks put back
    unhookSaves();
    dropCandidate();
    unhookSetter();
    unhookAttrThunk();
    unhookMakeText();
    unhookRow();
    namesRestore();
    fx::food::pricesBack();
    // the game's own body back (a reload would otherwise read our values as the game's); only on the game's script thread
    if (g_gameState > 0 && !g_fault && GetCurrentThreadId() == g_tickThread) {
        if (g_main.ped) restoreHold(g_main, storeOf(g_main.ped));
        for (auto& t : g_twins) restoreHold(t, storeOf(t.ped));
        for (auto& t : g_others) restoreHold(t, modelRecord(t.ped) == t.model ? storeOf(t.ped) : 0);
        npcBack("unloading");
        cityBack("unloading");
        npcPhysOff();
    }
    fx::shop::saveVisits();
    fx::perk::g_dirty = true, fx::perk::save();
    if (g_gameState > 0 && !g_fault && GetCurrentThreadId() == g_tickThread && !effectsOffGuarded()) logf("switching off: the effects faulted on the way out; the rest is cleaned up anyway");
    face::remove();
    if (g_dirty) saveState();
    if (life::g_lifeDirty) life::saveLife();
    fx::saveMood();
    if (cfit::g_fitsDirty) cfit::saveFits();
    saveNow();
    act::report("activity (session)", false);  // (0.73.0; written only while Kerosene is there: on Insert the log is gone already)
    g_hookTried = g_attrTried = false;
    return GetTickCount() - t0;
}

}  // namespace

// (0.66.0) The mod was Heavy Weight, with its data in addons\heavy-weight\. The first time Living Large starts with an empty folder of its own,
// everything there is copied over (the old folder stays as it is, for going back), and the saved menu values are written again under the
// new page names ("Heavy Weight Food/..." as "Living Large Food/...").
namespace {
int copyTree(const std::wstring& from, const std::wstring& to) {
    CreateDirectoryW(to.c_str(), nullptr);
    WIN32_FIND_DATAW f;
    const HANDLE h = FindFirstFileW((from + L"*").c_str(), &f);
    if (h == INVALID_HANDLE_VALUE) return 0;
    int n = 0;
    do {
        const std::wstring name = f.cFileName;
        if (name == L"." || name == L"..") continue;
        if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) n += copyTree(from + name + L"\\", to + name + L"\\");
        else if (CopyFileW((from + name).c_str(), (to + name).c_str(), TRUE)) ++n;
    } while (FindNextFileW(h, &f));
    FindClose(h);
    return n;
}
void bringOver() {
    std::string dir = g_dir;
    while (!dir.empty() && (dir.back() == '\\' || dir.back() == '/')) dir.pop_back();
    const size_t cut = dir.find_last_of("\\/");
    if (cut == std::string::npos) return;
    const std::wstring old = wpath(dir.substr(0, cut + 1) + "heavy-weight\\"), now = wpath(dir + "\\");
    if (GetFileAttributesW(old.c_str()) == INVALID_FILE_ATTRIBUTES) return;
    for (const wchar_t* f : {L"state.ini", L"values.ini", L"lifestyle.ini"})
        if (GetFileAttributesW((now + f).c_str()) != INVALID_FILE_ATTRIBUTES) return;  // (already ours)
    const int n = copyTree(old, now);
    int keys = 0;
    {
        std::ifstream in(now + L"values.ini", std::ios::binary);
        const std::string was((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        in.close();
        std::set<std::string> have;
        std::vector<std::string> lines;
        for (size_t a = 0; a < was.size();) {
            size_t e = was.find('\n', a);
            if (e == std::string::npos) e = was.size();
            std::string l = was.substr(a, e - a);
            a = e + 1;
            while (!l.empty() && l.back() == '\r') l.pop_back();
            const size_t q = l.find('=');
            if (q != std::string::npos) have.insert(l.substr(0, q)), lines.push_back(l);
        }
        std::string more;
        for (const std::string& l : lines)
            if (l.rfind("Heavy Weight", 0) == 0) {
                const std::string to = "Living Large" + l.substr(12), key = to.substr(0, to.find('='));
                if (!have.count(key)) more += to + "\r\n", have.insert(key), ++keys;
            }
        if (!more.empty()) {
            std::ofstream f(now + L"values.ini", std::ios::binary | std::ios::app);
            if (!was.empty() && was.back() != '\n') f << "\r\n";
            f << more;
        }
    }
    logf("data: %d files copied from addons\\heavy-weight (it stays as it was), %d saved values under the new page names", n, keys);
}
}  // namespace

extern "C" {
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_info(KeroseneAddonInfoV1* out) {
    out->abi_major = KEROSENE_ADDON_ABI_MAJOR;
    out->abi_minor = 1;
    snprintf(out->id, sizeof out->id, "%s", WS_ID);
    snprintf(out->name, sizeof out->name, "Living Large");
    snprintf(out->version, sizeof out->version, "0.73.98");
    return KEROSENE_OK;
}

KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_init(const KeroseneApiV1* api) {
    if (!KEROSENE_API_HAS(api, item_set_saved)) return KEROSENE_UNSUPPORTED_ABI;  // Kerosene 0.10.0 and later
    g_api = api;
    void* c = api->context;
    char dir[512] = "";
    if (api->get_data_dir(c, dir, sizeof dir) != KEROSENE_OK) return KEROSENE_ERROR;
    g_dir = dir;
    bringOver();
    loadShapes();
    loadState();
    loadSlots();
    cfit::loadFits();
    cfit::loadRooms();
    fx::loadCfg();
    life::loadLife();
    fx::loadMood(), fx::food::loadOwn(), fx::food::loadPts(), fx::shop::loadVisits(), fx::perk::load();

    g_api = api = menu::begin(api);  // (rows are noted, and put on their pages at the end)
    const KeroMenu page = api->menu_create(c, "Living Large");
    const KeroMenu tools = api->menu_create(c, "Living Large Tools");
    api->add_info(c, page, "Character", "Whose body is shaped now.", txtWho, nullptr);
    api->add_info(c, page, "Fat", "The weight stage now (14 stages: Low, Medium 1-3, Chubby 1-4, High 1-5, Max).",
                  txtStage, nullptr);
    api->add_info(c, page, "Levels", "The game's own fat level (Low, Medium, High or Max: the game's four, not the mod's stages) and how many stages the mod added on top.", txtDetail, nullptr);
    api->add_info(c, page, "Other Character", "The one you aren't playing: shown at its own stage when it is around.", txtOther, nullptr);
    api->add_info(c, page, "Save", "The save slot loaded, and the playthrough it belongs to: what the mod keeps goes with each save when the game saves.", txtSlot, nullptr);
    api->add_info(c, page, "Game Record", "What the game's fitness script has on record for each character: its own level (Low, Medium, High or Max, the game's four, not the mod's "
                  "stages) and the change it will make tonight. From the game's High on, tonight's gain becomes one more stage of the mod and the game stays at High. \"looking\": still being found.", txtLive, nullptr);
    const KeroItem en = api->add_toggle(c, page, "Enabled", "Off: the game's own body.", 1, onEnabled, nullptr);
    static const char* const kProfiles[] = {"Full", "Visual Only", "Static Body"};
    const KeroItem pr = api->add_list(c, page, "Mod Profile", "Full: everything on. Visual Only: the body still gains and loses with the weight, but none of the "
                                      "gameplay changes (the Effects page is off). Static Body: the body at Max (Body Shapes) is always shown, whatever the weight, "
                                      "and no gameplay changes either.", kProfiles, 3, 0, onProfile, nullptr);
    const KeroItem hs = api->add_toggle(c, page, "Hold This Size", "The body stays at the size it is now, with every profile: no weight gained or lost, and the game's nightly "
                                        "change is held. Meals still fill the stomach and show on the belly, and every effect goes on. Tools > Gain One Stage and Lose One Stage still work.", 0, onHold, nullptr);
    api->add_info(c, page, "Held At", "The size Hold This Size keeps.", txtHold, nullptr);
    const KeroItem nm = api->add_toggle(c, page, "Stage Names In Fitness App",
                                        "The Fitness app's Body Fat line and the pause menu's show the stage (e.g. Chubby 2) instead of the game's level.", 1, onNames, nullptr);
    const KeroItem fd = api->add_toggle(c, page, "Fitness App Details", "Under Body Fat in the Fitness app: weight, the next stage and how far, this week's change, waist, how full, conditioning, mood, sleep, Out of Shape and today's calories. "
                                        "Needs Stage Names In Fitness App.", 1, [](void*, int32_t v) { g_fitMore = v != 0; }, nullptr);
    const KeroItem cf = api->add_toggle(c, page, "Clothes Fit",
                                        "Clothes fitted per garment (Clothes page), shoulders and arms further out as the stage grows (how much: Body Shapes). From Chubby 1 on.", 1, onFit, nullptr);
    const KeroItem bp = api->add_toggle(c, page, "Body Physics", "The belly, breasts and butt swing as the body moves, and the clothes over them too: nothing at the game's own sizes, more with every stage (how much: Body Shapes). Needs Clothes Fit on.", 1, onBelly, nullptr);
    const KeroItem ut = api->add_float(c, page, "Chest Shape Under Tops", "How much of the mod's own chest shape (Breast Size, Roundness, Upper and Bottom, Left and Right) shows while a top or dress is worn. Lower: "
                                       "the clothes fit closer. Higher: fuller, but tops clip or stand off.", 100.f, 0.f, 100.f, 5.f, "%.0f%%",
                                       [](void*, float v) { cfit::g_underTop.store(std::isfinite(v) ? std::max(0.f, std::min(100.f, v)) * 0.01f : 1.f), cfit::g_refreshAt = 0, cfit::g_checkAt = 0; }, nullptr);
    const KeroItem bs = api->add_float(c, page, "Breast Slider Strength", "How much the breast sliders in Body Shapes do (Fat, Size, Roundness, Height, Spacing, Upper and Bottom, Left and Right), most of all at the early stages. "
                                       "100: as before 0.56.", 200.f, 100.f, 300.f, 10.f, "%.0f%%",
                                       [](void*, float v) { shape::g_strong.store(std::isfinite(v) ? std::max(100.f, std::min(300.f, v)) * 0.01f : 2.f), cfit::g_refreshAt = 0, cfit::g_checkAt = 0; }, nullptr);
    const KeroItem fc = api->add_float(c, page, "Clothes Follow Chest", "How far clothes go out with the mod's chest shape. Lower it when they float off the skin, raise it when skin shows through.", 100.f, 0.f, 200.f, 5.f, "%.0f%%",
                                       [](void*, float v) { cfit::g_followChest.store(std::isfinite(v) ? std::max(0.f, std::min(200.f, v)) * 0.01f : 1.f); }, nullptr);
    const KeroItem jm = api->add_float(c, page, "Clothes Move Together", "How much the rest of a jacket or top goes along where a slider moves one part of it: chest, sides, shoulders, belly. 0: only that part, as it was.", 100.f, 0.f, 100.f, 5.f, "%.0f%%",
                                       [](void*, float v) { cfit::g_joinMuch.store(std::isfinite(v) ? std::max(0.f, std::min(100.f, v)) * 0.01f : 1.f); }, nullptr);
    const KeroItem jf = api->add_float(c, page, "Clothes Region Size", "How far around that part they go along, less and less.", 20.f, 15.f, 50.f, 1.f, "%.0f cm",
                                       [](void*, float v) { cfit::g_joinFar.store(std::isfinite(v) ? std::max(15.f, std::min(50.f, v)) * 0.01f : 0.2f); }, nullptr);
    const KeroItem so = api->add_toggle(c, page, "Cloth Stretch", "Experimental. A top spans from one breast to the other and hangs below them, as cloth does, instead of lying close in between. Tops, dresses and jackets; not bras and swimwear.", 1,
                                        [](void*, int32_t on) { cfit::g_spanOn = on != 0; }, nullptr);
    const KeroItem sm = api->add_float(c, page, "Cloth Stretch Between", "Experimental. 0: as it was. 100: straight across. Above: a little further out than that.", 100.f, 0.f, 150.f, 5.f, "%.0f%%",
                                       [](void*, float v) { cfit::g_spanMid.store(std::isfinite(v) ? std::max(0.f, std::min(150.f, v)) * 0.01f : 1.f); }, nullptr);
    const KeroItem sl = api->add_float(c, page, "Cloth Stretch Below", "Experimental. How much the cloth hangs from the breasts to the belly. 0: close to the body, as it was. 100: straight down to it.", 40.f, 0.f, 100.f, 5.f, "%.0f%%",
                                       [](void*, float v) { cfit::g_spanLow.store(std::isfinite(v) ? std::max(0.f, std::min(100.f, v)) * 0.01f : 0.4f); }, nullptr);
    const KeroItem je = api->add_float(c, page, "Jacket Edges Follow Chest", "The edges of an open jacket and what lies between the breasts go out with the chest. Only over another top. Below 0: the other way. "
                                       "0: as before 0.59.", 100.f, -200.f, 200.f, 5.f, "%.0f%%",
                                       [](void*, float v) { cfit::g_frontMuch.store(std::isfinite(v) ? std::max(-200.f, std::min(200.f, v)) * 0.01f : 1.f); }, nullptr);
    const KeroItem fh = api->add_float(c, page, "Clothes Follow Hips", "The same for the hips and the butt.", 100.f, 0.f, 200.f, 5.f, "%.0f%%",
                                       [](void*, float v) { cfit::g_followHips.store(std::isfinite(v) ? std::max(0.f, std::min(200.f, v)) * 0.01f : 1.f); }, nullptr);
    const KeroItem cb = api->add_float(c, page, "Clothes Cover Belly", "Clothes below and over the front of the belly (trousers' waist, a top's hem) are kept outside its skin "
                                       "at every stage: how far out they sit there, against how far the skin has come out. 100: as far, and a little more. Raise it when the belly still comes "
                                       "through, lower it when they stand off. 0: off.", 100.f, 0.f, 300.f, 10.f, "%.0f%%",
                                       [](void*, float v) { cfit::g_cover.store(std::isfinite(v) ? std::max(0.f, std::min(300.f, v)) * 0.01f : 1.f), cfit::g_refreshAt = 0, cfit::g_checkAt = 0; }, nullptr);
    const KeroItem fw = api->add_float(c, page, "Clothes Follow Belly Swing", "How far the clothes over the belly go with its swing, as the skin below them goes. Raise it when the belly comes "
                                       "through a waistband or a hem as she walks or runs; lower it when they stand off. 0: they don't swing.", 100.f, 0.f, 150.f, 5.f, "%.0f%%",
                                       [](void*, float v) { cfit::g_followSwing.store(std::isfinite(v) ? std::max(0.f, std::min(150.f, v)) * 0.01f : 1.f); }, nullptr);
    const KeroItem rb = api->add_float(c, page, "Clothes Room Behind", "Centimetres of room between the butt and the clothes over it, at Max; half at the first stages. All of it for dresses, skirts and robes, "
                                       "less for tops and trousers. More if skin comes through, less if clothes stand off. Needs Body Physics.", 1.f, 0.f, 15.f, 0.5f, "%.1f cm",
                                       [](void*, float v) { cfit::g_behind.store(std::isfinite(v) ? std::max(0.f, std::min(15.f, v)) * 0.01f : 0.01f), ++g_rows[0].version, ++g_rows[1].version; }, nullptr);  // (0.73.3: to 15, was 5; the garments' rows show it)
    const KeroItem cfb = api->add_float(c, page, "Cloth Follows Body", "How far simulated cloth (a robe's or a dress's loose lower part) is pushed out behind the butt. The game works that cloth out "
                                        "from its own copies of the animation, which never got the mod's shape, so the butt came through. This pushes the clothes' bones behind the butt straight back in "
                                        "those copies, and gives them the butt's own bones as the mod has them. 100: as far as the butt's skin has come out. 200: twice that. "
                                        "The butt only; the legs' cloth is left as the game has it. 0: off, and the game's own copies come back the next frame.", 100.f, 0.f, 200.f, 10.f, "%.0f%%",
                                        [](void*, float v) { cfit::cloth::g_folPct.store(std::isfinite(v) ? std::max(0.f, std::min(200.f, v)) * 0.01f : 0.f); }, nullptr);  // (0.73.13)
    const KeroItem crt = api->add_float(c, page, "Cloth Room From Butt", "Room between the butt and simulated cloth behind it (a robe's or a dress's loose lower part), on top of Cloth Follows Body: "
                                        "the cloth is held this much further out, so the two don't touch and the butt comes through less. Works only while Cloth Follows Body is above 0; "
                                        "the whole push stays at most 15 cm. About 1 cm is a good start; more if skin still shows through, less if the cloth stands off. 0: off.", 0.5f, 0.f, 5.f, 0.1f, "%.1f cm",
                                        [](void*, float v) { cfit::cloth::g_roomButt.store(std::isfinite(v) ? std::max(0.f, std::min(5.f, v)) * 0.01f : 0.f); }, nullptr);  // (0.73.22)
    const KeroItem cfl = api->add_float(c, page, "Cloth Follows Belly", "How far simulated cloth in front of the belly (a hoodie's or a jacket's hem) is pushed out over it. The game works that cloth "
                                        "out from its own copies of the animation, which never got the mod's shape, so the belly came through. This pushes the worn clothes' bones in front of the belly "
                                        "out in those copies, along the skin's way out. 100: as far as the belly's skin has come out. 200: twice that. 0: off.", 100.f, 0.f, 200.f, 10.f, "%.0f%%",
                                        [](void*, float v) { cfit::cloth::g_bellyPct.store(std::isfinite(v) ? std::max(0.f, std::min(200.f, v)) * 0.01f : 0.f); }, nullptr);  // (0.73.18)
    const KeroItem crl = api->add_float(c, page, "Cloth Room From Belly", "Room between the belly and simulated cloth over it (a hoodie's or a jacket's hem), on top of Cloth Follows Belly: "
                                        "the hem is held this much further out along the skin's way out, as she stands and as the belly swings, so the two don't touch and the belly clips through less. "
                                        "Works only while Cloth Follows Belly is above 0; the whole push stays at most 20 cm. About 1 cm is a good start; up to 2 cm if the belly still shows "
                                        "through as she moves, less if the hem stands off. 0: off.", 0.5f, 0.f, 5.f, 0.1f, "%.1f cm",
                                        [](void*, float v) { cfit::cloth::g_roomBelly.store(std::isfinite(v) ? std::max(0.f, std::min(5.f, v)) * 0.01f : 0.f); }, nullptr);  // (0.73.22)
    const KeroItem bsc = api->add_float(c, page, "Belly Shape in Cloth", "Lets simulated cloth in front of the belly (a hoodie's or a jacket's hem) follow the belly's shape and swing. The game works "
                                        "that cloth out from its own copies of the animation; this writes into them what the mod does to the belly's own bones and to the clothes' bones in front of "
                                        "the belly and the waist: where each is and how it is turned, as 0.73.13 did, but for the belly alone (never the legs, the butt or the chest). "
                                        "100: all of it. 200: twice as far. If the cloth stutters, lower it. 0: off.", 100.f, 0.f, 200.f, 10.f, "%.0f%%",
                                        [](void*, float v) { cfit::cloth::g_shapePct.store(std::isfinite(v) ? std::max(0.f, std::min(200.f, v)) * 0.01f : 0.f); }, nullptr);  // (0.73.28)
    const KeroItem tsc = api->add_float(c, page, "Top Shape in Cloth", "Lets the simulated cloth of a jacket, a hoodie or a top (an open front, the hood, the shoulders, the sleeves) follow its own "
                                        "bones as the mod moves them: Room in Clothes rows and the clothes following her shape. Those bones carry solid parts too; without this the solid part "
                                        "moves and the cloth hung beside it stays where the game has it, a sharp step between the two. This writes into the game's copies of the animation "
                                        "what the mod does to the clothes' own bones above the waist (the chest, the upper back, the shoulders, the neck, the armpits, the arms): where each "
                                        "is and how it is turned. Never the waist, the hips or the legs (Belly Shape in Cloth and Cloth Follows Body have those). 100: all of it. 200: twice "
                                        "as far. If the cloth stutters or flaps, lower it. 0: off.", 100.f, 0.f, 200.f, 10.f, "%.0f%%",
                                        [](void*, float v) { cfit::cloth::g_topPct.store(std::isfinite(v) ? std::max(0.f, std::min(200.f, v)) * 0.01f : 0.f); }, nullptr);  // (0.73.45)
    const KeroItem hp = api->add_toggle(c, page, "Arms Avoid Hips", "Each arm is pushed softly off its own hip, butt and thigh when they come too close. How close they may come: "
                                        "Body Shapes. Needs Clothes Fit on.", 1, onHips, nullptr);
    for (KeroItem i : {en, pr, hs, nm, fd, cf, bp, ut, bs, fc, jm, jf, so, sm, sl, je, fh, cb, fw, rb, cfb, crt, cfl, crl, bsc, tsc, hp}) api->item_set_saved(c, i, 1);
    fx::makePage(c, page);
    life::makeScale(c, page);
    life::makePage(c, page);
    makeCity(c, page);
    fx::makeMood(c, page);
    fx::makeStatus(c, page);
    makePages(c, page);
    api->add_info(c, page, "Clothes Fit Now", "What Clothes Fit does now: how far clothes stand off the body at the furthest point, how far the skin goes in under them, the shoulder width added and how far the arms are held out.", txtFit, nullptr);
    const KeroMenu clothes = api->menu_create(c, "Living Large Clothes");
    api->add_link(c, page, "Clothes Now Worn", "A size for each garment, remembered for it.", clothes);
    static const char* const kSlot[cfit::LAYERS] = {"Top, Dress or Skirt", "Bottoms", "Bra"};
    static const char* const kRows[cfit::LAYERS][5] = {{"Top", "Top Size", "Top Belly", "Belly Under Top", "Chest Under Top"},
                                                            {"Bottoms", "Bottoms Size", "Bottoms Belly", "Belly Under Bottoms", ""}, {"Bra", "Bra Size", "", "", "Chest Under Bra"}};
    for (int l = 0; l < cfit::LAYERS; ++l) {
        void* u = reinterpret_cast<void*>(intptr_t(l));
        SlotRows& s = g_rows[l];
        s.head = api->add_header(c, clothes, kSlot[l]);
        s.name = api->add_info(c, clothes, kRows[l][0], "The garment (its model's name), and what it shares its bones with: garments worn over each other get the "
                               "largest size any of them has.", txtGarment, u);
        if (l != cfit::BRA)
            s.under = api->add_float(c, clothes, kRows[l][3], "While this is worn, the belly's skin goes in by this much of what the stage added; the garment stays as it is. "
                                     "For clothes that cover the belly.", 0.f, 0.f, cfit::kUnderMost, 1.f, "-%.0f%%", onGarmentUnder, u);
        if (l != cfit::BOTTOM)
            s.chest = api->add_float(c, clothes, kRows[l][4], "The same for the breasts: their skin goes in while this is worn. Bras hang on it in part and go in a little too.",
                                     0.f, 0.f, cfit::kUnderMost, 1.f, "-%.0f%%", onGarmentChest, u);
        static const char* const kButt[] = {"Butt Under Top", "Butt Under Bottoms"};
        static const char* const kHips[] = {"Top Hips", "Bottoms Hips"};
        if (l != cfit::BRA) {
            s.butt = api->add_float(c, clothes, kButt[l], "The same for the butt: its skin goes in while this is worn.", 0.f, 0.f, cfit::kButtMost, 1.f, "-%.0f%%",
                                    onGarmentButt, u);
            s.hips = api->add_float(c, clothes, kHips[l], "The garment itself smaller at the hips and butt: many dresses and pants puff out there at high stages.", 0.f, 0.f,
                                    cfit::kUnderMost, 1.f, "-%.0f%%", onGarmentHips, u);
            s.love = api->add_float(c, clothes, l == cfit::TOP ? "Love Handles With Top" : "Love Handles With Bottoms", "While this is worn, the stage's love handles "
                                    "(body.love_handles) are this much smaller, on her and on the garment.", 0.f, 0.f, 100.f, 5.f, "-%.0f%%", onGarmentLove, u);
        }
        if (l == cfit::TOP)
            s.arms = api->add_float(c, clothes, "Arms Under Top", "The same for the upper arms: their skin goes in below the sleeves while this is worn.", 0.f, 0.f,
                                    cfit::kUnderMost, 1.f, "-%.0f%%", onGarmentArms, u);
        s.size = api->add_float(c, clothes, kRows[l][1], "This garment's shape is this much larger than the body's, all over.", 0.f, 0.f, 10.f, 0.5f, "+%.1f%%",
                                onGarmentSize, u);
        if (l != cfit::BRA)
            s.belly = api->add_float(c, clothes, kRows[l][2], "More of it at the front of the waist only, on top of the size.", 0.f, 0.f, 15.f, 0.5f, "+%.1f%%",
                                     onGarmentBelly, u);
    }
    api->add_action(c, clothes, "Back to Defaults", "Forgets the sizes of what is worn now.", onGarmentReset, nullptr);
    api->add_link(c, page, "Tools", "Change the stage by hand, preview stages, reload settings files.", tools);

    api->add_action(c, tools, "Tire Feet and Thighs", "Sore feet and back, and chafed thighs, at 90 % at once, for both characters: to see Sore Feet and Back and Chafing without the long walk.", [](void*) { for (auto& w : fx::g_tired) w.sore = w.chafe = 90.f; }, nullptr);
    api->add_action(c, tools, "Rest Feet and Thighs", "Sore feet and back, and chafed thighs, back to none at once, for both characters.", [](void*) { for (auto& w : fx::g_tired) w = fx::Tired{}; }, nullptr);
    api->add_info(c, tools, "Playthrough", "Which playthrough is played. Each save carries the number of the one it was made in (the saves from before 0.73.55: 1), "
                  "and loading a save makes its number the one played. After a new game it says so here when no save was loaded.", txtPlay, nullptr);  // (0.73.55)
    api->add_action(c, tools, "Start a New Playthrough", "For a new game: the mod starts from zero for it. Both characters at the game's own level with no stages added, "
                    "each at that stage's weight, day 1, fitness from the game's muscle level, an empty stomach, a fresh mood, and no perks, restaurant visits, "
                    "outfits, rides or foods yet. Your settings stay. Nothing is deleted: each save keeps what the mod had for it, and loading one brings its "
                    "playthrough back. The next save carries the new number. Press twice within 10 seconds.", play::onNew, nullptr);
    api->add_action(c, tools, "Gain One Stage", "The played character one stage heavier now, kept like a real gain. With Calories and Weight on, the scale goes to that stage's weight. Works with Hold This Size too.", onGain, nullptr);
    api->add_action(c, tools, "Lose One Stage", "The played character one stage lighter now, kept. With Calories and Weight on, the scale goes with it.", onLose, nullptr);
    api->add_action(c, tools, "Back to the Game's Level", "Takes off every stage the mod added: the played character goes back to the game's own level (Levels shows both). Kept. With Calories and Weight on, the scale goes back with it.", onResetExtra, nullptr);
    g_previewRow = api->add_toggle(c, tools, "Preview", "The body shows the stage picked in Preview Stage instead of the real one. Only the look: the stage, the weight and the effects stay as they are, and nothing is saved. Preview Past Max goes over it. Off: the real body.", 0, onPreview, nullptr);
    static const char* names[kStages];
    for (int i = 0; i < kStages; ++i) names[i] = kStageName[i];
    api->add_list(c, tools, "Preview Stage", "The stage shown while Preview is on.", names, kStages, 0, onPreviewStage, nullptr);
    static const char* const kPast[] = {"Off", "+50%", "+100%", "+150%"};
    api->add_list(c, tools, "Preview Past Max", "The body at Max and this much bigger again, to see where more weight would go. Only the look, nothing saved; it goes over Preview. "
                  "Fat grows the way Body Shapes and Where Weight Goes send it, the face up to 30 % more, the swing up to 25 %. Off: the real body.",
                  kPast, 4, 0, onPast, nullptr);
    api->add_info(c, tools, "Past Max Now", "What Preview Past Max shows, and how many sliders reached the most the mod allows.", txtPast, nullptr);
    api->add_action(c, tools, "List What Is Drawn", "Writes every model on your body's skeleton and every piece worn to the log (ViceHook.log), to see how the game builds the body under these clothes.", onListDrawn, nullptr);
    api->add_action(c, tools, "Test Game Subtitles", "A test of the game's own subtitles, through ViceHook: four short lines at the bottom of the screen over about 15 s, each written to the log. "
                    "Not saved.", subtest::onAsk, nullptr);  // (0.73.0)
    api->add_action(c, tools, "Test Game Notices", "A test of the game's own tip, toast and hint boxes, and of colour codes in subtitles, hints and toasts: 13 lettered steps over about 50 s, "
                    "each written to the log. Note which ones show, where, and which in colour. Not saved.", notest::onAsk, nullptr);  // (0.73.1)
    api->add_action(c, tools, "Reset Tips", "Forgets which tips were shown (tips.ini): each one shows again, once, as things happen.", tips::onReset, nullptr);  // (0.73.5)
    api->add_action(c, tools, "Show a Tip Now", "The next tip in the list, at once, to read the wording. It isn't marked as seen. Each press goes one further, then starts over.", [](void*) { tips::g_showAsk.store(true); }, nullptr);
    api->add_action(c, tools, "Test Butt Bones", "Pushes the clothes' other bones below the waist (not Butt Follow's) 10 cm straight back: all of them for 8 seconds, then each alone for 3, named on screen and in the log. Shows which part of the cloth each one moves. Press again to stop.", [](void*) { cfit::g_probeAsk.store(true); }, nullptr);
    api->add_action(c, tools, "Probe Cloth Copies", "Looks, without changing anything, at where the game's cloth gets the body from: for the bones around the hips and thighs, "
                    "where the skeleton has each one and where the game's copies of the animation have it, and what Cloth Follows Body wrote there, bone by bone. "
                    "Stand still for 5 seconds, then walk for 5. Written to cloth_probe.txt in the mod's folder. Press again to stop.", [](void*) { cfit::cloth::g_probeAsk.store(true); }, nullptr);  // (0.73.12)
    // (0.73.30-0.73.41: Test Skin Masks was here; 0.73.42: Room in Clothes > Body Under Clothes, saved)
    api->add_toggle(c, tools, "Build Her Again", "For Room in Clothes > Body Under Clothes. The game hides the skin under clothes when it builds her look, not when a mask "
                    "changes later. With this on, each time Body Under Clothes clears masks or puts them back, her look is built again a moment later from what she "
                    "wears (the same pieces), the way Kerosene's Wear Their Look does it, so the change shows at once. Off: it shows only once the game builds her "
                    "again (a scene), and her own copies of the masks are searched for instead (a few seconds). For tests. Not saved.", 1,
                    [](void*, int32_t v) { skinmask::g_rebuildOn.store(v != 0); }, nullptr);  // (0.73.39)
    api->add_action(c, tools, "Cycle Through Tips", "Every tip in turn, one each 10 seconds, to see them all as the game shows them. None is marked as seen. Press again to stop.", [](void*) { tips::g_cycleAsk = true; }, nullptr);  // (0.73.5)
    const KeroItem fl = api->add_toggle(c, tools, "Free Look in Scenes", "Experimental. While the game plays a scene with the character (the shower at home locks the camera), a camera of this mod "
                                        "takes over where the scene's was: the mouse or right stick circles her, L2 zooms in and R2 out. The move stick gives the game's camera back, "
                                        "and so does her walking off at the end of the scene. "
                                        "Off: as the game has it.", 0, [](void*, int32_t v) { g_freeLook.store(v != 0); }, nullptr);  // (0.73.8)
    api->item_set_saved(c, fl, 1);
    // (0.73.66) the log's detail. (0.73.90) Off for a new install (early access): the log stays small on players' PCs. A saved
    // value (on, as in development) is kept.
    const KeroItem dl = api->add_toggle(c, tools, "Detailed Log", "The mod's lines in Kerosene's log about what each feature did and found, for finding what went wrong. "
                                        "Turn it on before you play the part that went wrong, then send the log. "
                                        "Off: only its start and what failed. Either way, your own folder shows as %USERPROFILE% in the log.", 0,
                                        [](void*, int32_t v) { g_detailLog.store(v != 0); }, nullptr);
    api->item_set_saved(c, dl, 1);
    api->add_action(c, tools, "Reload Settings Files", "Reads garments.ini, rooms.ini, effects.ini, foods.ini and the bodies (the folders presets and defaults) again, after a change by hand.", onReload, nullptr);
    life::makeTools(c, tools);
    menu::finish(c);

    api->subscribe(c, KEROSENE_EVENT_EFFECTS_OFF, onEffectsOff, nullptr);
    api->register_tick(c, tick, nullptr);
    g_running = true;
    g_keepHere = true;  // (0.73.54)
    fx::g_leftUndone = false;  // (0.73.56) what an earlier start left on is looked for again (a switch off and on in Kerosene too)
    const bool early = !g_patched.empty();
    if (hookSaves()) logf("save watch: %d import(s) of CreateFileW in the layer hooked%s", int(g_patched.size() + g_patched2.size()), early ? " since the plugin was loaded" : "");
    else logf("save watch: CreateFileW import not found: stages are not kept per save");
    logAlways("Living Large 0.73.98 started (data: %s)", dir);
    return KEROSENE_OK;
}

KEROSENE_EXPORT void KEROSENE_CALL kerosene_addon_shutdown(void) {
    const DWORD ms = cleanUp();
    logf("switched off in %lu ms", ms);
    g_api = nullptr;
}

// Insert: ViceHook frees the plugins without a word to Kerosene's addons (kerosene_addon_shutdown isn't called), so what
// we put into the game is taken out here. Kerosene may be gone already: nothing of its API is used.
BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID exiting) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_moduleAt = GetTickCount64();  // (0.73.55) at the game's start the menus come before the first character; on Insert it comes at once
        hookSaves();  // "Continue" reads its save before Kerosene starts the addon
        // (0.73.25) ViceHook's unload handler (0.10.0 on, looked up): on the script thread just before a reload frees this copy, while natives
        // still work. The food coma's sway and the free camera are let go there
        using Reg = void (*)(HMODULE, void (*)());
        if (const HMODULE vh = GetModuleHandleW(L"ViceHook.dll"))
            if (const Reg reg = reinterpret_cast<Reg>(reinterpret_cast<void*>(GetProcAddress(vh, "unloadHandlerRegister")))) reg(module, [] { if (g_running) fx::swayUnload(), freeLookOff("Insert"); });  // (0.73.79: the shelf's part gone)  // (0.73.56: and the food coma's sway)
    } else if (reason == DLL_PROCESS_DETACH && !exiting) {
        g_detaching = true;
        g_api = nullptr;
        cleanUp();
        unhookSaves();  // (cleanUp does nothing if the addon was never started)
    }
    return TRUE;
}
}
