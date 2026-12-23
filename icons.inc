// Living Large: the status icons (0.38.0). Only arithmetic: each is drawn here, white on nothing, and written as a PNG of 64 by 64 that
// ViceHook's overlay can show. Nothing of the game's and no file to ship. x to the right, y down, the middle at 0, the edges at 1.
namespace icons {
enum Icon { WEIGHT, FOOD, MOOD_LOW, MOOD_MID, MOOD_HIGH, FEET, CHAFE, TIGHT, SLEEP, HEART, CRAVE, HEAT, BREATH, SEAT, COMA, SOAK, ICONS };
const char* const kFile[ICONS] = {"weight", "food", "mood_low", "mood_mid", "mood_high", "feet", "chafe", "tight", "sleep", "heart", "crave", "heat", "breath", "seat", "coma", "soak"};
constexpr int kSize = 64;
inline bool disc(float x, float y, float cx, float cy, float rx, float ry) { const float a = (x - cx) / rx, b = (y - cy) / ry; return a * a + b * b <= 1.f; }
inline bool box(float x, float y, float x0, float y0, float x1, float y1, float r = 0.f) {
    const float a = std::max(std::max(x0 + r - x, x - x1 + r), 0.f), b = std::max(std::max(y0 + r - y, y - y1 + r), 0.f);
    return x >= x0 && x <= x1 && y >= y0 && y <= y1 && a * a + b * b <= r * r + 1e-6f;
}
inline float lineTo(float x, float y, float x0, float y0, float x1, float y1) {  // how far from a line
    const float dx = x1 - x0, dy = y1 - y0, t = std::min(1.f, std::max(0.f, ((x - x0) * dx + (y - y0) * dy) / std::max(1e-6f, dx * dx + dy * dy)));
    const float a = x - x0 - t * dx, b = y - y0 - t * dy;
    return std::sqrt(a * a + b * b);
}
inline bool ring(float x, float y, float cx, float cy, float r, float w) { return std::fabs(std::sqrt((x - cx) * (x - cx) + (y - cy) * (y - cy)) - r) <= w; }
inline bool inside(Icon i, float x, float y) {
    const float pi = 3.14159265f, ax = std::fabs(x);
    switch (i) {
        case WEIGHT: {  // a scale: the plate, and a dial with its needle cut out
            const bool body = box(x, y, -0.78f, -0.70f, 0.78f, 0.74f, 0.22f), dial = disc(x, y, 0, -0.12f, 0.46f, 0.40f) && y < 0.02f;
            return body && !(dial && lineTo(x, y, 0, 0.02f, 0.18f, -0.34f) > 0.06f);
        }
        case FOOD: {  // fork and knife
            const bool fork = lineTo(x, y, -0.36f, 0.0f, -0.36f, 0.78f) < 0.10f || (y > -0.80f && y < -0.28f && (lineTo(x, y, -0.60f, -0.75f, -0.60f, -0.2f) < 0.065f || lineTo(x, y, -0.36f, -0.75f, -0.36f, -0.2f) < 0.065f || lineTo(x, y, -0.12f, -0.75f, -0.12f, -0.2f) < 0.065f)) ||
                              (disc(x, y, -0.36f, -0.28f, 0.305f, 0.36f) && y > -0.28f);
            const bool knife = lineTo(x, y, 0.36f, 0.1f, 0.36f, 0.78f) < 0.10f || (disc(x, y, 0.27f, 0.10f, 0.36f, 0.92f) && x > 0.27f && y < 0.14f);
            return fork || knife;
        }
        case MOOD_LOW: case MOOD_MID: case MOOD_HIGH: {
            const bool eyes = disc(ax, y, 0.31f, -0.22f, 0.11f, 0.15f);
            bool mouth = false;
            if (i == MOOD_MID) mouth = ax < 0.40f && std::fabs(y - 0.36f) < 0.07f;
            else if (i == MOOD_HIGH) mouth = ax < 0.50f && y > 0.10f && ring(x, y, 0, 0.02f, 0.46f, 0.075f);
            else mouth = ax < 0.42f && y < 0.58f && ring(x, y, 0, 0.74f, 0.44f, 0.075f);
            return disc(x, y, 0, 0, 0.86f, 0.86f) && !eyes && !mouth;
        }
        case FEET: {  // a footprint
            const bool sole = disc(x, y, 0.02f, -0.12f, 0.40f, 0.40f) || disc(x, y, 0.08f, 0.52f, 0.28f, 0.34f) || (y > -0.1f && y < 0.55f && x > -0.20f && x < 0.36f && x > -0.26f + 0.10f * y);
            return sole || disc(x, y, -0.36f, -0.66f, 0.17f, 0.20f) || disc(x, y, -0.02f, -0.74f, 0.12f, 0.15f) || disc(x, y, 0.25f, -0.66f, 0.10f, 0.13f) || disc(x, y, 0.45f, -0.50f, 0.09f, 0.11f);
        }
        case CHAFE: {  // two thighs, and what they do to each other
            const bool legs = lineTo(ax, y, 0.52f, -0.62f, 0.46f, 0.66f) < 0.28f - 0.06f * y;
            const bool flash = lineTo(x, y, 0.07f, -0.62f, -0.07f, -0.22f) < 0.06f || lineTo(x, y, -0.07f, -0.22f, 0.07f, 0.06f) < 0.06f || lineTo(x, y, 0.07f, 0.06f, -0.05f, 0.46f) < 0.06f;
            return (legs && ax > 0.22f) || flash;
        }
        case TIGHT: {  // a shirt with its buttons
            const bool shirt = box(x, y, -0.48f, -0.62f, 0.48f, 0.76f, 0.10f) || (lineTo(ax, y, 0.34f, -0.46f, 0.78f, -0.12f) < 0.20f);
            const bool neck = disc(x, y, 0, -0.66f, 0.24f, 0.22f), open = std::fabs(x) < 0.035f && y > -0.3f;
            bool buttons = false;
            for (float b : {-0.18f, 0.14f, 0.46f}) buttons = buttons || disc(x, y, 0.f, b, 0.12f, 0.12f);
            bool rims = false;
            for (float b : {-0.18f, 0.14f, 0.46f}) rims = rims || disc(x, y, 0.f, b, 0.07f, 0.07f);
            return shirt && !neck && !((open || buttons) && !rims);
        }
        case SLEEP: {  // a moon and a z
            const bool moon = disc(x, y, -0.18f, 0.08f, 0.70f, 0.70f) && !disc(x, y, 0.14f, -0.10f, 0.60f, 0.60f);
            const bool z = (box(x, y, 0.20f, -0.50f, 0.74f, -0.36f)) || box(x, y, 0.20f, 0.02f, 0.74f, 0.16f) || lineTo(x, y, 0.66f, -0.42f, 0.28f, 0.08f) < 0.075f;
            return moon || z;
        }
        case HEART: {
            const float u = ax, v = -y * 1.02f + 0.06f;
            const bool heart = disc(u, y, 0.36f, -0.26f, 0.41f, 0.40f) || (y > -0.16f && u < 0.755f * (0.80f - y) / 0.96f + 0.02f && v > -0.80f);
            const float p = x < -0.30f ? 0.02f : x < -0.14f ? 0.02f - (x + 0.30f) * 2.4f : x < 0.06f ? -0.36f + (x + 0.14f) * 3.5f : x < 0.20f ? 0.34f - (x - 0.06f) * 2.3f : 0.02f;
            return heart && std::fabs(y - p) > (std::fabs(x) < 0.30f ? 0.13f : 0.06f);
        }
        case CRAVE: {  // a burger
            const bool top = disc(x, y, 0, -0.10f, 0.80f, 0.62f) && y < -0.14f, meat = box(x, y, -0.84f, 0.02f, 0.84f, 0.26f, 0.12f), low = box(x, y, -0.78f, 0.40f, 0.78f, 0.70f, 0.14f);
            const bool seeds = disc(x, y, -0.34f, -0.40f, 0.08f, 0.05f) || disc(x, y, 0.04f, -0.54f, 0.08f, 0.05f) || disc(x, y, 0.38f, -0.36f, 0.08f, 0.05f);
            return (top && !seeds) || meat || low;
        }
        case HEAT: {  // the sun
            const float a = std::atan2(y, x), r = std::sqrt(x * x + y * y), k = std::fabs(std::remainder(a, pi / 4.f)) * r;
            return r < 0.42f || (r > 0.56f && r < 0.88f && k < 0.085f);
        }
        case BREATH: {  // lungs
            const bool pipe = box(x, y, -0.07f, -0.82f, 0.07f, -0.12f, 0.06f) || lineTo(ax, y, 0.f, -0.16f, 0.26f, 0.04f) < 0.07f;
            const bool lung = disc(ax, y, 0.44f, 0.16f, 0.36f, 0.62f) && ax > 0.15f && !(ax < 0.30f && y < 0.02f);
            return pipe || (lung && lineTo(ax, y, 0.f, -0.16f, 0.26f, 0.04f) > 0.10f);
        }
        case SEAT: {  // a steering wheel
            const bool spokes = box(x, y, -0.66f, -0.14f, 0.66f, 0.12f) || box(x, y, -0.12f, 0.f, 0.12f, 0.70f);
            return ring(x, y, 0, 0, 0.74f, 0.12f) || (spokes && x * x + y * y < 0.56f) || disc(x, y, 0, 0, 0.26f, 0.26f);
        }
        case SOAK: {  // (0.73.1) a drop, and a smaller one beside it
            const bool big = disc(x, y, -0.10f, 0.30f, 0.50f, 0.50f) || (y > -0.84f && y <= 0.30f && std::fabs(x + 0.10f) <= 0.50f * (y + 0.84f) / 1.14f);
            const bool shine = disc(x, y, -0.30f, 0.34f, 0.09f, 0.16f);
            const bool drop2 = disc(x, y, 0.62f, 0.52f, 0.20f, 0.20f) || (y > 0.10f && y <= 0.52f && std::fabs(x - 0.62f) <= 0.20f * (y - 0.10f) / 0.42f);
            return (big && !shine) || drop2;
        }
        default: {  // COMA: a spiral
            const float r = std::sqrt(x * x + y * y), a = std::atan2(y, x) / (2.f * pi);
            const float turn = std::remainder(r / 0.30f - a, 1.f);
            return r < 0.84f && (std::fabs(turn) < 0.24f || r < 0.08f);
        }
    }
}
// 0-255: how much of each pixel is covered.
std::vector<uint8_t> cover(Icon i) {
    std::vector<uint8_t> a(size_t(kSize) * kSize);
    for (int y = 0; y < kSize; ++y)
        for (int x = 0; x < kSize; ++x) {
            int n = 0;
            for (int s = 0; s < 16; ++s) n += inside(i, (float(x) + (float(s % 4) + 0.5f) * 0.25f) / (kSize * 0.5f) - 1.f, (float(y) + (float(s / 4) + 0.5f) * 0.25f) / (kSize * 0.5f) - 1.f);
            a[size_t(y) * kSize + size_t(x)] = uint8_t(n * 255 / 16);
        }
    return a;
}
std::vector<uint8_t> png(Icon i) {
    const std::vector<uint8_t> a = cover(i);
    std::vector<uint8_t> raw, f;
    for (int y = 0; y < kSize; ++y) {
        raw.push_back(0);
        for (int x = 0; x < kSize; ++x) raw.insert(raw.end(), {255, 255, 255, a[size_t(y) * kSize + size_t(x)]});
    }
    auto be = [](std::vector<uint8_t>& to, uint32_t v) { for (int s = 24; s >= 0; s -= 8) to.push_back(uint8_t(v >> s)); };
    auto chunk = [&](const char* kind, const std::vector<uint8_t>& d) {
        be(f, uint32_t(d.size()));
        const size_t from = f.size();
        f.insert(f.end(), kind, kind + 4), f.insert(f.end(), d.begin(), d.end());
        uint32_t c = 0xFFFFFFFFu;
        for (size_t k = from; k < f.size(); ++k) {
            c ^= f[k];
            for (int b = 0; b < 8; ++b) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
        }
        be(f, ~c);
    };
    f = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    std::vector<uint8_t> h;
    be(h, kSize), be(h, kSize), h.insert(h.end(), {8, 6, 0, 0, 0});
    chunk("IHDR", h);
    const uint16_t n = uint16_t(raw.size());  // (16448: one stored block)
    std::vector<uint8_t> z = {0x78, 0x01, 0x01, uint8_t(n), uint8_t(n >> 8), uint8_t(~n), uint8_t(uint16_t(~n) >> 8)};
    z.insert(z.end(), raw.begin(), raw.end());
    uint32_t s1 = 1, s2 = 0;
    for (uint8_t b : raw) s1 = (s1 + b) % 65521u, s2 = (s2 + s1) % 65521u;
    be(z, (s2 << 16) | s1);
    chunk("IDAT", z), chunk("IEND", {});
    return f;
}
// How bad something is, 0-3, from three limits; it only gets better again some way below a limit, so that nothing flickers.
int levelOf(float x, float one, float two, float three, int was) {
    const float back = 0.04f * std::fabs(three);
    int l = 0;
    for (float t : {one, two, three}) { if (x >= t - (was > l ? back : 0.f)) ++l; else break; }
    return l;
}
}  // namespace icons
