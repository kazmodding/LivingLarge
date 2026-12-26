// Living Large: a body of their own for people in the city (0.54.0): only arithmetic, so that it can be tried outside the game.
// The same person (seed) always gets the same: how heavy, and where it goes. Raising the share adds people and changes nobody who already had one.
struct CityBody { bool in = false; float weight = 0, top = 1; float part[5] = {1, 1, 1, 1, 1}; };  // part: belly and back, hips and legs, chest, arms and shoulders, neck
// (top, 0.73.51: how far towards the body at Max, and past it, anyone may go: 1 up to Heaviest 100, past it Heaviest / 100, so 200 lets the heaviest go
// twice as far from their own body as the body at Max is; the game's controls stop at kCtlMax)
uint32_t cityMix(uint32_t h) { h ^= h >> 16, h *= 0x85EBCA6Bu, h ^= h >> 13, h *= 0xC2B2AE35u; return h ^ (h >> 16); }
float cityRnd(uint32_t seed, uint32_t n) { return float(cityMix(seed + n * 0x9E3779B9u) >> 8) / 16777216.f; }
CityBody cityBody(uint32_t seed, int share, int most) {  // percent, percent
    CityBody b;
    b.in = cityRnd(seed, 1) * 100.f < float(share) && most > 0;
    const float u = cityRnd(seed, 2);
    b.weight = (0.10f + 0.90f * std::pow(u, 1.7f)) * float(most) / 100.f;  // most of them a little to clearly heavier, few very heavy
    b.top = std::max(1.f, float(most) / 100.f);  // (0.73.51)
    for (int i = 0; i < 5; ++i) b.part[i] = 0.72f + 0.56f * cityRnd(seed, 10 + uint32_t(i));
    return b;
}
int cityPart(uint32_t id) {
    static const char* const kIn[5][8] = {{"belly", "love", "back"}, {"hip", "butt", "thigh", "calf"}, {"chest", "breast", "cleavage"}, {"shoulder", "upper", "forearm"}, {"neck"}};
    for (const Control& c : kControls)
        if (c.more == id || (c.less && c.less == id))
            for (int g = 0; g < 5; ++g) for (const char* s : kIn[g]) if (s && !strncmp(c.key, s, strlen(s))) return g;
    return 0;
}
Vec cityWant(const Vec& own, const Vec& most, const CityBody& b) {  // from their own body towards the one at Max
    Vec out;
    for (auto& kv : own) {
        const auto it = most.find(kv.first);
        if (it == most.end() || kindOf(kv.first) == K_MUSCLE) continue;
        const float v = clampCtl(lerp(kv.second, it->second, std::min(b.top, b.weight * b.part[cityPart(kv.first)])));
        if (std::fabs(v - kv.second) > 1e-4f) out[kv.first] = v;
    }
    return out;
}
