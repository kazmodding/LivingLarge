// (0.73.41) Room in Clothes on a garment's own vertices, for the clothes that hang on the skin's bones.
// Tight clothes hang on the skin's own bones (measured from the game's models: sports bottoms 85 %, a slim T-shirt 93 %), so the
// rows that move the clothes' bones (Inner and Outer Thigh Depth, Pelvis Size and Height, Armpit Fix, Shoulder Fix) have nothing
// to move on them: whatever moves those bones moves the skin with them. These rows move such a garment's vertices instead, by how
// much of each vertex hangs on the skin's bones of that place: out along its normal (the thighs: only the side facing the other
// leg, or the side away from it), or up. The part of a vertex on the clothes' own bones is left to the bone rows, as before.
// What the game has (1.0.2.1, read in the running game 2026-12-24, as vicerpf reads the model files):
// - a part's drawable (modelName's holder): +0x50 its model list (+0 the models, +8 their count); a model: +0x08 its geometries
//   (count +0x36), +0x28 the name hashes of its bones (count +0x14; there when +0x31 & 0x34 is 4), a bone number is a place there;
// - a geometry: +0x08 its vertex buffer: +0x08 its size in 4-byte words, +0x0C 4, +0x18 the data, +0x40 the declaration (52 stream
//   offsets, sizes at +0xD0, formats at +0x104). Positions: stream 0 at +0x80, 8 bytes (format 0x10: fields of 24, 24 and 16 bits;
//   offsets at +0x60 of the data, axis order +0x6C, scales +0x70); normals: stream 4, 4 bytes (0x29: octahedral); bone numbers:
//   streams 20 and 21 (four bytes), weights 16 and 17. The packed range is exactly the mesh's: anything pushed out of it gets
//   a wider range, as the faces' buffers do.
// - the layer copies a buffer to the card when it is made; face::sendLike has it send one again, from its object.
// - a garment is drawn at three levels of detail (sports bottoms: 359, 2059 and 2765 vertices), each a drawable of its own; her
//   skeleton holds the lowest one's part. The look's draw table (main heap) keeps the three side by side, 0x18 bytes apart: looked
//   for once per outfit, a few MB each frame (resident pages only), until found.
// The vertices are the model's own: anyone else wearing the same garment gets the same room. Everything is put back at 0, when the
// garment comes off, when the mod is off and on unload; a buffer is written only while it holds what we found or wrote last.
// (0.73.43) Every other Room in Clothes row too (the user: on the sports bottoms only Pelvis Size moved; the butt rows and the rest did
// nothing, as they move the clothes' own bones). A vertex's part on the skin's bones goes as a clothes bone at its place would, by
// room::move: its place at rest (the model is in the skeleton's root frame, the rows' too: x left, y back, z up, from the root at the
// pelvis), its normal for "out", and each skin bone's name made into the clothes bone's there (asGarment) for the limb rows.
namespace tight {
constexpr int kR = 6;
enum How { PUSH_OUT, PUSH_INNER, PUSH_OUTER, PUSH_UP, PUSH_DOWNOUT };  // (OUT is a Windows macro)
struct Def { const char* key; const char* words; How how; };
// The skin's bones of each place (lower case, as room::limbShare reads them); gm_ bones are the bone rows'.
const Def kDefs[kR] = {{"clothes.thigh_inner", "thigh hamstring quadricep", PUSH_INNER},
                       {"clothes.thigh_outer", "thigh hamstring quadricep", PUSH_OUTER},
                       {"clothes.pelvis_size", "pelvis hipside hipfront", PUSH_OUT},
                       {"clothes.pelvis_height", "pelvis hipside hipfront", PUSH_UP},
                       {"clothes.armpit", "armpit", PUSH_DOWNOUT},  // (0.73.44: by the place below, not the words)
                       {"clothes.shoulder", "deltoid humerushead:5 trapezius:5", PUSH_OUT}};
int rowIx(int r) {
    static const std::array<int, kR> at = [] {
        std::array<int, kR> a{};
        for (int j = 0; j < kR; ++j) {
            a[size_t(j)] = -1;
            for (int i = 0; i < room::kN; ++i) if (!strcmp(room::kRows[i].key, kDefs[j].key)) a[size_t(j)] = i;
        }
        return a;
    }();
    return r >= 0 && r < kR ? at[size_t(r)] : -1;
}
float muchOf(int r) { const int i = rowIx(r); return i >= 0 ? room::kRows[i].much : 0.f; }
// (0.73.44) Armpit Fix: down and out (away from the body's middle), by the place, not the bones. Before, it went along the normal by the
// vertex's share on the armpit's skin bones: the user saw nothing; the crop top's highest level had 491 such vertices and moved 15 mm at 175 %,
// its lowest level none (there the armpit hangs on other bones), and "latissimus" reached down the side of the top. Her skin's armpit
// (mh_l_armpit's skin, where its share is above 0.3) lies at x 0.15..0.17, y 0.01..0.03, z 0.29..0.31; a top's armhole lower, the crop
// top's mostly at x 0.14..0.18, z 0.21..0.28: the middle between, at 1, fading out over a few cm around (the sleeve 5 cm further out a fifth).
inline float armpitAt(const float* p) {
    const float dx = (std::fabs(p[0]) - 0.16f) / 0.04f, dy = (p[1] - 0.015f) / 0.05f, dz = (p[2] - 0.27f) / 0.055f;
    const float w = std::exp(-(dx * dx + dy * dy + dz * dz));
    return w < 0.03f ? 0.f : w;
}
inline float val(const room::Vals& v, int i) { return i >= 0 && i < room::kN && std::isfinite(v[size_t(i)]) ? v[size_t(i)] : 0.f; }
// (0.73.43) A row that moves something: Butt Tip, Chest Reach and the feet move nothing by themselves (much 0)
bool active(const room::Vals& v) {
    for (int i = 0; i < room::kN; ++i) if (room::kRows[i].much != 0 && val(v, i) != 0) return true;
    return false;
}
// Changed enough to write again: the rows that move, and Chest Reach, which widens the breast rows
bool same(const room::Vals& a, const room::Vals& b) {
    for (int i = 0; i < room::kN; ++i)
        if ((room::kRows[i].much != 0 || i == room::reachRow()) && std::fabs(val(a, i) - val(b, i)) >= 0.0005f) return false;
    return true;
}
// (0.73.43) A skin bone's name as the clothes' bone at a vertex's place would have it (room::move's limb rows go by those names: "_thigh0",
// "calf", "upperarm01_cf", "delt", "_trap" ...): the upper or the lower thigh by its height (a trousers' Thigh01 rest at 21-23 cm below the
// pelvis, Thigh02 at 36-38), the side of the limb by its normal (front _cf, back _cb, inner _i, outer _o). One the limb rows don't name
// stays as it is and takes the rows by its place alone. p: the vertex's place, m: its normal.
// The side of a limb a vertex faces (0 _o, 1 _i, 2 _cf, 3 _cb) and the lower thigh: all of the vertex asGarment() goes by
inline int ringOf(const float* p, const float* m) {
    const float lat = m[0] * (p[0] >= 0 ? 1.f : -1.f), fwd = -m[1];
    return std::fabs(lat) > std::fabs(fwd) ? (lat > 0 ? 0 : 1) : (fwd > 0 ? 2 : 3);
}
inline bool lowOf(const float* p) { return p[2] < -0.30f; }
std::string asGarment(const std::string& n, const float* p, const float* m) {
    auto has = [&](const char* w) { return n.find(w) != std::string::npos; };
    const std::string pre = std::string("gm_x_") + (has("_l_") ? "l_" : has("_r_") ? "r_" : "c_");
    static const char* const kRing[4] = {"_o", "_i", "_cf", "_cb"};
    const char* ring = kRing[ringOf(p, m)];
    if (has("thigh") || has("hamstring") || has("quadricep"))
        return pre + (lowOf(p) ? "thigh02" : "thigh01") + (has("hamstring") ? "_cb" : has("quadricep") ? "_cf" : has("inner") ? "_i" : has("side") ? "_o" : ring);
    if (has("knee")) return pre + "knee";
    if (has("calf")) return pre + "calf01" + ring;
    if (has("bicep")) return pre + "upperarm01_cf";
    if (has("tricep")) return pre + "upperarm01_cb";
    if (has("humerushead")) return pre + "delt_o";
    if (has("upperarm")) return pre + (has("upperarmlo") ? "upperarm02" : "upperarm01") + ring;
    if (has("deltoid")) return pre + (has("front") ? "delt_f" : has("back") ? "delt_b" : "delt_o");
    if (has("armpit")) return pre + "armpit";
    if (has("elbow")) return pre + "elbow";
    if (has("forearm")) return pre + "forearm01";
    if (has("wrist")) return pre + "wrist";
    if (has("trap")) return pre + "trap";
    if (has("neck")) return pre + "neck";
    return n;
}
struct Ask { uintptr_t draw = 0; std::string model; room::Vals v{}; };  // (0.73.43: every row's value, not the six alone)
std::vector<Ask> g_ask;
bool g_asked = false, g_dead = false;
uintptr_t g_skel = 0;
uint64_t g_sig = 0;
std::map<uint32_t, std::string> g_names;  // her skeleton's bones by name hash, lower case

struct Geo {
    uintptr_t vb = 0, vd = 0;
    uint32_t words = 0, n = 0, order = 0;
    std::vector<uint8_t> own, put;     // +0x60 to the end of the positions: as found, and as we wrote it last (empty: the game's own there)
    std::vector<float> at, nrm, share; // positions and normals (3 a vertex), each row's share (kR a vertex)
    std::vector<float> fade;           // (0.73.47) how much of its move a vertex takes, by its neighbours (kFadeBelow); empty: all of it
    std::vector<std::string> tn;       // (0.73.43) the names its vertices' skin bones go by, as the clothes' bones there (asGarment)
    std::vector<room::Named> tnN;      // what of each the rows go by, worked out once
    std::vector<uint32_t> skAt;        // each vertex's first entry in sk (n + 1 of them)
    std::vector<std::pair<uint16_t, float>> sk;  // its share on the skin's bones, by those names (places in tn)
    int moved = 0, flipped = 0;  // (0.73.43) flipped: normals turned round (an inside face's)
    bool dead = false;
};
struct Lod {
    uintptr_t draw = 0;
    std::vector<Geo> geo;
    room::Vals is{};
    int verts = 0, skinVerts = 0;
    float skinShare = 0;  // (0.73.47) how much of it hangs on the skin's bones, all vertices together (1 a vertex)
    int lone = 0;         // (0.73.47) vertices on the skin's bones among the garment's own, left where they are (kFadeBelow)
    bool read = false;
    int moved = 0;       // (0.73.43) the last write's: vertices moved, how far at most, a buffer found changed
    float most = 0;
    bool lost = false;
};
struct Gar {
    std::string model;
    uintptr_t draw = 0;      // the part's drawable (her skeleton's)
    std::vector<Lod> lod;    // lod[0]: that one; the others once found
    int find = 0;            // 0 not looked for, 1 looking, 2 found, -1 not found
    uintptr_t tableAt = 0;   // (0.73.79) where its entry in the look's draw table was found: looked at again for a close-up level (+hi)
    double recheck = 0;      // (0.73.79) when to look there again
    double goneTill = 0;     // (0.73.87) its drawable is gone: looked at again then, not every update
    bool saidNear = false;   // (0.73.79) the names next to it, once, for the log
    double since = 0;        // when it was first looked for
    room::Vals want{};
    bool worn = false, skin = false;
    double saidAt = -10;     // (0.73.42) one log line for all its levels, at most every 2 s; the last one held until then
    std::string said;
};
std::vector<Gar> g_g;

// ---- reading ----
std::string nameAt(uintptr_t draw) {  // the drawable's model name, up to ".#"
    uintptr_t p = 0;
    char s[112] = {};
    if (!sureRd(draw + 0xA8, p) || p < 0x10000) return "";  // (0.73.87: sure, it is asked of drawables that may be gone)
    sureText(p, s, sizeof s);
    const char* dot = strstr(s, ".#");
    return dot ? std::string(static_cast<const char*>(s), dot) : "";
}
void names(const Skel& s) {
    g_names.clear();
    eachPart(s, [&](uintptr_t, uintptr_t list, uint16_t n, uint32_t) {
        for (uint16_t j = 0; j < n; ++j) {
            char nm[64];
            if (!boneName(list + size_t(j) * 0x50, nm, sizeof nm) || !nm[0]) continue;
            for (char* c = nm; *c; ++c) *c = char(tolower(uint8_t(*c)));
            g_names[joaat(nm)] = nm;
        }
    });
}
inline float clamp01(float x) { return x < 0 ? 0.f : x > 1 ? 1.f : x; }
const int kIdx[3][3] = {{2, 1, 0}, {1, 2, 0}, {0, 1, 2}};  // by the axis order: which field each of x, y, z is
const double kMax[3] = {16777215.0, 16777215.0, 65535.0};
void unpackAt(const uint8_t* span, uint32_t n, uint32_t order, std::vector<float>& at) {
    float h[7];
    memcpy(h, span, 12), memcpy(h + 3, span + 0x10, 12);
    at.resize(size_t(n) * 3);
    for (uint32_t i = 0; i < n; ++i) {
        uint64_t q;
        memcpy(&q, span + 0x20 + size_t(i) * 8, 8);
        const double f[3] = {double((q >> 8) & 0xFFFFFF), double(((q >> 32) & 0xFFFF) << 8 | (q & 0xFF)), double(q >> 48)};
        for (int a = 0; a < 3; ++a) {
            const int k = kIdx[order][a];
            at[size_t(i) * 3 + size_t(a)] = float(double(h[k]) + f[k] * double(h[3 + k]));
        }
    }
}
// Positions into a copy of the span: the header's range kept for each field the new places fit in, else made to fit them.
void packAt(const std::vector<float>& at, uint32_t n, uint32_t order, std::vector<uint8_t>& span) {
    float o[3], s[3];
    memcpy(o, span.data(), 12), memcpy(s, span.data() + 0x10, 12);
    for (int k = 0; k < 3; ++k) {
        int a = 0;
        while (kIdx[order][a] != k) ++a;
        float lo = 1e9f, hi = -1e9f;
        for (uint32_t i = 0; i < n; ++i) lo = std::min(lo, at[size_t(i) * 3 + size_t(a)]), hi = std::max(hi, at[size_t(i) * 3 + size_t(a)]);
        const double top = double(o[k]) + double(s[k]) * kMax[k];
        if (lo < o[k] || hi > top) o[k] = lo, s[k] = float(std::max(1e-9, double(hi) - double(lo)) / kMax[k]);
    }
    memcpy(span.data(), o, 12), memcpy(span.data() + 0x10, s, 12);
    for (uint32_t i = 0; i < n; ++i) {
        uint64_t f[3];
        for (int a = 0; a < 3; ++a) {
            const int k = kIdx[order][a];
            f[k] = uint64_t(std::min(kMax[k], std::max(0.0, std::floor((double(at[size_t(i) * 3 + size_t(a)]) - double(o[k])) / double(s[k]) + 0.5))));
        }
        const uint64_t q = f[0] << 8 | (f[1] & 0xFF) | (f[1] >> 8) << 32 | f[2] << 48;
        memcpy(span.data() + 0x20 + size_t(i) * 8, &q, 8);
    }
}
// One geometry of a model whose bone k has the shares sh[k * kR + r]. False: not one this can move.
bool readGeo(uintptr_t g, const std::vector<float>& sh, const std::vector<std::string>& skin, Geo& e) {
    uintptr_t decl = 0;
    uint16_t stride = 0;
    if (!rd(g + 8, e.vb) || e.vb < 0x10000 || !rd(e.vb + 0x18, e.vd) || e.vd < 0x10000 || !rd(e.vb + 0x40, decl) || decl < 0x10000 || !rd(e.vb + 8, e.words) ||
        !rd(e.vb + 0xC, stride) || stride != 4 || e.words == 0 || e.words > (16u << 20))
        return false;
    uint8_t d[0x138];
    if (!peek(decl, d, sizeof d)) return false;
    uint32_t off[52];
    memcpy(off, d, sizeof off);
    const uint8_t* sz = d + 0xD0;
    const uint8_t* ty = d + 0x104;
    if (sz[0] != 8 || ty[0] != 0x10 || off[0] != 0x80 || sz[4] != 4 || ty[4] != 0x29) return false;
    uint32_t gap = UINT32_MAX;
    for (int k = 1; k < 52; ++k) if (sz[k] && off[k] > off[0]) gap = std::min(gap, off[k] - off[0]);
    if (gap == UINT32_MAX || gap % 8 || gap / 8 == 0) return false;
    e.n = gap / 8;
    uint64_t end = 0;
    for (int k = 0; k < 52; ++k) if (sz[k]) end = std::max(end, uint64_t(off[k]) + uint64_t(sz[k]) * e.n);
    if (end != uint64_t(e.words) * 4) return false;  // the streams fill the buffer exactly: the count is right
    // Bone numbers (vicerpf's forms): 1 a byte (0x3E), 1 a u16 (0x39), 4 bytes (0x1E), 4 u16 (0x0C), 4 u32 of which the low 12 bits (0x03)
    int width[2] = {}, count[2] = {};
    for (int set = 0; set < 2; ++set) {
        const int js = 20 + set, ws = 16 + set;
        if (!sz[js]) continue;
        const uint8_t a = sz[js], t = ty[js];
        if (a == 1 && t == 0x3E) width[set] = 1, count[set] = 1;
        else if (a == 2 && t == 0x39) width[set] = 2, count[set] = 1;
        else if (a == 4 && t == 0x1E) width[set] = 1, count[set] = 4;
        else if (a == 8 && t == 0x0C) width[set] = 2, count[set] = 4;
        else if (a == 16 && t == 0x03) width[set] = 4, count[set] = 4;
        else return false;
        if (!(sz[ws] == 0 || (sz[ws] == 4 && ty[ws] == 0x1C))) return false;
    }
    if (!sz[20]) return false;  // follows no bone
    const size_t span = 0x20 + size_t(e.n) * 8;
    e.own.resize(span);
    if (!peek(e.vd + 0x60, e.own.data(), span) || !rd(e.vd + 0x6C, e.order) || e.order > 2) return false;
    std::vector<uint32_t> nr(e.n);
    std::vector<uint8_t> jb[2], wb[2];
    if (!peek(e.vd + off[4], nr.data(), size_t(e.n) * 4)) return false;
    for (int set = 0; set < 2; ++set) {
        if (!sz[20 + set]) continue;
        jb[set].resize(size_t(e.n) * sz[20 + set]);
        if (!peek(e.vd + off[20 + set], jb[set].data(), jb[set].size())) return false;
        if (sz[16 + set]) {
            wb[set].resize(size_t(e.n) * 4);
            if (!peek(e.vd + off[16 + set], wb[set].data(), wb[set].size())) return false;
        }
    }
    unpackAt(e.own.data(), e.n, e.order, e.at);
    e.nrm.resize(size_t(e.n) * 3), e.share.assign(size_t(e.n) * kR, 0.f);
    e.tn.clear(), e.sk.clear(), e.skAt.assign(size_t(e.n) + 1, 0), e.flipped = 0;
    const size_t bones = sh.size() / kR;
    bool any = false;
    std::vector<std::pair<uint32_t, float>> raw;  // (0.73.43) each vertex's bones and weights (0-255), from rawAt[i]
    std::vector<uint32_t> rawAt(size_t(e.n) + 1, 0);
    std::vector<float> totals(e.n, 0.f);
    std::vector<double> mid;                       // each bone's middle: where its vertices lie, by their weights (x, y, z, weight)
    for (uint32_t i = 0; i < e.n; ++i) {
        const uint32_t w = nr[i], bits = w >> 31 ? 10 : 8, mx = (1u << bits) - 1;
        float x = float(w & mx) / float(mx) * 2.f - 1.f, y = float((w >> bits) & mx) / float(mx) * 2.f - 1.f;
        const float z = 1.f - std::fabs(x) - std::fabs(y), fold = std::max(-z, 0.f);
        x -= std::copysign(fold, x), y -= std::copysign(fold, y);
        const float l = std::sqrt(x * x + y * y + z * z);
        float* m = &e.nrm[size_t(i) * 3];
        if (l > 0) m[0] = x / l, m[1] = y / l, m[2] = z / l;
        else m[0] = m[1] = 0, m[2] = 1;
        float total = 0, part[kR] = {};
        rawAt[i] = uint32_t(raw.size());
        for (int set = 0; set < 2; ++set) {
            if (jb[set].empty()) continue;
            const uint8_t* jp = jb[set].data() + size_t(i) * sz[20 + set];
            for (int k = 0; k < count[set]; ++k) {
                uint32_t j = 0;
                memcpy(&j, jp + size_t(k) * size_t(width[set]), size_t(width[set]));
                if (width[set] == 4) j &= 0xFFF;
                const uint32_t wt = wb[set].empty() ? (k == 0 ? 255u : 0u) : wb[set][size_t(i) * 4 + size_t(k)];
                if (!wt) continue;
                total += float(wt);
                if (j < bones)
                    for (int r = 0; r < kR; ++r) part[r] += float(wt) * sh[size_t(j) * kR + size_t(r)];
                raw.push_back({j, float(wt)});
                if (mid.size() < size_t(j + 1) * 4) mid.resize(size_t(j + 1) * 4, 0.0);
                for (int a = 0; a < 3; ++a) mid[size_t(j) * 4 + size_t(a)] += double(wt) * double(e.at[size_t(i) * 3 + size_t(a)]);
                mid[size_t(j) * 4 + 3] += double(wt);
            }
        }
        totals[i] = total;
        if (total <= 0) continue;
        for (int r = 0; r < kR; ++r) if ((e.share[size_t(i) * kR + size_t(r)] = part[r] / total) > 0.001f) any = true;
    }
    rawAt[e.n] = uint32_t(raw.size());
    // (0.73.43) "Out" the same way on both faces of a hem: a normal is turned round where it points clearly in, towards the middle of the bones
    // its vertex hangs on (a hem's, a collar's or a cuff's inside face has its normals in; pushed along them it went in while the outside went
    // out, and the hem opened up)
    std::map<std::string, uint16_t> ix;
    std::map<std::string, bool> placeOnly;  // a name no limb row goes by, no limb and not the upper arm: all such go as one ("": by the place alone)
    auto byName = [&](const std::string& nm) -> std::string {
        auto it = placeOnly.find(nm);
        if (it == placeOnly.end()) {
            const room::Named k = room::named(nm.c_str());
            bool none = !k.limb && !k.upper;
            for (float f : k.share) none = none && f == 0;
            it = placeOnly.emplace(nm, none).first;
        }
        return it->second ? std::string() : nm;
    };
    std::vector<int32_t> named;  // (j, side, low) -> place in tn: asGarment() and byName() once for each
    for (uint32_t i = 0; i < e.n; ++i) {
        const float* p = &e.at[size_t(i) * 3];
        float* m = &e.nrm[size_t(i) * 3];
        double c[3] = {}, cw = 0;
        for (uint32_t q = rawAt[i]; q < rawAt[i + 1]; ++q) {
            const double* b = &mid[size_t(raw[q].first) * 4];
            if (b[3] <= 0) continue;
            for (int a = 0; a < 3; ++a) c[a] += double(raw[q].second) * b[a] / b[3];
            cw += double(raw[q].second);
        }
        if (cw > 0) {
            const float d[3] = {p[0] - float(c[0] / cw), p[1] - float(c[1] / cw), p[2] - float(c[2] / cw)};
            const float l = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
            if (l > 0.005f && (m[0] * d[0] + m[1] * d[1] + m[2] * d[2]) / l < -0.2f) m[0] = -m[0], m[1] = -m[1], m[2] = -m[2], ++e.flipped;
        }
        // its share on the skin's bones, by the clothes' bones there (the side of a limb by the normal, turned round as above)
        e.skAt[i] = uint32_t(e.sk.size());
        if (totals[i] <= 0) continue;
        for (uint32_t q = rawAt[i]; q < rawAt[i + 1]; ++q) {
            const uint32_t j = raw[q].first;
            if (j >= skin.size() || skin[j].empty()) continue;
            const size_t key = size_t(j) * 8 + size_t(ringOf(p, m)) * 2 + (lowOf(p) ? 1 : 0);
            if (named.size() <= key) named.resize(key + 1, -1);
            if (named[key] < 0) {
                const std::string nm = byName(asGarment(skin[j], p, m));
                auto it = ix.find(nm);
                if (it == ix.end()) {
                    if (e.tn.size() >= 0xFFFF) continue;
                    it = ix.emplace(nm, uint16_t(e.tn.size())).first, e.tn.push_back(nm);
                }
                named[key] = it->second;
            }
            const uint16_t at = uint16_t(named[key]);
            bool had = false;
            for (size_t k = e.skAt[i]; k < e.sk.size(); ++k) if (e.sk[k].first == at) e.sk[k].second += raw[q].second, had = true;
            if (!had) e.sk.push_back({at, raw[q].second});
        }
        float skinPart = 0;  // (0.73.44) how much of the vertex hangs on the skin's bones (the clothes' own bones move the rest)
        for (size_t k = e.skAt[i]; k < e.sk.size(); ++k) {
            if ((e.sk[k].second /= totals[i]) > 0.001f) any = true;
            skinPart += e.sk[k].second;
        }
        // (0.73.44) Armpit Fix's share is its place's (armpitAt), of the skin's part: here, as the places are let go once read
        for (int r = 0; r < kR; ++r) if (kDefs[r].how == PUSH_DOWNOUT) e.share[size_t(i) * kR + size_t(r)] = armpitAt(p) * std::min(1.f, skinPart);
    }
    e.skAt[e.n] = uint32_t(e.sk.size());
    e.tnN.clear();
    for (const std::string& nm : e.tn) e.tnN.push_back(room::named(nm.c_str()));
    return any;
}
// (0.73.47) A level of detail with less than this of it on the skin's bones hangs mostly on its own bones (the denim jacket's two highest
// levels 2 % and 4 % of it, the story zip hoodie 2 %, cargo trousers 0, a sun dress 10-12 %, a pullover hoodie 13-16 %; the tight ones 85 %
// sports bottoms, 93 % a crew-neck t-shirt, 97 % the strapless bra; every lowest level all of it). There, what hangs on the skin's bones is
// either a part of its own (the dress's back and shoulders, the hoodie's hem band) or lone vertices, the game's pins holding the cloth to
// the body among vertices on the garment's own bones: moving those pulled single vertices out of the cloth (the user's denim jacket, "loose
// vertices" sticking out at the chest pocket and under the arm once its rows went above 0). So in such a level each vertex takes its move as
// much as its kNear nearest places (within kNearMost) hang on the skin's bones too: from kFadeFrom of them none of it, all from kFadeTo.
// Measured on the models (vicerpf): the jacket's pins keep 3-8 % of their move, the zip hoodie's 2 %; the dress keeps 89 %, the pullover
// hoodie 81-84 % (the edges of their parts fade into the cloth around). A tight level moves whole, as before.
constexpr float kFadeBelow = 0.3f, kFadeFrom = 0.4f, kFadeTo = 0.7f, kNearMost = 0.08f;
constexpr int kNear = 10;
void fadeLone(Lod& L) {
    struct Place { float p[3]; float share = 0; int n = 0; float f = 1; };
    std::vector<Place> pl;
    std::unordered_map<uint64_t, uint32_t> at;  // a place to the millimetre
    std::vector<std::vector<uint32_t>> of(L.geo.size());
    for (size_t gi = 0; gi < L.geo.size(); ++gi) {
        Geo& e = L.geo[gi];
        of[gi].resize(e.n);
        for (uint32_t i = 0; i < e.n; ++i) {
            const float* p = &e.at[size_t(i) * 3];
            float on = 0;
            for (uint32_t q = e.skAt[i]; q < e.skAt[i + 1]; ++q) on += e.sk[q].second;
            const uint64_t k = (uint64_t(uint32_t(int32_t(std::floor(p[0] * 1000.f)) & 0x1FFFFF)) << 42) | (uint64_t(uint32_t(int32_t(std::floor(p[1] * 1000.f)) & 0x1FFFFF)) << 21) |
                               uint64_t(uint32_t(int32_t(std::floor(p[2] * 1000.f)) & 0x1FFFFF));
            auto it = at.find(k);
            if (it == at.end()) {
                Place x;
                x.p[0] = p[0], x.p[1] = p[1], x.p[2] = p[2];
                it = at.emplace(k, uint32_t(pl.size())).first, pl.push_back(x);
            }
            Place& x = pl[it->second];
            x.share += std::min(1.f, on), ++x.n;
            of[gi][i] = it->second;
        }
    }
    for (Place& x : pl) x.share /= float(std::max(1, x.n));
    for (Place& x : pl) {
        if (x.share <= 0.001f) continue;
        float best[kNear], bs[kNear];
        int got = 0;
        for (const Place& y : pl) {
            if (&y == &x) continue;
            const float d = (y.p[0] - x.p[0]) * (y.p[0] - x.p[0]) + (y.p[1] - x.p[1]) * (y.p[1] - x.p[1]) + (y.p[2] - x.p[2]) * (y.p[2] - x.p[2]);
            if (d > kNearMost * kNearMost || (got == kNear && d >= best[kNear - 1])) continue;
            int k = got < kNear ? got++ : kNear - 1;
            while (k > 0 && best[k - 1] > d) best[k] = best[k - 1], bs[k] = bs[k - 1], --k;
            best[k] = d, bs[k] = y.share;
        }
        float around = 0;  // (not "near": a Windows macro)
        for (int k = 0; k < got; ++k) around += bs[k];
        around = got ? around / float(got) : 0.f;
        x.f = clamp01((around - kFadeFrom) / (kFadeTo - kFadeFrom));
    }
    L.lone = 0;
    for (size_t gi = 0; gi < L.geo.size(); ++gi) {
        Geo& e = L.geo[gi];
        e.fade.assign(e.n, 1.f);
        for (uint32_t i = 0; i < e.n; ++i) {
            const Place& x = pl[of[gi][i]];
            e.fade[i] = x.f;
            L.lone += x.share > 0.3f && x.f <= 0.f;
        }
    }
}
void readLod(Lod& L) {
    L.read = true, L.geo.clear(), L.verts = L.skinVerts = 0, L.skinShare = 0, L.lone = 0;
    uintptr_t ml = 0, arr = 0;
    uint16_t nm = 0;
    if (!rd(L.draw + 0x50, ml) || ml < 0x10000 || !rd(ml, arr) || arr < 0x10000 || !rd(ml + 8, nm) || nm == 0 || nm > 8) return;
    for (uint16_t mi = 0; mi < nm; ++mi) {
        uintptr_t m = 0, list = 0, garr = 0;
        uint8_t flags = 0;
        uint16_t nh = 0, ng = 0;
        if (!rd(arr + size_t(mi) * 8, m) || m < 0x10000 || !rd(m + 0x31, flags) || (flags & 0x34) != 4 || !rd(m + 0x28, list) || list < 0x10000 || !rd(m + 0x14, nh) ||
            nh == 0 || nh > 1024 || !rd(m + 8, garr) || garr < 0x10000 || !rd(m + 0x36, ng) || ng == 0 || ng > 64)
            continue;
        std::vector<uint32_t> hs(nh);
        if (!peek(list, hs.data(), size_t(nh) * 4)) continue;
        std::vector<float> sh(size_t(nh) * kR, 0.f);
        std::vector<std::string> skin(nh);  // (0.73.43) the skin's bones by name, lower case ("": not hers, or the clothes' own)
        for (uint16_t j = 0; j < nh; ++j) {
            const auto it = g_names.find(hs[j]);
            if (it == g_names.end() || !strncmp(it->second.c_str(), "gm_", 3)) continue;  // not hers, or the clothes' own: the bone rows'
            for (int r = 0; r < kR; ++r) sh[size_t(j) * kR + size_t(r)] = room::limbShare(kDefs[r].words, it->second.c_str());
            skin[j] = it->second;
        }
        for (uint16_t gi = 0; gi < ng; ++gi) {
            uintptr_t g = 0;
            Geo e;
            if (!rd(garr + size_t(gi) * 8, g) || g < 0x10000 || !readGeo(g, sh, skin, e)) continue;
            L.verts += int(e.n);
            for (uint32_t i = 0; i < e.n; ++i) {  // (0.73.43) on any of the skin's bones
                float on = 0;
                for (uint32_t q = e.skAt[i]; q < e.skAt[i + 1]; ++q) on += e.sk[q].second;
                L.skinVerts += on > 0.001f;
                L.skinShare += std::min(1.f, on);
            }
            L.geo.push_back(std::move(e));
        }
    }
    if (L.verts > 0 && L.skinShare < kFadeBelow * float(L.verts)) fadeLone(L);  // (0.73.47)
    for (Geo& e : L.geo) e.at.clear(), e.at.shrink_to_fit();  // (packed again from what was found, each time)
}

// ---- writing ----
bool write(uintptr_t a, const std::vector<uint8_t>& b) {
    __try {
        memcpy(reinterpret_cast<void*>(a), b.data(), b.size());
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
bool send(uintptr_t vb) {
    __try {
        face::sendLike(vb);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
// What the buffer holds now: 1 what we left there (the game's, or ours), 2 the game's own again where we had written (loaded anew
// in the same place), 0 something else (left alone from then on).
int still(const Geo& e) {
    uintptr_t vd = 0;
    if (e.dead || !rd(e.vb + 0x18, vd) || vd != e.vd) return 0;
    std::vector<uint8_t> now(e.own.size());
    if (!peek(e.vd + 0x60, now.data(), now.size())) return 0;
    if (now == (e.put.empty() ? e.own : e.put)) return 1;
    return !e.put.empty() && now == e.own ? 2 : 0;
}
// vals: every row's value (1: 100 %). Returns how far a vertex moved at most (m), or -1 when nothing could be written.
float apply(Lod& L, const room::Vals& vals, int* moved) {
    float most = 0;
    *moved = 0;
    bool lost = false;
    const bool zero = !active(vals);
    float v[kR];
    room::Vals rest = vals;  // (0.73.43) the other rows, by room::move: the six are this file's own
    for (int r = 0; r < kR; ++r) {
        v[r] = val(vals, rowIx(r));
        if (rowIx(r) >= 0) rest[size_t(rowIx(r))] = 0;
    }
    const bool others = active(rest);
    int act[room::kN], nAct = 0;  // the rows set
    for (int i = 0; i < room::kN; ++i) if (room::kRows[i].much != 0 && val(rest, i) != 0) act[nAct++] = i;
    if (!face::install()) {  // (the way to send a buffer again: before anything is written)
        g_dead = true, logf("tight clothes: no way to send a buffer again (see the face line above): off until restart");
        return -1.f;
    }
    for (Geo& e : L.geo) {
        if (e.dead) continue;
        const int st = still(e);
        if (!st) { e.dead = true, lost = true; continue; }
        if (st == 2) e.put.clear();
        if (zero) {
            if (e.put.empty()) continue;
            if (!write(e.vd + 0x60, e.own)) { e.dead = true, lost = true; continue; }
            if (!send(e.vb)) { g_dead = true, logf("tight clothes: a fault sending a buffer again: off until restart"); return -1.f; }
            e.put.clear(), e.moved = 0;
            continue;
        }
        std::vector<float> at(size_t(e.n) * 3);
        unpackAt(e.own.data(), e.n, e.order, at);
        int mv = 0;
        for (uint32_t i = 0; i < e.n; ++i) {
            const float fade = e.fade.empty() ? 1.f : e.fade[i];  // (0.73.47) a lone vertex among the garment's own stays with the cloth
            if (!(fade > 0)) continue;
            const float* s = &e.share[size_t(i) * kR];
            const float* n = &e.nrm[size_t(i) * 3];
            float* p = &at[size_t(i) * 3];
            const float side = p[0] >= 0 ? 1.f : -1.f, lat = n[0] * side;  // the normal's part away from the middle
            float d[3] = {0, 0, 0};
            for (int r = 0; r < kR; ++r) {
                if (s[r] <= 0.001f || v[r] == 0) continue;
                float a = v[r] * muchOf(r) * s[r];
                if (kDefs[r].how == PUSH_DOWNOUT) { d[0] += a * 0.7071f * side, d[2] -= a * 0.7071f; continue; }  // (0.73.44) down and away from the middle
                if (kDefs[r].how == PUSH_INNER) a *= clamp01((-lat - 0.2f) / 0.5f);
                else if (kDefs[r].how == PUSH_OUTER) a *= clamp01((lat - 0.2f) / 0.5f);
                if (a == 0) continue;
                if (kDefs[r].how == PUSH_UP) d[2] += a;
                else d[0] += a * n[0], d[1] += a * n[1], d[2] += a * n[2];
            }
            {
                const float l = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
                const float k = l > room::kMost ? room::kMost / l : 1.f;  // as far as the bone rows go at most
                for (float& c : d) c *= k;
            }
            if (others)  // (0.73.43) each skin bone's share of the vertex goes as the clothes' bone there would
                for (uint32_t q = e.skAt[i]; q < e.skAt[i + 1]; ++q) {
                    float o[3];
                    if (e.sk[q].second > 0.001f && room::move(e.tnN[e.sk[q].first], p, n, rest, o, act, nAct))
                        for (int a = 0; a < 3; ++a) d[a] += o[a] * e.sk[q].second;
                }
            for (float& c : d) c *= fade;
            const float l = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
            if (l < 1e-5f || !std::isfinite(l)) continue;
            const float k = l > room::kMost + room::kPartsMost ? (room::kMost + room::kPartsMost) / l : 1.f;  // as the bone rows: 12 cm, the breast parts' 8 more
            p[0] += d[0] * k, p[1] += d[1] * k, p[2] += d[2] * k, ++mv, most = std::max(most, l * k);
        }
        if (!mv) {  // nothing of this geometry at that place: the game's own
            if (e.put.empty()) continue;
            if (!write(e.vd + 0x60, e.own)) { e.dead = true, lost = true; continue; }
            if (!send(e.vb)) { g_dead = true, logf("tight clothes: a fault sending a buffer again: off until restart"); return -1.f; }
            e.put.clear(), e.moved = 0;
            continue;
        }
        std::vector<uint8_t> b = e.own;
        packAt(at, e.n, e.order, b);
        if (!write(e.vd + 0x60, b)) { e.dead = true, lost = true; continue; }
        if (!send(e.vb)) {
            write(e.vd + 0x60, e.own), e.put.clear(), g_dead = true;
            logf("tight clothes: a fault sending a buffer again: off until restart");
            return -1.f;
        }
        e.put = std::move(b), e.moved = mv, *moved += mv;
    }
    L.is = vals;
    return lost ? -1.f : most;  // -1: a buffer found changed (left alone from then on)
}

// ---- the other levels of detail ----
using QWSEx = BOOL(WINAPI*)(HANDLE, PVOID, DWORD);
struct WsEx { void* va; ULONG_PTR attr; };
// (0.73.42) From her skeleton on to the heap's end, then from its start up to the skeleton: the look's draw table is made after her
// skeleton (0.73.41's test: about 77 MB after it, 887 MB into the heap; found after 43 s from the start)
struct Find { uintptr_t lo = 0, hi = 0, at = 0, from = 0; double began = 0; uint64_t read = 0; bool on = false, wrapped = false;
              uintptr_t areaEnd = 0; bool area = false; } g_find;  // (0.73.87) the area of memory it is in: where it ends, and whether it is looked through
int scanRun(const uint64_t* p, size_t n, uint64_t lo, uint64_t hi, const uint64_t* want, int nw, uintptr_t* hits, int most) {
    int got = 0;
    __try {
        for (size_t i = 0; i < n && got < most; ++i) {
            const uint64_t v = p[i];
            if (v < lo || v > hi) continue;
            for (int k = 0; k < nw; ++k) if (v == want[k]) { hits[got++] = uintptr_t(p + i); break; }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return got;
}
// (0.73.79) The close-up model is a file of its own, "<name>+hi" (the sun dress's: 5581 vertices, beside 997, 2444 and 3939), streamed in
// only near the camera: it was never among the levels found (0.73.76's measure). Its name is taken as the garment's too.
bool sameGarment(const std::string& n, const std::string& model) { return n == model || n == model + "+hi"; }
// The table's entries around a hit (4 on either side, 0x18 bytes apart; 0.73.79: was 2): the levels of detail not known yet.
int nearLevels(Gar& g, uintptr_t at) {
    int got = 0;
    std::string nearBy;
    for (int k = -4; k <= 4; ++k) {
        uintptr_t d = 0;
        if (k == 0 || !sureRd(at + intptr_t(k) * 0x18, d) || d < 0x10000 || d == g.draw) continue;
        uintptr_t ml = 0;
        if (!sureRd(d + 0x50, ml) || ml <= 0x10000) continue;
        const std::string n = nameAt(d);
        if (!g.saidNear && !n.empty()) nearBy += (nearBy.empty() ? "" : ", ") + std::to_string(k) + " " + n;
        if (!sameGarment(n, g.model)) continue;
        bool had = false;
        for (const Lod& L : g.lod) had = had || L.draw == d;
        if (had) continue;
        Lod L;
        L.draw = d, g.lod.push_back(L), ++got;
        if (n != g.model) logf("tight clothes: %s: its close-up model (%s) found: it moves too", g.model.c_str(), n.c_str());
    }
    if (!g.saidNear) g.saidNear = true, logf("tight clothes: %s: next to it in the draw table: %s", g.model.c_str(), nearBy.empty() ? "nothing of a name" : nearBy.c_str());
    return got;
}
// A hit: the table's entry for one of them; the others of its name 0x18 bytes on either side.
void found(uintptr_t at) {
    uintptr_t v = 0;
    if (!rd(at, v)) return;
    for (Gar& g : g_g) {
        if (g.find != 1 || g.draw != v) continue;
        const int got = nearLevels(g, at);
        if (!got) continue;
        g.find = 2, g.tableAt = at, g.recheck = g_now + 3.0;
        logf("tight clothes: %s: %d more levels of detail found (after %.1f s, %.0f MB looked at)", g.model.c_str(), got, g_now - g_find.began, double(g_find.read) / 1048576.0);
    }
}
void findStep(double budgetMs) {
    static QWSEx q = reinterpret_cast<QWSEx>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "K32QueryWorkingSetEx"));
    uint64_t want[16];
    int nw = 0;
    for (const Gar& g : g_g) if (g.find == 1 && nw < 16) want[nw++] = g.draw;
    if (!nw || !q) { g_find.on = false; return; }
    uint64_t lo = UINT64_MAX, hi = 0;
    for (int k = 0; k < nw; ++k) lo = std::min(lo, want[k]), hi = std::max(hi, want[k]);
    static WsEx ws[256];
    const double t0 = clockNow();
    for (;;) {
        const uintptr_t stop = g_find.wrapped ? g_find.from : g_find.hi;
        if (g_find.at >= stop) {
            if (g_find.wrapped || g_find.from <= g_find.lo) break;
            g_find.wrapped = true, g_find.at = g_find.lo;
            continue;
        }
        if (g_find.at >= g_find.areaEnd || g_find.at == g_find.lo) {  // (0.73.87) asked once for each area, not for each MB of it (see there())
            MEMORY_BASIC_INFORMATION mi{};
            if (!VirtualQuery(reinterpret_cast<void*>(g_find.at), &mi, sizeof mi)) { g_find.at = stop; continue; }
            g_find.areaEnd = uintptr_t(mi.BaseAddress) + mi.RegionSize;
            g_find.area = mi.State == MEM_COMMIT && mi.Type == MEM_PRIVATE && (mi.Protect & 0xFF) == PAGE_READWRITE && !(mi.Protect & PAGE_GUARD);
        }
        const uintptr_t end = std::min(stop, g_find.areaEnd);
        if (end <= g_find.at) { g_find.at = stop; continue; }
        if (!g_find.area) { g_find.at = end; continue; }
        const uintptr_t c = g_find.at, ce = std::min(end, (c & ~uintptr_t(0xFFFFF)) + 0x100000);
        const size_t pages = (ce - c + 0xFFF) / 0x1000;
        for (size_t i = 0; i < pages; ++i) ws[i].va = reinterpret_cast<void*>(c + i * 0x1000), ws[i].attr = 0;
        if (q(GetCurrentProcess(), ws, DWORD(pages * sizeof(WsEx))))
            for (size_t i = 0; i < pages;) {
                if (!(ws[i].attr & 1)) { ++i; continue; }
                size_t j = i;
                while (j < pages && (ws[j].attr & 1)) ++j;
                const uintptr_t a = c + i * 0x1000, len = std::min(uintptr_t((j - i) * 0x1000), ce - a);
                uintptr_t hits[8];
                const int got = scanRun(reinterpret_cast<const uint64_t*>(a), len / 8, lo, hi, want, nw, hits, 8);
                g_find.read += len;
                for (int h = 0; h < got; ++h) found(hits[h]);
                i = j;
            }
        g_find.at = ce;
        bool left = false;
        for (const Gar& g : g_g) left = left || g.find == 1;
        if (!left) { g_find.on = false; return; }
        if ((clockNow() - t0) * 1000.0 >= budgetMs) return;
    }
    for (Gar& g : g_g)  // one asked for after this look began is looked for again, from the start
        if (g.find == 1 && g.since <= g_find.began)
            g.find = -1, logf("tight clothes: %s: its other levels of detail weren't found (%.0f MB looked at): only the lowest moves", g.model.c_str(), double(g_find.read) / 1048576.0);
    g_find.on = false;
}
void findStart() {
    MEMORY_BASIC_INFORMATION mi{};
    if (!g_skel || !VirtualQuery(reinterpret_cast<void*>(g_skel), &mi, sizeof mi) || mi.Type != MEM_PRIVATE) {
        for (Gar& g : g_g) if (g.find == 1) g.find = -1;
        return;
    }
    const uintptr_t base = uintptr_t(mi.AllocationBase);
    uintptr_t a = base;
    for (int i = 0; i < 8192 && VirtualQuery(reinterpret_cast<void*>(a), &mi, sizeof mi) && uintptr_t(mi.AllocationBase) == base; ++i) a = uintptr_t(mi.BaseAddress) + mi.RegionSize;
    g_find = Find{};
    g_find.lo = base, g_find.hi = a, g_find.began = g_now, g_find.on = a > base && a - base <= (uintptr_t(8) << 30);
    g_find.from = g_find.at = std::max(base, std::min(a, g_skel & ~uintptr_t(0xFFF)));
    if (!g_find.on) for (Gar& g : g_g) if (g.find == 1) g.find = -1;
}

// ---- the bind's side: what she wears, with each garment's values ----
void want(const Skel& s, const room::Each& more, const RoomsBy& by, const std::vector<std::pair<uintptr_t, std::string>>& bare = {}) {
    if (g_dead) return;
    if (s.sig != g_sig || g_names.empty()) names(s), g_sig = s.sig;
    g_skel = s.obj;
    std::vector<Ask> now;
    eachPart(s, [&](uintptr_t part, uintptr_t list, uint16_t, uint32_t) {
        char t[32];
        // (0.73.49) and a top's "cull" model under a jacket (GM_CULL bones), whatever Jackets Hide What Is Under says: it hangs on the skin's bones
        if (!boneName(list, t, sizeof t) || !(garmentName(t) || shellName(t))) return;
        uintptr_t holder = 0;
        const std::string m = modelName(part, &holder);
        if (m.empty() || !holder) return;
        for (const Ask& a : now) if (a.draw == holder) return;
        Ask a;
        a.draw = holder, a.model = m;
        const room::Vals* own = nullptr;
        const std::string g = garmentOf(m);
        for (const auto& e : by) if (!g.empty() && e.first == g) own = &e.second;
        const room::Vals& v = own ? *own : more[size_t(layerOf(t))];
        for (int i = 0; i < room::kN; ++i) a.v[size_t(i)] = val(v, i);
        now.push_back(a);
    });
    // (0.73.60) and a garment with no part of its own (the compression romper: all of it on the skin's bones), from her look list (bareOf)
    for (const auto& b : bare) {
        bool had = false;
        for (const Ask& a : now) had = had || a.draw == b.first;
        if (had || b.first < 0x10000) continue;
        Ask a;
        a.draw = b.first, a.model = b.second;
        const room::Vals* own = nullptr;
        const std::string g = garmentOf(b.second);
        for (const auto& e : by) if (!g.empty() && e.first == g) own = &e.second;
        const uint8_t ls = clothLayers(b.second);
        const room::Vals& v = own ? *own : more[size_t(ls & bitOf(TOP) ? TOP : ls & bitOf(BOTTOM) ? BOTTOM : BRA)];
        for (int i = 0; i < room::kN; ++i) a.v[size_t(i)] = val(v, i);
        now.push_back(a);
    }
    g_ask = std::move(now), g_asked = true;
}

void putBack(Gar& g) {
    const room::Vals zero{};
    int moved = 0;
    for (Lod& L : g.lod) {
        bool ours = false;
        for (const Geo& e : L.geo) ours = ours || !e.put.empty();
        if (ours) apply(L, zero, &moved);
    }
}
void off() {
    for (Gar& g : g_g) putBack(g);
    g_g.clear(), g_find.on = false;
}
void tick(bool stop) {
    if (g_dead) return;
    if (stop || !gameOk()) {
        if (!g_g.empty()) off();
        return;
    }
    if (g_asked) {
        g_asked = false;
        for (Gar& g : g_g) g.worn = false;
        for (const Ask& a : g_ask) {
            auto it = std::find_if(g_g.begin(), g_g.end(), [&](const Gar& g) { return g.draw == a.draw && g.model == a.model; });
            if (it == g_g.end()) {
                Gar g;
                g.model = a.model, g.draw = a.draw;
                Lod L;
                L.draw = a.draw;
                g.lod.push_back(L);
                g_g.push_back(std::move(g));
                it = g_g.end() - 1;
            }
            it->worn = true;
            it->want = a.v;
        }
        for (auto it = g_g.begin(); it != g_g.end();)  // taken off: put back, forgotten
            if (!it->worn) putBack(*it), it = g_g.erase(it);
            else ++it;
    }
    bool search = false;
    for (Gar& g : g_g) {
        const bool any = active(g.want);
        if (!any) {
            bool ours = false;
            for (const Lod& L : g.lod) for (const Geo& e : L.geo) ours = ours || !e.put.empty();
            if (!ours) continue;
        }
        if (g_now < g.goneTill) continue;
        if (nameAt(g.draw) != g.model) {  // its drawable is gone (reloaded elsewhere): nothing of it is written again
            for (Lod& L : g.lod) for (Geo& e : L.geo) e.dead = true;
            if (g.lod[0].read) g.goneTill = g_now + 1.0;  // (0.73.87) (not read yet: it may still be loading, looked at each update)
            continue;
        }
        if (!g.lod[0].read) {
            readLod(g.lod[0]);
            g.skin = g.lod[0].skinVerts > 0;
            int per[kR] = {};
            for (const Geo& e : g.lod[0].geo)
                for (uint32_t i = 0; i < e.n; ++i)
                    for (int r = 0; r < kR; ++r) per[r] += e.share[size_t(i) * kR + size_t(r)] > 0.05f;
            logf("tight clothes: %s: %d of %d vertices hang on the skin's bones, %.0f %% of it (thighs %d, pelvis %d, armpits %d, shoulders %d)%s", g.model.c_str(),
                 g.lod[0].skinVerts, g.lod[0].verts, g.lod[0].verts ? 100.0 * g.lod[0].skinShare / g.lod[0].verts : 0.0, std::max(per[0], per[1]), per[2], per[4], per[5],
                 g.skin ? "" : ": the bone rows alone move it");
        }
        if (!g.skin) continue;
        if (any && g.find == 0) g.find = 1, g.since = g_now;
        if (any && g.find == 2 && g.tableAt && g_now >= g.recheck) {  // (0.73.79) a close-up level streamed in since: a few reads, every 3 s
            g.recheck = g_now + 3.0;
            for (size_t k = g.lod.size(); k-- > 1;) {  // a level streamed out (every buffer of it dead): forgotten, found again if it comes back
                bool live = !g.lod[k].read || g.lod[k].geo.empty();
                for (const Geo& e : g.lod[k].geo) live = live || !e.dead;
                if (!live) g.lod.erase(g.lod.begin() + intptr_t(k));
            }
            uintptr_t v = 0;
            if (sureRd(g.tableAt, v) && v == g.draw) nearLevels(g, g.tableAt);
            else g.tableAt = 0;
        }
        search = search || g.find == 1;
        // (0.73.43) one level of detail a tick, read or written, the highest first: every row on thousands of vertices takes a millisecond or so
        // a level; a slider held down moves the highest level each tick, the others once it stops
        Lod* work = nullptr;
        for (size_t k = g.lod.size(); k-- > 0;) {
            Lod& L = g.lod[k];
            if (L.read && (L.geo.empty() || same(L.is, g.want))) continue;
            work = &L;
            break;
        }
        bool did = false;
        if (work && !work->read) readLod(*work);
        else if (work) {
            int moved = 0;
            const float m = apply(*work, g.want, &moved);
            if (g_dead) return;
            work->moved = moved, work->most = m < 0 ? 0.f : m, work->lost = m < 0;
            did = true;
            for (const Lod& L : g.lod) did = did && L.read && (L.geo.empty() || same(L.is, g.want));  // the line once every level is done
        }
        char lv[360] = {};
        float most = 0;
        if (did)
            for (size_t li = 0; li < g.lod.size(); ++li) {
                const Lod& L = g.lod[li];
                if (!L.read || L.geo.empty()) continue;
                if (L.lost) snprintf(lv + strlen(lv), sizeof lv - strlen(lv), "%slevel %d changed under us, left alone", lv[0] ? ", " : "", int(li) + 1);
                else {
                    snprintf(lv + strlen(lv), sizeof lv - strlen(lv), "%slevel %d %d of %d", lv[0] ? ", " : "", int(li) + 1, L.moved, L.verts), most = std::max(most, L.most);
                    if (L.lone) snprintf(lv + strlen(lv), sizeof lv - strlen(lv), " (%d lone ones left with the cloth)", L.lone);  // (0.73.47)
                }
            }
        if (did) {  // (0.73.42) one line for every level changed now, not one each (three every 2 s while a slider moves were pushing other lines out)
            char v[200] = {};
            int shown = 0, more = 0;
            for (int i = 0; i < room::kN; ++i) {  // (0.73.43) the rows set, by their names
                if (room::kRows[i].much == 0 || val(g.want, i) == 0 || (i > 0 && !strcmp(room::kRows[i].key, room::kRows[i - 1].key))) continue;
                const char* k = strchr(room::kRows[i].key, '.');
                if (shown < 6) snprintf(v + strlen(v), sizeof v - strlen(v), "%s%s %+.0f%%", v[0] ? ", " : "", k ? k + 1 : room::kRows[i].key, val(g.want, i) * 100.f), ++shown;
                else ++more;
            }
            if (more) snprintf(v + strlen(v), sizeof v - strlen(v), " and %d more", more);
            char line[600];
            snprintf(line, sizeof line, "tight clothes: %s (%d level%s of detail): vertices moved: %s; up to %.1f mm (%s)", g.model.c_str(), int(g.lod.size()), g.lod.size() == 1 ? "" : "s", lv, most * 1000.f,
                     v[0] ? v : "all at 0: as the game has it");
            g.said = line;
        }
        if (!g.said.empty() && g_now - g.saidAt > 2.0) logf("%s", g.said.c_str()), g.said.clear(), g.saidAt = g_now;
    }
    if (search && !g_find.on) findStart();
    if (g_find.on) findStep(0.5);
}
}  // namespace tight
