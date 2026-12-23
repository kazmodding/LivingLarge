// Living Large: skin on skin (0.39.0), inside namespace fx. The soft slap and plop of thighs, butt and chest with the steps, made by the mod. Each one is
// made from noise and a falling tone (slapWave); three of each kind and loudness, left and right.
enum Flesh { THIGHS, CHEEKS, CHEST_, FLESH };
// One of them, stereo, 44100 a second. loud: 0-1, the peak; high: times the pitch; cloth: 0 bare, 1 under thick clothes; pan: -1 left, 1 right.
constexpr int kSlapRate = 44100, kSlapLong = 5733;
void slapWave(Flesh what, float loud, float high, float cloth, float wet, float pan, uint32_t seed, int16_t* out) {
    auto noise = [&] { seed = seed * 1664525u + 1013904223u; return float(int32_t(seed)) / 2147483648.f; };
    static const float kHz[FLESH] = {880.f, 620.f, 470.f}, kLow[FLESH] = {190.f, 125.f, 105.f}, kFade[FLESH] = {0.013f, 0.019f, 0.022f}, kPlop[FLESH] = {0.45f, 0.75f, 0.85f};
    const float hz = kHz[what] * high * (1.f + 0.25f * wet), low = kLow[what] * high, fade = kFade[what] * (1.f + 0.3f * wet);
    const float second = 0.017f + 0.016f * std::fabs(noise()), less = 0.30f + 0.35f * std::fabs(noise());  // the flesh meets twice: pl-ap
    const float w = 6.2831853f * hz / kSlapRate, q = 0.75f, al = std::sin(w) / (2.f * q), a0 = 1.f + al, b0 = al / a0, a1 = -2.f * std::cos(w) / a0, a2 = (1.f - al) / a0;
    const float soft = 1.f - std::exp(-6.2831853f * (4200.f - 3000.f * std::min(1.f, cloth)) / kSlapRate);
    float x1 = 0, x2 = 0, y1 = 0, y2 = 0, lp = 0, lq = 0, ph = 0, top = 1e-6f;
    static float s[kSlapLong];
    for (int i = 0; i < kSlapLong; ++i) {
        const float t = float(i) / kSlapRate, t2 = t - second;
        const float env = std::min(1.f, t / 0.0012f) * std::exp(-t / fade) + (t2 > 0 ? less * std::min(1.f, t2 / 0.002f) * std::exp(-t2 / (1.5f * fade)) : 0.f);
        const float x = noise() * env, y = b0 * x - b0 * x2 - a1 * y1 - a2 * y2;
        x2 = x1, x1 = x, y2 = y1, y1 = y;
        ph += low * (1.f + 1.1f * std::exp(-t / 0.012f)) / kSlapRate;  // the plop: a low tone that falls
        const float v = 2.2f * y + kPlop[what] * std::sin(6.2831853f * ph) * std::min(1.f, t / 0.003f) * std::exp(-t / 0.032f);
        lp += (v - lp) * soft, lq += (lp - lq) * soft;
        s[i] = lq * (i > kSlapLong - 600 ? float(kSlapLong - i) / 600.f : 1.f), top = std::max(top, std::fabs(s[i]));
    }
    const float k = std::min(1.f, std::max(0.f, loud)) * 32000.f / top, l = 1.f - 0.45f * std::max(0.f, pan), r = 1.f + 0.45f * std::min(0.f, pan);
    for (int i = 0; i < kSlapLong; ++i) out[i * 2] = int16_t(s[i] * k * l), out[i * 2 + 1] = int16_t(s[i] * k * r);
}
// The same from a recording (0.42.0): its pitch, how loud, how dull through the cloth, and where.
void slapFrom(const std::vector<int16_t>& real, float loud, float high, float cloth, float pan, int16_t* out) {
    const float soft = 1.f - std::exp(-6.2831853f * (16000.f - 11000.f * std::min(1.f, cloth * 1.3f)) / kSlapRate);
    static float s[kSlapLong];
    float lp = 0, lq = 0, top = 1e-6f;
    for (int i = 0; i < kSlapLong; ++i) {
        const float at = float(i) * high;
        const size_t j = size_t(at);
        const float v = j + 1 < real.size() ? (float(real[j]) + (float(real[j + 1]) - float(real[j])) * (at - float(j))) / 32768.f : 0.f;
        lp += (v - lp) * soft, lq += (lp - lq) * soft;
        s[i] = lq * (i > kSlapLong - 600 ? float(kSlapLong - i) / 600.f : 1.f), top = std::max(top, std::fabs(s[i]));
    }
    const float k = std::min(1.f, std::max(0.f, loud)) * 32000.f / top, l = 1.f - 0.45f * std::max(0.f, pan), r = 1.f + 0.45f * std::min(0.f, pan);
    for (int i = 0; i < kSlapLong; ++i) out[i * 2] = int16_t(s[i] * k * l), out[i * 2 + 1] = int16_t(s[i] * k * r);
}
std::vector<uint8_t> slapFile(Flesh what, float loud, float high, float cloth, float wet, float pan, uint32_t seed, const std::vector<int16_t>* real = nullptr) {
    std::vector<uint8_t> f(44 + size_t(kSlapLong) * 4);
    auto put = [&](size_t at, uint32_t v, int bytes) { for (int i = 0; i < bytes; ++i) f[at + size_t(i)] = uint8_t(v >> (8 * i)); };
    memcpy(&f[0], "RIFF", 4), put(4, uint32_t(f.size() - 8), 4), memcpy(&f[8], "WAVEfmt ", 8), put(16, 16, 4), put(20, 1, 2), put(22, 2, 2), put(24, kSlapRate, 4);
    put(28, kSlapRate * 4, 4), put(32, 4, 2), put(34, 16, 2), memcpy(&f[36], "data", 4), put(40, uint32_t(kSlapLong) * 4, 4);
    std::vector<int16_t> s(size_t(kSlapLong) * 2);
    if (real) slapFrom(*real, loud, high, cloth, pan, s.data());
    else slapWave(what, loud, high, cloth, wet, pan, seed, s.data());
    memcpy(&f[44], s.data(), s.size() * 2);
    return f;
}
#ifndef SLAP_TEST
const std::vector<std::vector<int16_t>>& recorded(const std::string& name);  // people.inc
int g_skin = 100, g_stepEarly = 60;  // percent; 0: off. milliseconds
double g_voiceUntil = 0;  // another sound of the body plays until then
std::atomic<int> g_slapsPlayed{0};
// One of them: how loud (1: a sprint at Max), and which foot (-1 left, 1 right, 0 both). From small files, made when first needed, as the other body
// sounds: Windows holds nothing of ours when the plugin goes. One is left out while another sound of the body still plays, never the other way round.
void slap(Flesh what, float loud, int side) {
    using Play = BOOL(WINAPI*)(LPCWSTR, HMODULE, DWORD);
    static const Play play = [] { const HMODULE m = LoadLibraryW(L"winmm.dll"); return m ? reinterpret_cast<Play>(GetProcAddress(m, "PlaySoundW")) : nullptr; }();
    // Under clothes it is duller and quieter. What is worn on the legs is known, not how long it is.
    const bool over = !std::string(cfit::wornName(what == CHEST_ ? 0 : 1)).empty(), dress = what != CHEST_ && !over && !std::string(cfit::wornName(0)).empty();
    const int cloth = over ? 2 : dress ? 1 : 0;
    loud *= 0.34f * float(g_skin) / 100.f * (1.f - 0.10f * cloth) * (g_run.sweat > 40.f ? 1.3f : 1.f) * (0.88f + 0.24f * rnd01());
    if (g_now < g_voiceUntil) return;
    if (g_skin <= 0 || !play || !std::isfinite(loud) || loud < 0.006f) return;
    // twelve steps of loudness, each a quarter softer than the one above; three of each kind, so that no two in a row are the same
    const int step = std::max(0, std::min(17, int(std::lround(std::log(0.9f / std::min(0.9f, loud)) / 0.2877f))));
    static int last = 0;
    const auto& real = recorded("clap");  // (0.42.1: one set for all of it)
    const int many = real.empty() ? 3 : int(real.size());
    last = many < 2 ? 0 : (last + 1 + std::min(many - 2, int(rnd01() * float(many - 1)))) % many;
    char name[64];
    snprintf(name, sizeof name, "skin_%d%d%d_%02d%c.wav", int(what), last, cloth, step, side < 0 ? 'l' : side > 0 ? 'r' : 'm');
    static std::map<std::string, bool> made;
    const std::wstring folder = wpath(g_dir + "sounds"), path = wpath(g_dir + "sounds\\" + name);
    if (!made[name]) {
        CreateDirectoryW(folder.c_str(), nullptr);
        const uint32_t seed = 1000u + uint32_t(what) * 97u + uint32_t(last) * 13u + uint32_t(side + 1) * 7u;
        const std::vector<uint8_t> b = slapFile(what, 0.9f * std::pow(0.75f, float(step)), real.empty() ? 0.92f + 0.08f * float(last) : 0.97f + 0.03f * float((last + side + 1) % 3), 0.3f * float(cloth), 0.3f, float(side) * 0.5f, seed, real.empty() ? nullptr : &real[size_t(last)]);
        std::ofstream f(path, std::ios::binary | std::ios::trunc);
        if (!f || !f.write(reinterpret_cast<const char*>(b.data()), std::streamsize(b.size()))) return;
        made[name] = true;
    }
    if (play(path.c_str(), nullptr, 0x00020000 | 0x0001 | 0x0002)) g_slapsPlayed.fetch_add(1);  // (the step before may be cut short: every step is heard)
}
// Every update: what the steps set off.
void slapTick(const Move& m, float part, bool foot, bool run, bool sprint) {
    const float size = part > 0 ? 0.20f + 0.80f * part : 0.f, pace = sprint ? 1.f : run ? 0.70f : 0.24f + 0.35f * std::min(1.5f, g_sneakNow);  // (0.73.0: Loud Sneaking)
    if (size > 0 && g_skin > 0 && foot) {
        // one clap for each foot that lands, and nothing else of the steps (0.42.1)
        static int64_t heard = 0;
        cfit::g_stepLead.store(std::max(0, std::min(200, g_stepEarly)), std::memory_order_relaxed);
        const int64_t strike = cfit::g_strikes.load(std::memory_order_relaxed);
        if (strike != heard && m.v[0] * m.v[0] + m.v[1] * m.v[1] > 0.25f) slap(THIGHS, size * pace * (1.f + 0.5f * std::fabs(m.slope)), strike & 1 ? 1 : -1);
        heard = strike;
        if (m.sat) slap(CHEEKS, size * 0.9f, 0);
        static double landed = 0;
        if (g_run.landedAt > landed) { if (landed > 0 || g_now - g_run.landedAt < 0.2) slap(CHEEKS, size * 1.2f, 0); landed = g_run.landedAt; }
    }
    static int told = 0;
    if (g_slapsPlayed.load() >= 20 && !told) told = 1, logf("skin sounds: 20 played");
}
#endif
