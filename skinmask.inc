// (0.73.42) Room in Clothes > Body Under Clothes, a saved setting (the user: "always have a body below the meshes, giving the player the
// choice to mask the body or not"). It was Tools > Test Skin Masks (0.73.30-0.73.41), a test that saved nothing. Now it applies from the
// start, follows what the played character wears, rests while the mod is off (Enabled), and tells by a notice only while the menu is open.
// (0.73.30-0.73.33) Tools > Test Skin Masks. How the game hides skin under clothes (found 2026-12-24): every garment record of
// the character's kit holds, for each slot the garment covers, a 256-bit mask (a set bit is an area of what is in that slot the
// game doesn't draw). The skin is one model per half, in two slots: the upper body (B4D9D470) and the legs (E0622B84, with
// 9583343F beside it). A garment's states (a second way to wear it) have masks of their own.
// 0.73.31-0.73.32 found the records by searching memory for their masks; clearing them showed the skin, but (the user, 2026-12-24)
// only on the wardrobe's copy of her: she keeps masks of her own.
// 0.73.33: no search. The game keeps every garment definition in one table (game+0xAB566C8: its type, room, count, entries of
// 0x58 bytes). An entry starts with the definition's id, the one a worn piece holds at +0x30, then its records' count and the
// first of them (0xB8 bytes each: +0 pack, +8 drawable, +0x40 slot, +0x60 the slot-mask nodes and +0x68 their count, +0x78 the
// state slots and +0x80 their count; a state slot of 0x20 bytes: +0 slot, +0x10 its nodes, +0x18 their count; a node of 0x24
// bytes: the slot's hash or the state's number, then the mask). So what she wears leads straight to its masks. Twice a second
// while the row is on: her pieces read, their records followed, the skin nodes of what she wears cleared. Those of what she
// takes off stay cleared until Off, so that putting it on again builds her from a kit without them. Off and the unload put
// everything back. A mask is written only while its bytes are as the test left them; one the game loads again is cleared again.
// Her own copies (0.73.33, read in the running game): the masks are copied when the outfit goes on, and kept. The sun dress's
// upper mask was in two forms. (1) A record per model drawn, in a block the GPU reads (mapped, 100 MB): u64 its id, u32 0,
// u32 its index (8, 9 and 14 for the upper body's), the mask, its matrices; 7 such groups, the same after 3 s, and one group
// copied in private memory. (2) A node of a GPU buffer: a pointer, u32 0x4000 at -0x14, 16 bytes of 0, the mask; 2 of them,
// with 4 copies of the buffer in private memory. Per-frame copies (rewritten within half a second) were there too. So the
// masks of what she wears (each, and joined per slot) are looked for in both forms, in the game's read-write memory that is in
// memory, by one search thread kept from the first pick, in bursts of about a millisecond with rests. A copy found is written
// only once it has read the same for a second (the per-frame ones never do), and only while its 16 bytes before and its mask
// are as the test left them; Off puts back those the test wrote.
// 0.73.34 (the user: the hoodie stayed masked): 4 of her 35 pieces hold an id with a flag in its upper half (1 or 4); the
// table has them by the lower 32 bits (the hoodie: 1_05A0B847 -> entry 05A0B847, its pack's record with the upper mask).
// Every record of a worn garment is cleared now, whatever its pack (another pack's record had the same masks). Her copies
// read in the game: the upper body's drawing records held the hoodie's mask alone (6) and the hoodie's joined with
// F788B879's (12), so the game joins the worn garments' masks of a slot; the search tries each subset of what she wears, each
// garment's other masks with the rest, and looks only in the memory the GPU reads (366 MB, not 4 GB of private memory).
// 0.73.36 (the user: with the skin bare, the nipples poke through the bandeau): Room in Clothes > Keep Its Skin Mask, per garment. A
// worn piece's drawable is the name64 of its model's name (MurmurHash3 x64 128, seed 0, the first half, of the lowercase name: checked
// on her skin, her nipple piece and the bandeau), so the garments the bind sees are tied to her pieces. A kept garment's masks are
// never cleared in the kit, and her copies (joined per slot) keep every area a kept garment she wears hides.
// 0.73.37 (the user: the change showed only after the game rebuilt her, in a scene): most copies the search found changed within
// the second before a write, and those written were soon written over. In the running game every character has an object of
// one class (its pointer to the code at game+0x65009C0; 174 of them around her) holding that character's joined masks, one of
// 32 bytes per skin slot, at +0x250 (6 of them; her order: upper body, legs, -, legs 2, -, legs). It stays as it is, in the
// game's main heap (the allocation that holds the garment list), and the drawn copies are made from it. So the search also looks
// in that allocation for objects of the class, takes hers (one of its masks is one she wears, joined as the search knows them),
// and writes its masks too: each slot by the half whose worn masks hold all of its bits.
namespace skinmask {
constexpr uint32_t kSlot[3] = {0xB4D9D470u, 0xE0622B84u, 0x9583343Fu};
const char* const kWantName[4] = {"off", "upper body", "legs", "upper body and legs"};
const char* const kClsName[3] = {"upper", "legs", "legs 2"};
inline int clsOf(uint32_t k) { return k == kSlot[0] ? 0 : k == kSlot[1] ? 1 : k == kSlot[2] ? 2 : -1; }
inline uint8_t bitsOfWant(int w) { return uint8_t(w == 1 ? 1 : w == 2 ? 6 : w == 3 ? 7 : 0); }
inline int64_t qpc() { LARGE_INTEGER t; QueryPerformanceCounter(&t); return t.QuadPart; }
double msSince(int64_t t0) { LARGE_INTEGER f; QueryPerformanceFrequency(&f); return double(qpc() - t0) * 1000.0 / double(f.QuadPart); }

// The game's table of garment definitions (1.0.2.1): its type (checked), then u32 room, u32 count, the entries.
constexpr uintptr_t kStoreOff = 0x0AB566C8, kStoreType = 0x0655BC40;
constexpr uintptr_t kEntry = 0x58, kRec = 0xB8, kNode = 0x24, kStateSlot = 0x20;

struct Piece { uintptr_t def; uint64_t id, draw; uint32_t pack, item, cat; uintptr_t entry; int recs, chosen; bool keep; };
// (0.73.36) MurmurHash3 x64 128 (seed 0), the first half: the game's name64 of a model's lowercase name
inline uint64_t name64(const std::string& name) {
    auto rotl = [](uint64_t x, int r) { return (x << r) | (x >> (64 - r)); };
    auto fmix = [](uint64_t k) { k ^= k >> 33, k *= 0xFF51AFD7ED558CCDull, k ^= k >> 33, k *= 0xC4CEB9FE1A85EC53ull, k ^= k >> 33; return k; };
    std::string low = name;
    for (char& c : low) c = char(tolower((unsigned char)c));
    const uint8_t* d = reinterpret_cast<const uint8_t*>(low.data());
    const size_t len = low.size(), nb = len / 16;
    const uint64_t c1 = 0x87C37B91114253D5ull, c2 = 0x4CF5AD432745937Full;
    uint64_t h1 = 0, h2 = 0;
    for (size_t i = 0; i < nb; ++i) {
        uint64_t k1, k2;
        memcpy(&k1, d + i * 16, 8), memcpy(&k2, d + i * 16 + 8, 8);
        k1 *= c1, k1 = rotl(k1, 31), k1 *= c2, h1 ^= k1;
        h1 = rotl(h1, 27), h1 += h2, h1 = h1 * 5 + 0x52DCE729;
        k2 *= c2, k2 = rotl(k2, 33), k2 *= c1, h2 ^= k2;
        h2 = rotl(h2, 31), h2 += h1, h2 = h2 * 5 + 0x38495AB5;
    }
    const uint8_t* t = d + nb * 16;
    const size_t r = len & 15;
    uint64_t k1 = 0, k2 = 0;
    for (size_t i = r; i > 8; --i) k2 ^= uint64_t(t[i - 1]) << (8 * (i - 9));
    if (r > 8) k2 *= c2, k2 = rotl(k2, 33), k2 *= c1, h2 ^= k2;
    for (size_t i = std::min<size_t>(r, 8); i > 0; --i) k1 ^= uint64_t(t[i - 1]) << (8 * (i - 1));
    if (r) k1 *= c1, k1 = rotl(k1, 31), k1 *= c2, h1 ^= k1;
    h1 ^= len, h2 ^= len, h1 += h2, h2 += h1, h1 = fmix(h1), h2 = fmix(h2), h1 += h2;
    return h1;
}
// (0.73.36) Room in Clothes > Keep Its Skin Mask: the garments (as garmentOf names them) whose masks the test leaves; garments.ini
std::set<std::string> g_keep;
// (0.73.81) Both settings for each character (Jason 0, Lucia 1; the user: "so Jason and Lucia can have their own settings"). g_keepOf and
// g_wantOf are what is saved; g_keep and g_want are the played character's, copied in on the script thread as play goes on.
std::set<std::string> g_keepOf[2];
int g_keepWho = -1;  // whose set g_keep holds now (-1: copy again)
// (0.73.36) the played character's garment models, as the last bind saw them: name64 of the model's name, and its garment
std::vector<std::pair<uint64_t, std::string>> g_names;
// (0.73.38) Footwear under Room in Clothes' For: a shoe has no garment bones and no name the mod can read, so it goes by its
// definition's id and the game's category for shoes
// (0.73.39) Footwear is more than the game's "shoes": boots (777EC6EF) have a category of their own, and so do altshoes, proxyshoes and proxyboots.
// 0.73.38 knew only shoes, so Footwear found nothing on her in boots.
constexpr uint32_t kFootCats[] = {0xD7C6BADDu, 0x777EC6EFu, 0xC694E875u, 0xF861E7CAu, 0xABDEF141u};
inline bool footCat(uint32_t c) { for (uint32_t f : kFootCats) if (c == f) return true; return false; }
std::string g_footNow;  // what she wears on her feet now, as footKey names it ("" none)
bool keptDraw(uint64_t draw) {
    if (!draw || g_keep.empty()) return false;
    for (const auto& n : g_names) if (n.first == draw && g_keep.count(n.second)) return true;
    return false;
}
// One skin mask of a worn record: where its 32 bytes are, the 4 before them (the slot's hash or the state's number), what the
// kit had there, and whether the test cleared it.
struct Target {
    uintptr_t at;
    uint32_t lead, slot, pack;
    uint64_t id;
    uintptr_t rec;
    uint8_t cls;
    bool state, zeroed, worn, primary;  // primary: of the record with the piece's own pack (else its first record)
    bool keep;                          // (0.73.36) of a garment whose mask is kept
    uint8_t orig[32];
};
std::vector<Target> g_t;                 // sorted by address
std::map<uint64_t, uintptr_t> g_entry;   // a definition's id -> its entry (0: not in the table)
std::vector<Piece> g_pieces;
uint64_t g_nextLook = 0, g_idsSig = 0;
int g_appliedWant = 0;
bool g_warned = false;
std::atomic<int> g_want{0};  // Room in Clothes > Body Under Clothes (0.73.42; saved): 0 off, 1 upper body, 2 legs, 3 both; the played character's
std::atomic<int> g_wantOf[2]{};  // (0.73.81) each character's
// (0.73.39) The game hides the skin under clothes when it builds her look, not when a mask changes afterwards: what the test
// changed in the kit showed only after a scene built her again. So whenever it clears or puts back masks in the kit, her look
// is built again as a whole a moment later (living_large.cpp, lookRebuild): when this time (GetTickCount64) is reached, 0 none.
uint64_t g_rebuildDue = 0;
std::atomic<bool> g_rebuildOn{true};  // the menu: Build Her Again

bool nonzero(const uint8_t* m) { for (int i = 0; i < 32; ++i) if (m[i]) return true; return false; }
bool poke(uintptr_t a, const uint8_t* b) {
    __try {
        memcpy(reinterpret_cast<void*>(a), b, 32);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

struct Table { uintptr_t ents = 0; uint32_t n = 0; };
bool table(Table& t) {
    uintptr_t type = 0, ents = 0;
    uint32_t room = 0, n = 0;
    if (!rd(g_base + kStoreOff, type) || type != g_base + kStoreType || !rd(g_base + kStoreOff + 8, room) || !rd(g_base + kStoreOff + 0xC, n) ||
        !rd(g_base + kStoreOff + 0x10, ents))
        return false;
    if (ents < 0x10000 || !n || n > room || room > 1000000) return false;
    t.ents = ents, t.n = n;
    return true;
}
// One pass over the table for the ids not known yet (sorted): some 27000 entries, a few milliseconds.
int scanTable(uintptr_t ents, uint32_t n, const uint64_t* ids, int nids, uintptr_t* out) {
    int got = 0;
    __try {
        for (uint32_t i = 0; i < n && got < nids; ++i) {
            const uintptr_t e = ents + uintptr_t(i) * kEntry;
            const uint64_t v = *reinterpret_cast<const uint64_t*>(e);
            int lo = 0, hi = nids;
            while (lo < hi) {
                const int m = (lo + hi) / 2;
                if (ids[m] < v) lo = m + 1;
                else hi = m;
            }
            if (lo < nids && ids[lo] == v && !out[lo]) out[lo] = e, ++got;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return got;
}

// Her pieces: the same tables as wornBy; a definition holds the drawable at +0x10, its id at +0x30, the pack at +0x3C, item and
// category at +0x50. What a wardrobe only shows on her is not among them until it's worn.
std::vector<Piece> piecesOf(uintptr_t ped);
inline std::string footKey(uint64_t id) { char b[32]; snprintf(b, sizeof b, "shoes_%llX", (unsigned long long)id); return b; }
std::string footOf(uintptr_t ped) {
    for (const Piece& p : piecesOf(ped)) if (footCat(p.cat)) return footKey(p.id);
    return "";
}
std::vector<Piece> piecesOf(uintptr_t ped) {
    std::vector<Piece> out;
    uint32_t ecs = 0, stride = 0, n = 0;
    uintptr_t table = 0, pool = 0, arr = 0, size = 0;
    uint16_t ix = 0xFFFF;
    if (!ped || !rd(ped + kEcsOff, ecs) || (ecs & 0x3E0000) != 0x60000 || !rd(g_base + 0x0ABBEECC, stride) || !rd(g_base + 0x0ABBEED8, table) ||
        !rd(g_base + 0x0ABBEEE8, pool) || !rd(table + 2 * uint64_t((ecs & 0x1FFFF) * stride + 7), ix) || ix == 0xFFFF || !rd(pool + 0x70, arr) ||
        !rd(pool + 0x78, size))
        return out;
    const uintptr_t meta = arr + ix * size;
    if (!rd(meta + 0x160, n) || n > 256) return out;
    for (uint32_t i = 0; i < n; ++i) {
        uintptr_t block = 0;
        Piece p{};
        if (!rd(meta + 0x168 + i / 3 * 8, block) || !rd(block + i % 3 * 0x28, p.def) || !rd(p.def + 0x10, p.draw) || !rd(p.def + 0x30, p.id) ||
            !rd(p.def + 0x3C, p.pack) || !rd(p.def + 0x50, p.item) || !rd(p.def + 0x54, p.cat))
            break;
        out.push_back(p);
    }
    return out;
}

void addTarget(uintptr_t node, uint32_t lead, int cls, bool state, uint32_t slot, const Piece& p, uintptr_t rec, bool primary, std::vector<Target>& out) {
    Target t{};
    t.at = node + 4, t.lead = lead, t.slot = slot, t.pack = p.pack, t.id = p.id, t.rec = rec, t.cls = uint8_t(cls), t.state = state, t.worn = true;
    t.primary = primary, t.keep = p.keep;
    if (peek(t.at, t.orig, 32)) out.push_back(t);
}
// A record's skin nodes: the slot-mask nodes keyed by a skin slot, and every state node of a skin slot.
void record(uintptr_t rec, const Piece& p, bool primary, std::vector<Target>& out) {
    uint64_t m1 = 0, m2 = 0;
    uintptr_t sp = 0, tp = 0;
    uint16_t sn = 0, tn = 0;
    if (!rd(rec + 0x58, m1) || !rd(rec + 0x70, m2) || m1 != 1 || m2 != 1) return;  // not laid out as a record
    if (rd(rec + 0x60, sp) && rd(rec + 0x68, sn) && sp > 0x10000 && sn <= 64)
        for (uint16_t j = 0; j < sn; ++j) {
            const uintptr_t node = sp + uintptr_t(j) * kNode;
            uint32_t key = 0;
            if (!rd(node, key)) break;
            const int c = clsOf(key);
            if (c >= 0) addTarget(node, key, c, false, key, p, rec, primary, out);
        }
    if (rd(rec + 0x78, tp) && rd(rec + 0x80, tn) && tp > 0x10000 && tn <= 32)
        for (uint16_t j = 0; j < tn; ++j) {
            const uintptr_t e = tp + uintptr_t(j) * kStateSlot;
            uint32_t slot = 0;
            uintptr_t np = 0;
            uint16_t nn = 0;
            if (!rd(e, slot) || !rd(e + 0x10, np) || !rd(e + 0x18, nn)) break;
            const int c = clsOf(slot);
            if (c < 0 || np <= 0x10000 || nn > 16) continue;
            for (uint16_t k = 0; k < nn; ++k) {
                const uintptr_t node = np + uintptr_t(k) * kNode;
                uint32_t num = 0;
                if (!rd(node, num)) break;
                addTarget(node, num, c, true, slot, p, rec, primary, out);
            }
        }
}
// The table has a piece by the lower half of its id (the upper half is a flag on some: 1 or 4).
inline uint64_t keyOf(uint64_t id) { return id & 0xFFFFFFFFull; }
// A piece's records: all of its entry's, so long as one of them has the piece's pack or drawable (else it isn't this piece's).
// The one with its pack (else the first) is its primary record, for the search's joins.
void gather(Piece& p, std::vector<Target>& out) {
    uint64_t eid = 0;
    uint32_t n = 0;
    uintptr_t r0 = 0;
    p.recs = p.chosen = 0;
    if (!p.entry || !rd(p.entry, eid) || eid != keyOf(p.id) || !rd(p.entry + 8, n) || !rd(p.entry + 0x10, r0) || r0 < 0x10000 || !n || n > 64) return;
    p.recs = int(n);
    int prim = -1, byDraw = -1;
    for (uint32_t i = 0; i < n; ++i) {
        uint32_t pk = 0;
        uint64_t dr = 0;
        if (rd(r0 + i * kRec, pk) && pk == p.pack && prim < 0) prim = int(i);
        if (rd(r0 + i * kRec + 8, dr) && dr == p.draw && byDraw < 0) byDraw = int(i);
    }
    if (prim < 0 && byDraw < 0) return;  // not this piece's entry
    if (prim < 0) prim = 0;
    for (uint32_t i = 0; i < n; ++i) ++p.chosen, record(r0 + i * kRec, p, int(i) == prim, out);
}

// Every mask made as asked: the skin nodes of the classes asked for cleared in what she wears, every other one put back. With
// check, the cleared ones are read too: one the game has loaded again is cleared again. A mask whose bytes are neither what the
// test left nor what the kit had is let go.
struct Count { int cleared = 0, back = 0, reloaded = 0, lost = 0, garments = 0; };
Count apply(uint8_t bits, bool check) {
    static const uint8_t zero[32] = {};
    Count n;
    std::vector<uint64_t> ids;
    for (size_t i = 0; i < g_t.size();) {
        Target& t = g_t[i];
        const bool want = (t.worn || t.zeroed) && (bits >> t.cls & 1) && nonzero(t.orig) && !t.keep;  // cleared: kept so until Off (0.73.36: a kept garment's never)
        if (want == t.zeroed && !(check && t.zeroed)) {
            if (!t.worn && !t.zeroed) { g_t.erase(g_t.begin() + i); continue; }
            if (t.zeroed) ids.push_back(t.id);
            ++i;
            continue;
        }
        uint8_t now[36];
        bool ok = peek(t.at - 4, now, 36) && !memcmp(now, &t.lead, 4);
        if (ok) {
            const bool isZero = !memcmp(now + 4, zero, 32), isOrig = !memcmp(now + 4, t.orig, 32);
            if (t.zeroed && isOrig) t.zeroed = false, ++n.reloaded;
            else ok = t.zeroed ? isZero : isOrig;
        }
        SecureZeroMemory(now, sizeof now);  // no stray copy of a mask left on the stack for the search to find
        if (ok && want != t.zeroed) {
            ok = poke(t.at, want ? zero : t.orig);
            if (ok) t.zeroed = want, ++(want ? n.cleared : n.back);
        }
        if (!ok || (!t.worn && !t.zeroed)) {
            n.lost += !ok;
            g_t.erase(g_t.begin() + i);
            continue;
        }
        if (t.zeroed) ids.push_back(t.id);
        ++i;
    }
    std::sort(ids.begin(), ids.end());
    n.garments = int(std::unique(ids.begin(), ids.end()) - ids.begin());
    return n;
}

// What she wears now: every worn record's skin nodes. A mask already known keeps what the test knows of it.
void refresh(std::vector<Piece>& ps) {
    std::vector<Target> now;
    for (Piece& p : ps) gather(p, now);
    std::sort(now.begin(), now.end(), [](const Target& a, const Target& b) { return a.at < b.at; });
    for (size_t i = 1; i < now.size(); ++i)  // (0.73.36) a node two pieces share is kept if either is
        if (now[i].at == now[i - 1].at && (now[i].keep || now[i - 1].keep)) now[i].keep = now[i - 1].keep = true;
    now.erase(std::unique(now.begin(), now.end(), [](const Target& a, const Target& b) { return a.at == b.at; }), now.end());
    for (Target& t : g_t) t.worn = false;
    std::vector<Target> add;
    for (Target& n : now) {
        auto it = std::lower_bound(g_t.begin(), g_t.end(), n.at, [](const Target& t, uintptr_t a) { return t.at < a; });
        if (it != g_t.end() && it->at == n.at && it->lead == n.lead) { it->worn = true, it->keep = n.keep; continue; }
        if (it != g_t.end() && it->at == n.at) continue;  // the 4 bytes before it changed: left to apply, which lets it go
        add.push_back(n);
    }
    for (Target& t : add) g_t.insert(std::lower_bound(g_t.begin(), g_t.end(), t.at, [](const Target& x, uintptr_t a) { return x.at < a; }), t);
}

void hex(char* out, const uint8_t* b, int n) { for (int i = 0; i < n; ++i) snprintf(out + 2 * i, 3, "%02X", b[i]); }
// The log, when what she wears changes: each garment with skin masks, its record and masks (as the kit has them).
void report() {
    char line[900], h[72];
    int with = 0;
    for (const Piece& p : g_pieces) {
        int nodes = 0;
        for (const Target& t : g_t) nodes += t.worn && t.id == p.id && t.pack == p.pack && nonzero(t.orig);
        if (!nodes) continue;
        ++with;
        int len = snprintf(line, sizeof line, "skin masks: garment %llX (pack %08X, item %08X, category %08X, model %016llX%s): %d of %d records,", (unsigned long long)p.id,
                           p.pack, p.item, p.cat, (unsigned long long)p.draw, p.keep ? ", its mask kept" : "", p.chosen, p.recs);
        for (const Target& t : g_t) {
            if (!t.worn || t.id != p.id || t.pack != p.pack || !nonzero(t.orig) || len > int(sizeof line) - 120) continue;
            hex(h, t.orig, 32);
            char st[24] = "";
            if (t.state) snprintf(st, sizeof st, " state %u", t.lead);
            len += snprintf(line + len, sizeof line - len, " %s%s %llX %s;", kClsName[t.cls], st, (unsigned long long)t.at, h);
        }
        logf("%s", line);
    }
    int found = 0, kept = 0;
    for (const Piece& p : g_pieces) found += p.entry != 0, kept += p.keep;
    logf("skin masks: %zu pieces, %d in the game's garment table, %d with skin masks, %d kept masked (Keep Its Skin Mask; %zu garments set, %zu models known)",
         g_pieces.size(), found, with, kept, g_keep.size(), g_names.size());
}

// ---- Her own copies ----
constexpr int kMaxCand = 256, kMaxFound = 512;
struct Cand { uint8_t m[32]; uint8_t cls, k; uint64_t av; };  // k: the 8 bytes of the mask looked at first (av)
struct Copy { uintptr_t at; uint64_t seen; uint8_t orig[32]; uint8_t pre[16]; uint8_t put[32]; uint8_t cls, kind; bool zeroed, sure; uintptr_t obj; };  // kind: 1 record, 2 node; +4 private; 3 a character's look object (0.73.37: obj, its start)
// (0.73.37) the characters' look objects: the class's pointer at +0, the joined masks per slot from +0x250
constexpr uintptr_t kLookVt = 0x065009C0, kLookMasks = 0x250;
constexpr int kLookSlots = 6, kMaxLooks = 512;
uintptr_t g_heapLo = 0, g_heapHi = 0;  // the search's: the game's main heap (the allocation holding the garment list)
uintptr_t g_looks[kMaxLooks];
int g_nlooks = 0;
// The 16 bytes before a copy are as found (a look object: its class's pointer still at its start)
bool sameBefore(const Copy& c, const uint8_t* now16) {
    if (c.kind == 3) { uintptr_t vt = 0; return rd(c.obj, vt) && vt == g_base + kLookVt; }
    return !memcmp(now16, c.pre, 16);
}
// (0.73.36) per class, every area a kept garment she wears hides (its masks joined): her copies keep those bits. zeroed: the test
// wrote put there (the copy's own bits with those alone left), all 0 when nothing she wears is kept.
uint8_t g_keepM[3][32];
void keepMasks() {
    memset(g_keepM, 0, sizeof g_keepM);
    for (const Target& t : g_t)
        if (t.worn && t.keep) for (int i = 0; i < 32; ++i) g_keepM[t.cls][i] |= t.orig[i];
}
std::vector<Copy> g_c;                                 // sorted by address
Cand g_cand[kMaxCand];                                 // the search's: the masks looked for
int g_ncand = 0;
uint64_t g_cbits[1024];                                // 65536 bits: a quick no for most words
uint8_t g_kUsed = 0;
inline uint32_t hb(uint64_t v, int k) { return uint32_t(((v + uint64_t(k)) * 0x9E3779B97F4A7C15ull) >> 48); }
uintptr_t g_found[kMaxFound];                          // the search's: where they are
uint8_t g_foundCls[kMaxFound], g_foundKind[kMaxFound];
int g_nfound = 0, g_more = 0;
uint8_t g_curPrivate = 0;                              // the search's: 4 while in private memory
struct JobStats { uint64_t read = 0, skipped = 0; DWORD ms = 0; int regions = 0; double burst = 0, nap = 0, query = 0, wsQuery = 0; };
JobStats g_stats;
volatile LONG g_busy = 0, g_done = 0, g_stop = 0;
bool g_again = false;                                  // what she wears changed during a search: another one after it
Launch* g_launch = nullptr;
HANDLE g_thread = nullptr, g_evt = nullptr;
LARGE_INTEGER g_freq{}, g_slice{};
inline double msOf(int64_t d) { return double(d) * 1000.0 / double(g_freq.QuadPart); }
void rest() {  // about 1 ms of work, then 3 ms of rest: the game keeps the core
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if ((now.QuadPart - g_slice.QuadPart) * 1000 >= g_freq.QuadPart) {
        g_stats.burst = std::max(g_stats.burst, msOf(now.QuadPart - g_slice.QuadPart));
        Sleep(3);
        QueryPerformanceCounter(&g_slice);
        g_stats.nap = std::max(g_stats.nap, msOf(g_slice.QuadPart - now.QuadPart));
    }
}
// The two forms her copies have (m: the mask; 0x20 bytes before it readable). 1: a drawing record, u64 its id (not 0, small),
// u32 0, u32 its index (under 64). 2: a buffer's node, u32 0x4000 at -0x14, then 16 bytes of 0. 0: neither.
inline int formOf(const uint8_t* m) {
    uint64_t id, z0, z1;
    uint32_t zero, ix, flag;
    memcpy(&id, m - 16, 8), memcpy(&zero, m - 8, 4), memcpy(&ix, m - 4, 4);
    if (id && id < 0x100000000ull && !zero && ix < 64) return 1;
    memcpy(&flag, m - 0x14, 4), memcpy(&z0, m - 16, 8), memcpy(&z1, m - 8, 8);
    return flag == 0x4000 && !z0 && !z1 ? 2 : 0;
}
void scanRun(const uint8_t* p, size_t len, size_t from, size_t to) {
    __try {
        for (size_t i = std::max<size_t>(from, 0x20); i + 32 <= to && i + 32 <= len; i += 8) {
            for (int k = 0; k < 4; ++k) {
                if (!(g_kUsed >> k & 1)) continue;
                uint64_t v;
                memcpy(&v, p + i + 8 * k, 8);
                const uint32_t h = hb(v, k);
                if (!(g_cbits[h >> 6] >> (h & 63) & 1)) continue;
                int hit = -1, form = 0;
                for (int c = 0; c < g_ncand && hit < 0; ++c)
                    if (g_cand[c].k == k && g_cand[c].av == v && !memcmp(p + i, g_cand[c].m, 32) && (form = formOf(p + i)) != 0) hit = c;
                if (hit < 0) continue;
                if (g_nfound < kMaxFound)
                    g_found[g_nfound] = uintptr_t(p + i), g_foundCls[g_nfound] = g_cand[hit].cls, g_foundKind[g_nfound] = uint8_t(form | g_curPrivate), ++g_nfound;
                else ++g_more;
                break;
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
// (0.73.37) the look objects in a run of the main heap: the class's pointer, 8-byte aligned
void scanLooks(const uint8_t* p, size_t len, size_t from, size_t to) {
    const uint64_t vt = g_base + kLookVt;
    __try {
        for (size_t i = from & ~size_t(7); i + 8 <= to && i + 8 <= len; i += 8) {
            uint64_t v;
            memcpy(&v, p + i, 8);
            if (v != vt) continue;
            if (g_nlooks < kMaxLooks) g_looks[g_nlooks++] = uintptr_t(p + i);
            else ++g_more;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
using QWSEx = BOOL(WINAPI*)(HANDLE, PVOID, DWORD);
struct WsEx { void* va; ULONG_PTR attr; };  // PSAPI_WORKING_SET_EX_INFORMATION; attr bit 0: the page is in memory
constexpr size_t kPage = 0x1000, kChunk = 2u << 20, kPiece = 1u << 20;
// The game's mapped read-write memory that is in memory: what the GPU reads (0.73.33 also read 4 GB of private memory, 76-104 s).
void job(QWSEx q) {
    static WsEx ws[kChunk / kPage];
    const DWORD t0 = GetTickCount();
    g_stats = JobStats{};
    g_nfound = g_more = 0, g_nlooks = 0;
    QueryPerformanceFrequency(&g_freq), QueryPerformanceCounter(&g_slice);
    MEMORY_BASIC_INFORMATION mi{};
    uintptr_t a = 0x10000;
    for (;;) {
        if (g_stop || a >= 0x7FFFFFFF0000ull) break;
        const int64_t q0 = qpc();
        const bool got = VirtualQuery(reinterpret_cast<void*>(a), &mi, sizeof mi) != 0;
        g_stats.query = std::max(g_stats.query, msOf(qpc() - q0));
        if (!got) break;
        const uintptr_t rb = uintptr_t(mi.BaseAddress), end = rb + mi.RegionSize;
        if (end <= a) break;
        const bool heap = g_heapLo && rb < g_heapHi && end > g_heapLo && mi.Type == MEM_PRIVATE;  // (0.73.37) the main heap: look objects
        if (mi.State == MEM_COMMIT && (mi.Type == MEM_MAPPED || heap) && (mi.Protect & 0xFF) == PAGE_READWRITE && !(mi.Protect & PAGE_GUARD)) {
            ++g_stats.regions;
            g_curPrivate = mi.Type == MEM_PRIVATE ? 4 : 0;
            for (uintptr_t c = rb; c < end && !g_stop; c += kChunk) {
                const uintptr_t ce = std::min(end, c + kChunk);
                const size_t pages = (ce - c + kPage - 1) / kPage;
                for (size_t i = 0; i < pages; ++i) ws[i].va = reinterpret_cast<void*>(c + i * kPage), ws[i].attr = 0;
                const int64_t w0 = qpc();
                const bool in = q(GetCurrentProcess(), ws, DWORD(pages * sizeof(WsEx))) != 0;
                g_stats.wsQuery = std::max(g_stats.wsQuery, msOf(qpc() - w0));
                rest();
                if (!in) continue;
                for (size_t i = 0; i < pages && !g_stop;) {
                    if (!(ws[i].attr & 1)) { g_stats.skipped += kPage, ++i; continue; }
                    size_t j = i;
                    while (j < pages && (ws[j].attr & 1)) ++j;
                    const uint8_t* p = reinterpret_cast<const uint8_t*>(c + i * kPage);
                    const size_t len = std::min((j - i) * kPage, size_t(end - (c + i * kPage)));
                    g_stats.read += len;
                    for (size_t o = 0; o < len && !g_stop; o += kPiece) (heap ? scanLooks(p, len, o, std::min(len, o + kPiece)) : scanRun(p, len, o, std::min(len, o + kPiece))), rest();
                    i = j;
                }
            }
        }
        a = end;
    }
    g_stats.ms = GetTickCount() - t0;
}
void loop() {
    auto q = reinterpret_cast<QWSEx>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "K32QueryWorkingSetEx"));
    while (!g_stop) {
        WaitForSingleObject(g_evt, 250);
        if (g_stop) break;
        if (g_busy && !g_done) {
            if (q) job(q);
            InterlockedExchange(&g_done, 1);
        }
    }
}
void __fastcall run(void*) {
    Launch* l = g_launch;
    loop();
    InterlockedExchange(&l->state, 0);
}
bool alive() { return g_launch && (g_launch->state == 1 || g_launch->state == 2); }
// As findLaunch: the thread begins in a page of its own, never freed, so an unload can't come between its making and its first
// instruction. It is made once and waits for work.
bool launch() {
    if (alive()) return true;
    if (!g_evt) g_evt = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!g_evt) return false;
    if (!g_launch) {
        auto* l = static_cast<Launch*>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!l) return false;
        l->fn = reinterpret_cast<void*>(&run);
        const uint8_t a[] = {0x48, 0x83, 0xEC, 0x28, 0x49, 0xBA}, b[] = {0xB8, 1, 0, 0, 0, 0xBA, 2, 0, 0, 0, 0xF0, 0x41, 0x0F, 0xB1, 0x12, 0x75, 0x06, 0x31, 0xC9,
                             0x41, 0xFF, 0x52, 0x08, 0x31, 0xC0, 0x48, 0x83, 0xC4, 0x28, 0xC3};
        memcpy(l->code, a, sizeof a), memcpy(l->code + sizeof a, &l, 8), memcpy(l->code + sizeof a + 8, b, sizeof b);
        FlushInstructionCache(GetCurrentProcess(), l, sizeof *l);
        g_launch = l;
    }
    if (g_thread) CloseHandle(g_thread), g_thread = nullptr;
    InterlockedExchange(&g_launch->state, 1);
    g_thread = CreateThread(nullptr, 0, reinterpret_cast<LPTHREAD_START_ROUTINE>(reinterpret_cast<uintptr_t>(g_launch->code)), nullptr, 0, nullptr);
    if (!g_thread) { InterlockedExchange(&g_launch->state, 0); return false; }
    return true;
}
// The masks to look for among her own copies: each skin mask of what she wears, and per slot all of them joined.
void candidates() {
    g_ncand = 0;
    memset(g_cbits, 0, sizeof g_cbits), g_kUsed = 0;
    auto add = [](const uint8_t* m, uint8_t cls) {
        if (!nonzero(m) || g_ncand == kMaxCand) return;
        for (int i = 0; i < g_ncand; ++i) if (!memcmp(g_cand[i].m, m, 32)) return;
        Cand& c = g_cand[g_ncand++];
        memcpy(c.m, m, 32), c.cls = cls, c.k = 0;
        for (uint8_t k = 0; k < 4; ++k) {  // the first 8 bytes not all 0
            uint64_t v;
            memcpy(&v, m + 8 * k, 8);
            if (v) { c.k = k, c.av = v; break; }
        }
        const uint32_t h = hb(c.av, c.k);
        g_cbits[h >> 6] |= 1ull << (h & 63), g_kUsed |= uint8_t(1u << c.k);
    };
    // Per class: each garment's primary mask (joined over its primary record's nodes of that class), and its other masks.
    struct G { uint64_t id; uint8_t prim[32]; std::vector<const uint8_t*> other; };
    auto orInto = [](uint8_t* d, const uint8_t* s) { for (int i = 0; i < 32; ++i) d[i] |= s[i]; };
    uint8_t primLegs[32] = {};
    for (uint8_t c = 0; c < 3; ++c) {
        std::vector<G> gs;
        for (const Target& t : g_t) {
            if (!t.worn || t.cls != c || !nonzero(t.orig)) continue;
            add(t.orig, c);  // each mask alone
            auto it = std::find_if(gs.begin(), gs.end(), [&](const G& g) { return g.id == t.id; });
            if (it == gs.end()) gs.push_back(G{t.id, {}, {}}), it = gs.end() - 1;
            if (t.primary && !t.state) orInto(it->prim, t.orig);
            else it->other.push_back(t.orig);
        }
        const size_t n = std::min<size_t>(gs.size(), 6);
        for (uint32_t s = 1; s < (1u << n); ++s) {  // every subset of the garments, by their primary masks
            uint8_t m[32] = {};
            for (size_t g = 0; g < n; ++g) if (s >> g & 1) orInto(m, gs[g].prim);
            add(m, c);
        }
        uint8_t all[32] = {};
        for (const G& g : gs) orInto(all, g.prim);
        if (c) orInto(primLegs, all);
        for (size_t g = 0; g < gs.size(); ++g)  // all of them, with one garment by another of its masks
            for (const uint8_t* o : gs[g].other) {
                uint8_t m[32] = {};
                for (size_t h = 0; h < gs.size(); ++h) if (h != g) orInto(m, gs[h].prim);
                orInto(m, o), add(m, c);
            }
    }
    add(primLegs, 1);  // both leg slots joined
}
// Her copies made as asked: those of the classes asked for cleared, the rest put back; a copy is written only while its
// 16 bytes before and its mask are as the test left them. With check, the cleared ones are read too: one the game has written
// again is cleared again (and counted: it tells whether the game rewrites them).
struct DCount { int cleared = 0, back = 0, lost = 0, rewritten = 0, moved = 0; };
DCount applyCopies(uint8_t bits, bool check) {
    const uint64_t ms = GetTickCount64();
    DCount n;
    for (size_t i = 0; i < g_c.size();) {
        Copy& c = g_c[i];
        uint8_t d[32];  // (0.73.36) what it should hold: its own bits that a kept garment hides, else what it had
        bool want = (bits >> c.cls & 1) != 0;
        for (int b = 0; b < 32; ++b) d[b] = want ? uint8_t(c.orig[b] & g_keepM[c.cls][b]) : c.orig[b];
        want = want && memcmp(d, c.orig, 32) != 0;
        if (!c.sure) {  // found, never written: kept only while it reads the same, and written once it has for a second
            if (!want) { g_c.erase(g_c.begin() + i); continue; }
            if (!check) { ++i; continue; }
            uint8_t b[48];
            const bool same = peek(c.at - 16, b, 48) && sameBefore(c, b) && !memcmp(b + 16, c.orig, 32);
            SecureZeroMemory(b, sizeof b);
            if (!same) { ++n.moved, g_c.erase(g_c.begin() + i); continue; }
            if (ms - c.seen < 1000) { ++i; continue; }
            c.sure = true;
        }
        if (!c.zeroed && !want) { g_c.erase(g_c.begin() + i); continue; }  // not written and nothing to write (all of it kept): let go
        const bool as = c.zeroed && want && !memcmp(d, c.put, 32);  // already as wanted
        if (as && !check) { ++i; continue; }
        uint8_t now[48];
        bool ok = peek(c.at - 16, now, 48) && sameBefore(c, now);
        if (ok && c.zeroed && !memcmp(now + 16, c.orig, 32)) c.zeroed = false, ++n.rewritten;
        else if (ok) ok = !memcmp(now + 16, c.zeroed ? c.put : c.orig, 32);
        SecureZeroMemory(now, sizeof now);
        if (ok && (c.zeroed ? want && !memcmp(d, c.put, 32) : !want)) { SecureZeroMemory(d, sizeof d); ++i; continue; }
        if (ok) ok = poke(c.at, want ? d : c.orig);
        if (!ok) { SecureZeroMemory(d, sizeof d); ++n.lost, g_c.erase(g_c.begin() + i); continue; }
        if (want) c.zeroed = true, memcpy(c.put, d, 32), ++n.cleared;
        else c.zeroed = false, ++n.back;
        SecureZeroMemory(d, sizeof d);
        if (!c.zeroed) { g_c.erase(g_c.begin() + i); continue; }  // put back: forgotten (found again if still wanted)
        ++i;
    }
    return n;
}
void ask() {  // a search of her own copies for what she wears now
    if (g_busy) { g_again = true; return; }
    candidates();
    if (!g_ncand) return;
    g_heapLo = g_heapHi = 0;  // (0.73.37) the allocation that holds the garment list: the main heap, where the look objects are
    if (!g_t.empty()) {
        MEMORY_BASIC_INFORMATION mi{};
        if (VirtualQuery(reinterpret_cast<void*>(g_t.front().rec), &mi, sizeof mi) && mi.Type == MEM_PRIVATE) {
            const uintptr_t base = uintptr_t(mi.AllocationBase);
            uintptr_t a = base;
            for (int i = 0; i < 4096 && VirtualQuery(reinterpret_cast<void*>(a), &mi, sizeof mi) && uintptr_t(mi.AllocationBase) == base; ++i) a = uintptr_t(mi.BaseAddress) + mi.RegionSize;
            if (a > base && a - base <= (uintptr_t(8) << 30)) g_heapLo = base, g_heapHi = a;
        }
    }
    const int64_t l0 = qpc();
    const bool ok = launch();
    const double ms = msSince(l0);
    if (!ok) { logAlways("skin masks: the search thread couldn't be made"); return; }
    InterlockedExchange(&g_done, 0), InterlockedExchange(&g_busy, 1);
    SetEvent(g_evt);
    logf("skin masks: looking for %d masks among her own copies (the search thread %.1f ms)", g_ncand, ms);
}
// A search is over: what it found is taken (each copy's 16 bytes before and its mask kept, to check before every write).
void taken() {
    int fresh = 0, kinds[8] = {};
    const uint64_t ms = GetTickCount64();
    for (int i = 0; i < g_nfound; ++i) {
        Copy c{};
        c.at = g_found[i], c.cls = g_foundCls[i], c.kind = g_foundKind[i], c.seen = ms;
        auto kt = std::lower_bound(g_t.begin(), g_t.end(), c.at, [](const Target& x, uintptr_t a) { return x.at < a; });
        if (kt != g_t.end() && kt->at == c.at) continue;  // the kit's own node: the kit's part does it
        uint8_t now[48];
        const bool got = peek(c.at - 16, now, 48);
        memcpy(c.pre, now, 16), memcpy(c.orig, now + 16, 32);
        SecureZeroMemory(now, sizeof now);
        if (!got || !nonzero(c.orig)) continue;
        auto it = std::lower_bound(g_c.begin(), g_c.end(), c.at, [](const Copy& x, uintptr_t a) { return x.at < a; });
        if (it != g_c.end() && it->at == c.at) continue;
        ++kinds[c.kind & 7];
        g_c.insert(it, c), ++fresh;
    }
    // (0.73.37) her look object: one of its masks is one the search looked for; each of its masks goes by the half whose worn masks hold all of
    // its bits (both legs: the first)
    uint8_t all[3][32] = {};
    for (const Target& t : g_t)
        if (t.worn) for (int i = 0; i < 32; ++i) all[t.cls][i] |= t.orig[i];
    int hers = 0;
    for (int x = 0; x < g_nlooks; ++x) {
        const uintptr_t o = g_looks[x];
        uint8_t m[kLookSlots][32];
        uintptr_t vt = 0;
        if (!rd(o, vt) || vt != g_base + kLookVt || !peek(o + kLookMasks, m, sizeof m)) continue;
        bool mine = false;
        for (int k = 0; k < kLookSlots && !mine; ++k)
            for (int c = 0; c < g_ncand && !mine; ++c) mine = nonzero(m[k]) && !memcmp(m[k], g_cand[c].m, 32);
        if (!mine) { SecureZeroMemory(m, sizeof m); continue; }
        ++hers;
        for (int k = 0; k < kLookSlots; ++k) {
            if (!nonzero(m[k])) continue;
            int cls = -1;
            for (int c = 0; c < 3 && cls < 0; ++c) {
                bool in = nonzero(all[c]);
                for (int i = 0; i < 32 && in; ++i) in = !(m[k][i] & ~all[c][i]);
                if (in) cls = c;
            }
            if (cls == 0) {  // the upper body's and a leg's at once: not known which, left alone
                bool legs = false;
                for (int c = 1; c < 3 && !legs; ++c) {
                    bool in = nonzero(all[c]);
                    for (int i = 0; i < 32 && in; ++i) in = !(m[k][i] & ~all[c][i]);
                    legs = in;
                }
                if (legs) cls = -1;
            }
            if (cls < 0) continue;
            Copy c{};
            c.at = o + kLookMasks + uintptr_t(k) * 32, c.cls = uint8_t(cls), c.kind = 3, c.seen = ms, c.obj = o;
            memcpy(c.orig, m[k], 32);
            auto it = std::lower_bound(g_c.begin(), g_c.end(), c.at, [](const Copy& y, uintptr_t a) { return y.at < a; });
            if (it != g_c.end() && it->at == c.at) continue;
            ++kinds[3];
            g_c.insert(it, c), ++fresh;
        }
        SecureZeroMemory(m, sizeof m);
    }
    logf("skin masks: her copies searched in %lu ms (%d regions, %.0f MB in memory read, %.0f MB not in memory left alone): %d found%s, %d new "
         "(drawing records: %d GPU, %d private; buffer nodes: %d GPU, %d private; look objects: %d of the class, %d hers, %d masks of it); longest burst %.1f ms, "
         "longest rest %.1f ms, longest memory query %.1f ms, longest page query %.1f ms",
         g_stats.ms, g_stats.regions, g_stats.read / 1048576.0, g_stats.skipped / 1048576.0, g_nfound, g_more ? " (and more)" : "", fresh, kinds[1], kinds[5],
         kinds[2], kinds[6], g_nlooks, hers, kinds[3], g_stats.burst, g_stats.nap, g_stats.query, g_stats.wsQuery);
}

// on: the mod is on (Enabled); tell: the menu is open (a change made there gets a notice, a load or a change of clothes doesn't)
void tick(uintptr_t ped, bool on, bool tell) {
    const int64_t t0 = qpc();
    double msFind = 0, msRefresh = 0, msWrite = 0;
    const int want = on ? g_want.load() : 0;
    bool searched = false;
    if (g_busy && g_done) {  // a search of her copies is over
        InterlockedExchange(&g_done, 0), InterlockedExchange(&g_busy, 0);
        if (want) taken(), searched = true;
        if (g_again && want) g_again = false, ask();
    }
    if (!want) {
        if (g_appliedWant || !g_t.empty() || !g_c.empty()) {
            const int64_t w0 = qpc();
            for (Target& t : g_t) t.worn = false;
            const Count n = apply(0, false);
            const DCount d = applyCopies(0, false);
            msWrite = msSince(w0);
            logf("skin masks: off: %d put back in the kit, %d in her own copies, %d no longer as the test left them (%.2f ms)", n.back, d.back, n.lost + d.lost,
                 msWrite);
            if (tell) notifyf("Living Large: the body under clothes hidden again, as the game has it");
            if (n.back) g_rebuildDue = GetTickCount64() + 300;  // (0.73.39) built again with the masks
            g_t.clear(), g_c.clear();
        }
        g_appliedWant = 0, g_idsSig = 0, g_again = false;
        return;
    }
    const uint64_t now = GetTickCount64();
    bool looked = false, changed = false;
    if (now >= g_nextLook && ped) {  // what she wears, twice a second
        g_nextLook = now + 500;
        Table tb;
        if (!table(tb)) {
            if (!g_warned) {
                logf("skin masks: the game's garment table isn't where 1.0.2.1 has it (game+%llX): nothing done", (unsigned long long)kStoreOff);
                notifyf("Living Large: the game's garment table wasn't found; Body Under Clothes can't work with this game");
                g_warned = true;
            }
            return;
        }
        looked = true;
        std::vector<Piece> ps = piecesOf(ped);
        uint64_t sig = 1469598103934665603ull;
        for (Piece& p : ps) p.keep = keptDraw(p.draw) || (footCat(p.cat) && g_keep.count(footKey(p.id))), sig = (sig ^ p.id ^ (uint64_t(p.pack) << 17) ^ (uint64_t(p.keep) << 63)) * 1099511628211ull;  // (0.73.36: and what is kept)
        changed = sig != g_idsSig || want != g_appliedWant;
        if (changed) {  // ids not known yet, and those not found before, looked for in one pass
            const int64_t f0 = qpc();
            std::vector<uint64_t> miss;
            for (const Piece& p : ps) {
                auto it = g_entry.find(keyOf(p.id));
                uint64_t eid = 0;
                if (it == g_entry.end() || !it->second || !rd(it->second, eid) || eid != keyOf(p.id)) miss.push_back(keyOf(p.id));
            }
            std::sort(miss.begin(), miss.end());
            miss.erase(std::unique(miss.begin(), miss.end()), miss.end());
            if (!miss.empty()) {
                std::vector<uintptr_t> out(miss.size(), 0);
                scanTable(tb.ents, tb.n, miss.data(), int(miss.size()), out.data());
                for (size_t i = 0; i < miss.size(); ++i) g_entry[miss[i]] = out[i];
            }
            msFind = msSince(f0);
            g_idsSig = sig;
        }
        for (Piece& p : ps) {
            auto it = g_entry.find(keyOf(p.id));
            p.entry = it == g_entry.end() ? 0 : it->second;
        }
        const int64_t r0 = qpc();
        refresh(ps);
        msRefresh = msSince(r0);
        g_pieces = std::move(ps);
        if (changed) report();
    }
    if (!looked && !searched && want == g_appliedWant) return;
    const int64_t w0 = qpc();
    const Count n = apply(bitsOfWant(want), looked);
    keepMasks();  // (0.73.36)
    const DCount d = applyCopies(bitsOfWant(want), looked);
    msWrite = msSince(w0);
    if (n.cleared || n.back || n.lost || n.reloaded || d.cleared || d.back || d.lost || d.moved || changed) {
        int kinds[8] = {};
        for (const Copy& c : g_c) kinds[c.kind & 7] += c.zeroed;
        logf("skin masks: %s: %d garments cleared in the kit (%d masks cleared, %d put back, %d put back by the game, %d no longer as the test left them); "
             "her copies: %d cleared (%d of them written again by the game), %d put back, %d no longer as the test left them, %d changed before any write (left "
             "alone); cleared now: drawing records %d GPU, %d private, buffer nodes %d GPU, %d private, her look object's masks %d; table %.2f ms, records %.2f ms, writes %.2f ms",
             kWantName[want], n.garments, n.cleared, n.back, n.reloaded, n.lost, d.cleared, d.rewritten, d.back, d.lost, d.moved, kinds[1], kinds[5], kinds[2], kinds[6], kinds[3],
             msFind, msRefresh, msWrite);
        int kept = 0;  // (0.73.36)
        for (const Piece& p : g_pieces) kept += p.keep;
        if (tell && changed && (n.cleared || n.back || want != g_appliedWant))
            notifyf("Living Large: the body drawn under clothes (%s): %d of what you wear%s", kWantName[want], n.garments, kept ? "; hidden under what has Keep Its Skin Mask on" : "");
        if (tell && d.cleared && !changed) notifyf("Living Large: her own copies of the masks cleared too (%d)", d.cleared);
    }
    if (n.cleared || n.back) g_rebuildDue = GetTickCount64() + 600;  // (0.73.39) built again from the kit as it is now
    // (0.73.40) With Build Her Again on, no search of her copies: the rebuild draws her from the kit, and the search (since 0.73.37 a read of
    // about 1 GB, 3 s on a thread) found none of them in 0.73.39's test while the game slowed now and then.
    if (changed && !g_rebuildOn.load()) ask();
    g_appliedWant = want;
    const double all = msSince(t0);
    if (all > 20.0) logf("skin masks: a slow update, %.1f ms (table %.1f, records %.1f, writes %.1f)", all, msFind, msRefresh, msWrite);
}

// The unload: the search stopped, then the masks put back.
void stop() {
    InterlockedExchange(&g_stop, 1);
    if (g_evt) SetEvent(g_evt);
    if (g_launch) {
        if (InterlockedCompareExchange(&g_launch->state, 3, 1) == 1) g_launch = nullptr;
        for (int i = 0; g_launch && i < 5000 && g_launch->state == 2; ++i) Sleep(1);
        if (g_launch && g_launch->state == 2) pinModule("the skin mask search didn't stop");
        Sleep(20);
    }
    if (g_thread) CloseHandle(g_thread), g_thread = nullptr;
    if (!g_t.empty() || !g_c.empty()) {
        for (Target& t : g_t) t.worn = false;
        const Count n = apply(0, false);
        const DCount d = applyCopies(0, false);
        logf("skin masks: put back as the plugin unloads (%d in the kit, %d in her own copies, %d no longer as the test left them)", n.back, d.back,
             n.lost + d.lost);
    }
    if (g_evt) CloseHandle(g_evt), g_evt = nullptr;
    g_t.clear(), g_c.clear();
    g_appliedWant = 0, g_idsSig = 0, g_busy = g_done = 0, g_again = false;
    InterlockedExchange(&g_stop, 0);
}
}  // namespace skinmask
