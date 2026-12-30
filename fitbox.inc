// Living Large (0.73.82): the Fitness app's lines in a box of our own drawing, made to look like the game's Fitness notification.
// The user: "Draw a lookalike box". The game's box can't be posted from outside: it is built inside one game script and handed to the
// UI by data binding (ModDev notes: phone-notifications-research), so no native shows it. This draws its shape from the game's layout
// (notification_message_condensed_fitness_tracker): a 784-wide panel with 16 of padding, a 142 ring on the left with the stat's icon
// in it, then the title and the text. Units of a 2160-high screen. (0.73.83) In the ring, the mod's own icon for what the line is
// about (the status icons' pictures): feet for the movement tier, fork and knife for the day, the scale for a new build.
// show() is called by news::tick on the script thread; draw() every frame from the effects tick. Nothing here calls the game.
namespace fx { int iconTexture(int i); }  // the status icons' pictures (body.inc)
namespace fitbox {
enum Kind { NONE = 0, TIER, DAY, BUILD };  // (0.73.83) what the line is about: its icon and its ring's colour
struct Box { char title[64]; char text[256]; float ring; int icon; double at; bool on; };
Box g_box{};
float g_x = 0.995f, g_y = 0.985f;  // On the Screen > Fitness Box Across / Down: the box's right edge and its bottom
int g_size = 100;                 // On the Screen > Fitness Box Size
std::atomic<bool> g_testAsk{false};  // On the Screen > Show a Fitness Box (the menu's thread: only this flag)
constexpr double kSecs = 8.0, kIn = 0.35, kOut = 0.5;

void show(const char* title, const char* text, float ring, int icon) {
    snprintf(g_box.title, sizeof g_box.title, "%s", title);
    snprintf(g_box.text, sizeof g_box.text, "%s", text);
    g_box.ring = ring, g_box.icon = icon, g_box.at = g_now, g_box.on = true;
}
bool up() { return g_box.on && g_now - g_box.at < kSecs; }

void draw() {
    if (g_testAsk.exchange(false)) show("Movement Tier", "Now moving at the Chubby tier. Sample words, to see the box: where it sits and how large it is.", 0.66f, TIER), logf("fitness box: a sample shown");
    if (!up()) return;
    if (g_api && KEROSENE_API_HAS(g_api, get_state) && (g_api->get_state(C()) & KEROSENE_STATE_CLEAN_MODE)) return;
    static float wide = 16.f / 9.f;
    static double look = 0;
    if (g_now >= look) {
        look = g_now + 2.0;
        RECT rc;
        const HWND w = GetForegroundWindow();
        DWORD pid = 0;
        if (w && GetWindowThreadProcessId(w, &pid) && pid == GetCurrentProcessId() && GetClientRect(w, &rc) && rc.bottom > 100) wide = std::min(4.f, std::max(1.f, float(rc.right) / float(rc.bottom)));
    }
    const double age = g_now - g_box.at;
    const float in = float(std::min(1.0, age / kIn)), fade = float(std::min(1.0, std::min(age / 0.2, (kSecs - age) / kOut)));
    const float ease = 1.f - (1.f - in) * (1.f - in) * (1.f - in);
    auto rgba = [&](uint32_t rgb, float a) { return (rgb << 8) | uint32_t(std::max(1.f, std::min(255.f, a * fade * 255.f))); };

    // the layout, in screen heights (u: one unit of the game's 2160-high layout)
    const float u = (1.f / 2160.f) * float(g_size) / 100.f;
    const float boxW = 784.f * u, pad = 16.f * u, ringBox = 144.f * u, colGap = 16.f * u;
    const float titleSize = 40.f * u, textSize = 34.f * u, lineGap = 1.25f;
    const float textW = boxW - 2.f * pad - ringBox - colGap;  // in screen heights
    // the text wrapped by words to the text column (font 0, measured as drawn)
    std::vector<std::string> lines;
    {
        const std::string all = g_box.text;
        std::string line;
        for (size_t p = 0; p <= all.size();) {
            size_t q = all.find(' ', p);
            if (q == std::string::npos) q = all.size();
            const std::string word = all.substr(p, q - p);
            const std::string tryIt = line.empty() ? word : line + " " + word;
            if (!line.empty() && getTextWidthFont(tryIt.c_str(), textSize, 0) * wide > textW) lines.push_back(line), line = word;
            else line = tryIt;
            p = q + 1;
        }
        if (!line.empty()) lines.push_back(line);
        if (lines.size() > 5) lines.resize(5), lines.back() += "...";
    }
    const float textH = titleSize * lineGap + textSize * lineGap * float(lines.size());
    const float boxH = 2.f * pad + std::max(ringBox, textH + 8.f * u);
    // where: the right edge at Across, the bottom at Down; it slides in from the right
    const float bw = boxW / wide, x = g_x - bw + (1.f - ease) * (bw * 0.35f), y = g_y - boxH;

    drawBlur(x, y, bw, boxH, 0.012f, 0);  // (only where ViceHook draws in the game's frame; otherwise nothing)
    drawGradient(x, y, bw, boxH, rgba(0x1B2026, 0.86f), rgba(0x111418, 0.90f), 0, 14.f * u, 0.f);
    drawGradient(x, y, bw, boxH, rgba(0xFFFFFF, 0.10f), rgba(0xFFFFFF, 0.04f), 0, 14.f * u, 1.5f * u);

    // the ring: its outline, the dark track and the stat's fill from the top, clockwise; the icon in the middle
    static const uint32_t kStat[4] = {0xF3ECEE, 0xE5475B, 0x4FB0EE, 0xF08A2E};  // none, the tier, the day, a build
    const uint32_t col = kStat[std::max(0, std::min(3, g_box.icon))];
    const float cy = y + pad + ringBox * 0.5f, cx = x + (pad + ringBox * 0.5f) / wide;
    auto arc = [&](float r, float from, float to, float width, uint32_t c) {  // from, to: 0..1 of a turn from the top
        const int n = std::max(2, int(std::ceil((to - from) * 64.f)));
        for (int i = 0; i < n; ++i) {
            const float a0 = 6.2831853f * (from + (to - from) * (float(i) - 0.06f) / float(n));
            const float a1 = 6.2831853f * (from + (to - from) * (float(i + 1) + 0.06f) / float(n));
            drawLine(cx + r * std::sin(a0) / wide, cy - r * std::cos(a0), cx + r * std::sin(a1) / wide, cy - r * std::cos(a1), width, c);
        }
    };
    arc(71.f * u - 1.f * u, 0.f, 1.f, 2.f * u, rgba(0xFFFFFF, 0.18f));
    const float ringR = 55.f * u, ringW = 12.f * u;
    arc(ringR, 0.f, 1.f, ringW, rgba(0x3A4048, 0.95f));
    const float fill = std::isfinite(g_box.ring) ? std::max(0.f, std::min(1.f, g_box.ring)) * std::min(1.f, float(age / 0.9)) : 0.f;
    if (fill > 0.005f) arc(ringR, 0.f, fill, ringW, rgba(col, 1.f));
    static const int kIcon[4] = {-1, icons::FEET, icons::FOOD, icons::WEIGHT};
    const int which = kIcon[std::max(0, std::min(3, g_box.icon))];
    const int tex = which >= 0 ? fx::iconTexture(which) : -1;
    const float iconS = 64.f * u;  // (0.73.83: drawn as it is; 0.73.82's added light didn't show)
    if (tex >= 0) drawImage(tex, cx - iconS * 0.5f / wide, cy - iconS * 0.5f, iconS / wide, iconS, 0.95f * fade);

    // the title and the text
    const float tx = x + (pad + ringBox + colGap) / wide;
    float ty = y + pad + 4.f * u;
    if (textH < ringBox) ty += (ringBox - textH) * 0.5f;
    drawTextFont(g_box.title, tx, ty, titleSize, rgba(0xFFFFFF, 0.97f), 0, 3);
    ty += titleSize * lineGap;
    for (const std::string& l : lines) drawTextFont(l.c_str(), tx, ty, textSize, rgba(0xC9CED4, 0.95f), 0, 0), ty += textSize * lineGap;
}
}  // namespace fitbox
