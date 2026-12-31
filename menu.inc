// Living Large: where every row of the menu goes (0.63.4). The pages are written where their code is, as before; while they are made, their rows are only
// noted, and then put down by the list below, in its order. A row the list doesn't name stays on its old page, at the end. Handles given out meanwhile are
// ours (0x7E...) and are translated later. A saved row that moved has its value copied to its new place in values.ini, once; the old line stays, for going back.
namespace menu {
enum Src : char { MAIN = 'M', FX = 'E', FEEL = 'F', SCALE = 'W', LIFE = 'L', JOURNAL = 'J', CITY = 'C', CLOTHES = 'K', TOOLS = 'T', STATUS = 'S', MOTION = 'B', FOOD = 'A', REST = 'R', TOWN = 'U', BODY = 'O', ROOM = 'Q', SRCS };
struct Page { char id; const char *title, *label, *desc; bool heads; };  // heads: the headers written in the code are kept for what stays there
const Page kPages[] = {
    {MAIN, "Living Large", "", "", false},
    {BODY, "Living Large Body Shapes", "Body Shapes", "Make the body at Max yourself. The stages below grow evenly towards it.", true},
    {MOTION, "Living Large Body in Motion", "Body in Motion", "Swing, breathing, waddle and gravity; how soft parts press on seats, walls and each other; hands and gaze.", false},
    {CLOTHES, "Living Large Clothes", "Clothes", "How clothes follow the body, cloth stretch, jackets, and a size for each garment worn now.", true},
    {ROOM, "Room in Clothes", "Room in Clothes", "", true},
    {SCALE, "Living Large Scale", "Weight and Measurements", "The scale, sizes in centimetres, calories, how full they are, and where the weight goes.", false},
    {FOOD, "Living Large Food", "Food", "Prices, shops, perks, calories, favourite food, cravings, hiccups, burps and the food coma.", false},
    {FX, "Living Large Effects", "Movement and Strength", "How the weight slows and strengthens them, from Chubby 1 to Max: legs, breath, climbing, swimming, heat, and the buffs. Difficulty for each character.", false},
    {REST, "Living Large Rest and Aches", "Steps, Rest and Aches", "Heavy steps and their sounds, catching breath, leaning, sore feet, chafing.", false},
    {FEEL, "Living Large Mood", "Mood and Strangers", "How they feel, and what people in the street say and do.", false},
    {TOWN, "Living Large Around Town", "Seats, Cars and Gaps", "Furniture, homes, small cars, narrow gaps, doorways, crowds, water and tight clothes.", false},
    {CITY, "Living Large City", "People of the City", "Weights and figures of their own for the people of Vice City.", true},
    {LIFE, "Living Large Lifestyle", "Goals and Journal", "Conditioning, the day's activity, one goal at a time, and a line for each day.", true},
    {STATUS, "Living Large Status Icons", "On the Screen", "Status icons, notices and the stage names.", true},
    {TOOLS, "Living Large Tools", "Tools", "Change or preview a stage, try things at once, readings, the scooter, reload files.", false},
    {JOURNAL, "Living Large Journal", "", "", false},
};
struct Spot { char page; const char* what; };  // "#text": a heading; ">X": a link to page X; "X/label": the row, by the page it was written for. A label may end or begin with *.
const Spot kSpots[] = {
    {MAIN, "M/Enabled"}, {MAIN, "M/Mod Profile"}, {MAIN, "M/Hold This Size"}, {MAIN, "M/Held At"}, {MAIN, "M/Character"}, {MAIN, "M/Fat"}, {MAIN, "M/Other Character"},
    {MAIN, "#The Body"}, {MAIN, ">O"}, {MAIN, ">B"}, {MAIN, ">K"},
    {MAIN, "#Living Big"}, {MAIN, ">W"}, {MAIN, ">A"}, {MAIN, ">E"}, {MAIN, ">R"}, {MAIN, ">F"}, {MAIN, ">U"}, {MAIN, ">C"}, {MAIN, ">L"},
    {MAIN, "#The Mod"}, {MAIN, ">S"}, {MAIN, ">T"},

    {MOTION, "#Swing and Breathing"}, {MOTION, "M/Body Physics"}, {MOTION, "E/Bounce"}, {MOTION, "E/Physics by Stage"}, {MOTION, "E/*: Belly Type"}, {MOTION, "E/Falls with Gravity*"}, {MOTION, "E/Impact Ripple"}, {MOTION, "E/Landing Squash"}, {MOTION, "E/Soft Upper Arms"},
    {MOTION, "E/Belly Breathing"}, {MOTION, "E/Chest Breathing"}, {MOTION, "E/Waddle"}, {MOTION, "E/Heavy Posture"}, {MOTION, "E/Dancing and Shifting"}, {MOTION, "E/Hair Follows Lean"},
    {MOTION, "E/Double Chin Looking Down"}, {MOTION, "E/Double Chin Strength"},
    {MOTION, "#What Touches What"}, {MOTION, "E/Soft Touch"}, {MOTION, "E/Arms at the Sides"}, {MOTION, "E/Arms Into the Belly"}, {MOTION, "E/Arms Against the Chest"}, {MOTION, "E/Chest on the Belly"}, {MOTION, "E/Belly Folds"},
    {MOTION, "E/Thighs Together"}, {MOTION, "M/Arms Avoid Hips"}, {MOTION, "E/Belly Against Things"}, {MOTION, "E/Belly Reaches Walls"}, {MOTION, "E/Brushing Past People"},
    {MOTION, "#Sitting and Lying"}, {MOTION, "E/Soft Sitting"}, {MOTION, "E/Belly on the Lap"}, {MOTION, "E/Seats and Walls Behind"}, {MOTION, "E/Lying Down"}, {MOTION, "E/Belly on the Wheel"},
    {MOTION, "#Hands and Gaze"}, {MOTION, "F/Gestures"}, {MOTION, "F/Arm Carriage"}, {MOTION, "F/Gaze"}, {MOTION, "F/Hands Follow the Body"},

    {CLOTHES, "M/Clothes Fit"}, {CLOTHES, ">Q"}, {CLOTHES, "#Chest and Hips"}, {CLOTHES, "M/Chest Shape Under Tops"}, {CLOTHES, "M/Breast Slider Strength"}, {CLOTHES, "M/Clothes Follow Chest"}, {CLOTHES, "M/Clothes Follow Hips"}, {CLOTHES, "M/Clothes Cover Belly"}, {CLOTHES, "M/Clothes Follow Belly Swing"},
    {CLOTHES, "M/Clothes Room Behind"}, {CLOTHES, "#Cloth and Jackets"}, {CLOTHES, "M/Cloth Follows Body"}, {CLOTHES, "M/Cloth Room From Butt"}, {CLOTHES, "M/Cloth Follows Belly"}, {CLOTHES, "M/Cloth Room From Belly"}, {CLOTHES, "M/Belly Shape in Cloth"}, {CLOTHES, "M/Top Shape in Cloth"}, {CLOTHES, "M/Clothes Move Together"}, {CLOTHES, "M/Clothes Region Size"}, {CLOTHES, "M/Cloth Stretch"},
    {CLOTHES, "M/Cloth Stretch Between"}, {CLOTHES, "M/Cloth Stretch Below"}, {CLOTHES, "M/Jacket Edges Follow Chest"},

    {SCALE, "W/Calories and Weight"}, {SCALE, "W/Weight"}, {SCALE, "W/Next Sizes"}, {SCALE, "W/Fullness"}, {SCALE, "W/Stretched"}, {SCALE, "W/Today"},
    {SCALE, "#Measurements"}, {SCALE, "W/Chest"}, {SCALE, "W/Waist"}, {SCALE, "W/Belly"}, {SCALE, "W/Hips"}, {SCALE, "W/Weight by Day"}, {SCALE, "W/Waist by Day"}, {SCALE, "W/Show Chart"}, {SCALE, "L/Mirror Check"}, {SCALE, "L/Mirror Check at Home"},
    {SCALE, "#How Fast"}, {SCALE, "W/Gain Speed"}, {SCALE, "W/Loss Speed"}, {SCALE, "W/Fullness per Bite"}, {SCALE, "W/Meal Size"}, {SCALE, "W/Full Belly"}, {SCALE, "W/Stretches After"}, {SCALE, "W/Most Stretch"}, {SCALE, "W/Count Every Meal"},
    {SCALE, "#Where the Weight Goes"}, {SCALE, "F/*: Where Weight Goes"}, {SCALE, "F/Figure Strength"}, {SCALE, "F/Gradual Change"},

    {FOOD, "F/Last Food"}, {FOOD, "F/Craving"}, {FOOD, "F/Favourite Food"}, {FOOD, "F/Last Food Is the Favourite"}, {FOOD, "F/Name the Last Food"},
    {FOOD, "#Prices and Calories"}, {FOOD, "F/Food Prices"}, {FOOD, "F/Prices Now"}, {FOOD, "F/Calories by Item"},
    {FOOD, "#Shops"}, {FOOD, "F/Price Here"}, {FOOD, "F/Today's Special"}, {FOOD, "F/Best Known At"}, {FOOD, "F/Regulars"}, {FOOD, "F/Appetite Tax"}, {FOOD, "F/Dear Districts"}, {FOOD, "F/Special of the Day"}, {FOOD, "F/Healthy Costs More"},
    {FOOD, "#Perks"}, {FOOD, "F/Perks"}, {FOOD, "F/On the House"}, {FOOD, "F/Big Eater"}, {FOOD, "F/Comfort Food"}, {FOOD, "F/Sugar Rush"}, {FOOD, "F/Hearty Meal"}, {FOOD, "F/Light Eater"}, {FOOD, "F/Known Around Here"},
    {FOOD, "#What It Does"}, {FOOD, "F/Cravings"}, {FOOD, "F/Crash Diet"}, {FOOD, "E/Food Coma"}, {FOOD, "E/Food Coma Stagger"}, {FOOD, "E/Full Belly Weight"}, {FOOD, "E/Hiccups"}, {FOOD, "F/Burps"}, {FOOD, "F/Pleasantly Full"},

    {FX, "E/Effects"}, {FX, "E/Strength"}, {FX, "E/Now"}, {FX, "E/Breath"}, {FX, "E/Game Stamina"}, {FX, "E/At This Stage"},
    {FX, "#Each Character"}, {FX, "E/*: Difficulty"}, {FX, "E/*: Strength"}, {FX, "E/Conditioning Eases Debuffs"}, {FX, "E/Companion"},
    {FX, "#Slower on Foot"}, {FX, "E/Movement"}, {FX, "E/Momentum"}, {FX, "E/Stairs and Slopes"}, {FX, "E/Climbing and Falls"}, {FX, "E/Tall Walls Out of Reach"}, {FX, "E/Getting Up"}, {FX, "F/Stumbles"},
    {FX, "#Breath and Heat"}, {FX, "E/Stamina and Breath"}, {FX, "E/Midday Heat"}, {FX, "F/Shade Cools"}, {FX, "E/Heat Strain"}, {FX, "E/Sweat"}, {FX, "E/Sweat Buildup"}, {FX, "F/Soaked Through"}, {FX, "E/Camera Effects"},
    {FX, "#Water and Wheels"}, {FX, "E/Swimming"}, {FX, "E/Bicycles"}, {FX, "F/Motorcycles Under Weight"}, {FX, "F/Small Cars Under Weight"},
    {FX, "#Stronger"}, {FX, "E/Health"}, {FX, "E/Steady Footing"}, {FX, "E/Heavy Hits"}, {FX, "E/Second Wind"}, {FX, "E/Body Check"},

    {REST, "#Steps and Sounds"}, {REST, "E/Heavy Steps"}, {REST, "E/Skin Sounds"}, {REST, "E/Loud Sneaking"}, {REST, "E/Step Timing"}, {REST, "E/Step Rumble"}, {REST, "E/Heavy Gait"}, {REST, "E/Panting Sound"}, {REST, "E/Effort Sound"}, {REST, "F/Body Sounds"}, {REST, "F/Laughs and Coughs"},
    {REST, "#Resting"}, {REST, "E/Catch Breath"}, {REST, "E/Ground Rests"}, {REST, "E/Rest Spots"}, {REST, "F/Comfort Spots"}, {REST, "E/Tired of Standing"}, {REST, "E/Wall Leaning"}, {REST, "E/Lean When Idle"}, {REST, "E/Wall Distance"},
    {REST, "#Aches"}, {REST, "E/Feet, Back and Thighs"}, {REST, "E/Sore Feet and Back"}, {REST, "E/Chafing"}, {REST, "E/Limp Strength"},

    {FEEL, "F/Mood"}, {FEEL, "F/Out of Shape"}, {FEEL, "F/Out of Shape Now"}, {FEEL, "F/Settles Toward"},  /* (0.73.52: was Long Run, renamed in 0.73.50, so they fell to the end) */ {FEEL, "F/What Moves It"}, {FEEL, "F/Mood Effects Now"}, {FEEL, "F/Last Night"},
    {FEEL, "F/*: Feelings About Gaining"}, {FEEL, "F/Mood Shows"}, {FEEL, "F/Health Over Time"}, {FEEL, "F/Bad Nights"}, {FEEL, "F/Getting Used to It"}, {FEEL, "F/Usual Size"},
    {FEEL, "#Strangers"}, {FEEL, "F/How Often"}, {FEEL, "F/Jokes"}, {FEEL, "F/Kind Words"}, {FEEL, "F/Stares"}, {FEEL, "F/Step Aside"}, {FEEL, "F/Messages"}, {FEEL, "F/Lines as Game Subtitles"},

    {TOWN, "#Furniture"}, {TOWN, "F/Furniture Complains"}, {TOWN, "F/Seats That Break"}, {TOWN, "F/Sticky Seats"}, {TOWN, "F/Home"}, {TOWN, "F/This Is Home"}, {TOWN, "F/Forget Homes"},
    {TOWN, "#Vehicles"}, {TOWN, "F/Tight Seats"}, {TOWN, "F/Used to Each Car"}, {TOWN, "F/This Vehicle"}, {TOWN, "E/Vehicle Dip"}, {TOWN, "E/Dip Timing"},
    {TOWN, "#Tight Places"}, {TOWN, "F/Narrow Gaps"}, {TOWN, "F/Doorways"}, {TOWN, "F/Pushing Through Crowds"}, {TOWN, "F/Floating in Water"},
    {TOWN, "#Tight Clothes"}, {TOWN, "F/Tight Clothes"}, {TOWN, "F/This Outfit"}, {TOWN, "F/Seam Strain"}, {TOWN, "F/Tight Fit Holds Back"}, {TOWN, "F/Tight Clothes in the Heat"}, {TOWN, "F/Tight Clothes on Seats"},

    {LIFE, "L/Conditioning"}, {LIFE, "L/Today"}, {LIFE, "L/Activity Burn"}, {LIFE, "L/Calories Today"}, {LIFE, "L/Workouts Today"}, {LIFE, "L/Workouts"}, {LIFE, "L/Build Conditioning"}, {LIFE, "L/Metabolism"}, {LIFE, "L/Reset Conditioning"}, {LIFE, "#Goal"}, {LIFE, "L/Goal*"}, {LIFE, "L/Progress"}, {LIFE, "#Journal"}, {LIFE, "J/*"},

    {STATUS, "M/Stage Names In Fitness App"}, {STATUS, "M/Fitness App Details"}, {STATUS, "E/Tier Notices"},
    {STATUS, "#Notices and Tips"}, {STATUS, "S/On-Screen Tips"}, {STATUS, "S/Minutes Between Tips"}, {STATUS, "S/Notices in the Game's Feed"}, {STATUS, "S/Notice Seconds"}, {STATUS, "S/Name in Colour"},
    {STATUS, "#Status Icons"},

    {TOOLS, "#Playthrough"}, {TOOLS, "T/Playthrough"}, {TOOLS, "T/Start a New Playthrough"},  // (0.73.55)
    {TOOLS, "#Stage"}, {TOOLS, "T/Gain One Stage"}, {TOOLS, "T/Lose One Stage"}, {TOOLS, "T/Back to the Game's Level"},
    {TOOLS, "#Look Only, Nothing Kept"}, {TOOLS, "T/Preview"}, {TOOLS, "T/Preview Stage"}, {TOOLS, "E/Test Stage"}, {TOOLS, "T/Preview Past Max"}, {TOOLS, "T/Past Max Now"},
    {TOOLS, "#Weight"}, {TOOLS, "W/Gain 1 kg"}, {TOOLS, "W/Lose 1 kg"}, {TOOLS, "T/Big Meal"}, {TOOLS, "W/Empty Stomach"}, {TOOLS, "W/Unstretch the Stomach"},
    {TOOLS, "#Hands"}, {TOOLS, "F/Hand on the Belly"}, {TOOLS, "F/Pat the Belly"}, {TOOLS, "F/Both Hands on the Belly"}, {TOOLS, "F/Tug the Top Down"}, {TOOLS, "F/Stretch"}, {TOOLS, "F/Something on the Belly"},
    {TOOLS, "#Shakes and Sounds"}, {TOOLS, "F/Laugh"}, {TOOLS, "F/Cough"}, {TOOLS, "F/A Fright"}, {TOOLS, "F/Hiccup Now"}, {TOOLS, "F/Burp Now"}, {TOOLS, "F/Hear the Sounds"},
    {TOOLS, "#Mishaps and Tired Feet"}, {TOOLS, "F/Pop a Button"}, {TOOLS, "F/Stumble Now"}, {TOOLS, "F/Limp Now"}, {TOOLS, "F/The Chair Gives Way"}, {TOOLS, "T/Lean on Wall"}, {TOOLS, "T/Tire Feet and Thighs"}, {TOOLS, "T/Rest Feet and Thighs"},
    {TOOLS, "#Mood and People"}, {TOOLS, "F/Good News"}, {TOOLS, "F/Bad News"}, {TOOLS, "F/Crave Now"}, {TOOLS, "F/Somebody Speaks Now"},
    {TOOLS, "#Scooter"}, {TOOLS, "T/Mobility Scooter"}, {TOOLS, "T/Put Away Scooter"},
    {TOOLS, "#Readings and Files"}, {TOOLS, "M/Levels"}, {TOOLS, "M/Save"}, {TOOLS, "M/Game Record"}, {TOOLS, "W/Game's Balance"}, {TOOLS, "M/Clothes Fit Now"}, {TOOLS, "T/List What Is Drawn"}, {TOOLS, "T/Reload Settings Files"}, {TOOLS, "T/Test Game Subtitles"}, {TOOLS, "T/Test Game Notices"}, {TOOLS, "T/Reset Tips"}, {TOOLS, "T/Show a Tip Now"}, {TOOLS, "T/Test Butt Bones"}, {TOOLS, "T/Probe Cloth Copies"}, {TOOLS, "T/Build Her Again"}, {TOOLS, "T/Cycle Through Tips"}, {TOOLS, "#Experimental"}, {TOOLS, "T/Free Look in Scenes"},
};

enum Kind { ACTION, TOGGLE, INT, FLOAT, LIST, LINK, INFO, HEADER, TEXT };
struct Row {
    Kind kind; char src; std::string label, desc, fmt, prompt, initial;
    int32_t i[4] = {}; float f[4] = {}; std::vector<std::string> opts;
    void (*fn)() = nullptr; void* user = nullptr; KeroMenu to = 0;
    bool saved = false, shown = true, done = false; KeroItem real = 0;
};
constexpr KeroItem kOurs = 0x7E000000u;
KeroseneApiV1 g_table;                    // what g_api points to: Kerosene's own table with these calls in front
const KeroseneApiV1* g_real = nullptr;
std::vector<Row> g_rows;                  // kept: handles given out stay good
KeroMenu g_page[128];
bool g_noting = false;

char srcOf(KeroMenu m) {
    if (!g_noting || !m) return 0;
    for (const Page& p : kPages) if (g_page[int(p.id)] == m) return p.id == BODY || p.id == ROOM ? 0 : p.id;
    return 0;
}
KeroItem note(Row&& r) { g_rows.push_back(std::move(r)); return kOurs + KeroItem(g_rows.size() - 1); }
Row row(Kind k, char s, const char* l, const char* d, void* u) { Row r; r.kind = k, r.src = s, r.label = l ? l : "", r.desc = d ? d : "", r.user = u; return r; }
template <class F> void (*asFn(F f))() { return reinterpret_cast<void (*)()>(f); }
Row* ours(KeroItem h) { return h >= kOurs && h - kOurs < g_rows.size() ? &g_rows[h - kOurs] : nullptr; }
KeroItem real(KeroItem h) { const Row* r = ours(h); return r ? r->real : h; }

KeroMenu KEROSENE_CALL menu_create(void* c, const char* title) {
    for (const Page& p : kPages) if (title && !strcmp(p.title, title) && g_page[int(p.id)]) return g_page[int(p.id)];
    return g_real->menu_create(c, title);
}
KeroItem KEROSENE_CALL add_action(void* c, KeroMenu m, const char* l, const char* d, KeroActionFn fn, void* u) {
    if (const char s = srcOf(m)) { Row r = row(ACTION, s, l, d, u); r.fn = asFn(fn); return note(std::move(r)); }
    return g_real->add_action(c, m, l, d, fn, u);
}
KeroItem KEROSENE_CALL add_toggle(void* c, KeroMenu m, const char* l, const char* d, int32_t v, KeroToggleFn fn, void* u) {
    if (const char s = srcOf(m)) { Row r = row(TOGGLE, s, l, d, u); r.fn = asFn(fn), r.i[0] = v; return note(std::move(r)); }
    return g_real->add_toggle(c, m, l, d, v, fn, u);
}
KeroItem KEROSENE_CALL add_int(void* c, KeroMenu m, const char* l, const char* d, int32_t v, int32_t lo, int32_t hi, int32_t step, const char* fmt, KeroIntFn fn, void* u) {
    if (const char s = srcOf(m)) { Row r = row(INT, s, l, d, u); r.fn = asFn(fn), r.fmt = fmt ? fmt : "%d", r.i[0] = v, r.i[1] = lo, r.i[2] = hi, r.i[3] = step; return note(std::move(r)); }
    return g_real->add_int(c, m, l, d, v, lo, hi, step, fmt, fn, u);
}
KeroItem KEROSENE_CALL add_float(void* c, KeroMenu m, const char* l, const char* d, float v, float lo, float hi, float step, const char* fmt, KeroFloatFn fn, void* u) {
    if (const char s = srcOf(m)) { Row r = row(FLOAT, s, l, d, u); r.fn = asFn(fn), r.fmt = fmt ? fmt : "%.2f", r.f[0] = v, r.f[1] = lo, r.f[2] = hi, r.f[3] = step; return note(std::move(r)); }
    return g_real->add_float(c, m, l, d, v, lo, hi, step, fmt, fn, u);
}
KeroItem KEROSENE_CALL add_list(void* c, KeroMenu m, const char* l, const char* d, const char* const* o, uint32_t n, int32_t v, KeroIntFn fn, void* u) {
    if (const char s = srcOf(m)) { Row r = row(LIST, s, l, d, u); r.fn = asFn(fn), r.i[0] = v; for (uint32_t i = 0; i < n; ++i) r.opts.push_back(o[i] ? o[i] : ""); return note(std::move(r)); }
    return g_real->add_list(c, m, l, d, o, n, v, fn, u);
}
KeroItem KEROSENE_CALL add_link(void* c, KeroMenu m, const char* l, const char* d, KeroMenu to) {
    if (const char s = srcOf(m)) { Row r = row(LINK, s, l, d, nullptr); r.to = to; return note(std::move(r)); }
    return g_real->add_link(c, m, l, d, to);
}
KeroItem KEROSENE_CALL add_info(void* c, KeroMenu m, const char* l, const char* d, KeroTextFn fn, void* u) {
    if (const char s = srcOf(m)) { Row r = row(INFO, s, l, d, u); r.fn = asFn(fn); return note(std::move(r)); }
    return g_real->add_info(c, m, l, d, fn, u);
}
KeroItem KEROSENE_CALL add_header(void* c, KeroMenu m, const char* l) {
    if (const char s = srcOf(m)) return note(row(HEADER, s, l, "", nullptr));
    return g_real->add_header(c, m, l);
}
KeroItem KEROSENE_CALL add_text_input(void* c, KeroMenu m, const char* l, const char* d, const char* p, const char* v, KeroStringFn fn, void* u) {
    if (const char s = srcOf(m)) { Row r = row(TEXT, s, l, d, u); r.fn = asFn(fn), r.prompt = p ? p : "", r.initial = v ? v : ""; return note(std::move(r)); }
    return g_real->add_text_input(c, m, l, d, p, v, fn, u);
}
int32_t KEROSENE_CALL item_set_saved(void* c, KeroItem h, int32_t on) {
    if (Row* r = ours(h)) if (!r->real) { r->saved = on != 0; return KEROSENE_OK; }
    return g_real->item_set_saved(c, real(h), on);
}
int32_t KEROSENE_CALL item_set_visible(void* c, KeroItem h, int32_t on) {
    if (Row* r = ours(h)) if (!r->real) { r->shown = on != 0; return KEROSENE_OK; }
    return g_real->item_set_visible(c, real(h), on);
}
int32_t KEROSENE_CALL item_set_toggle(void* c, KeroItem h, int32_t v) { return g_real->item_set_toggle(c, real(h), v); }
int32_t KEROSENE_CALL item_set_int(void* c, KeroItem h, int32_t v) { return g_real->item_set_int(c, real(h), v); }
int32_t KEROSENE_CALL item_set_float(void* c, KeroItem h, float v) { return g_real->item_set_float(c, real(h), v); }
int32_t KEROSENE_CALL item_set_list(void* c, KeroItem h, int32_t v) { return g_real->item_set_list(c, real(h), v); }
int32_t KEROSENE_CALL item_set_label(void* c, KeroItem h, const char* v) { return g_real->item_set_label(c, real(h), v); }
int32_t KEROSENE_CALL item_set_badge(void* c, KeroItem h, int32_t v) { return g_real->item_set_badge(c, real(h), v); }
int32_t KEROSENE_CALL item_set_description(void* c, KeroItem h, const char* v) { return g_real->item_set_description(c, real(h), v); }
int32_t KEROSENE_CALL item_remove(void* c, KeroItem h) { return g_real->item_remove(c, real(h)); }

const KeroseneApiV1* begin(const KeroseneApiV1* api) {  // from here on rows are noted
    g_real = api, g_rows.clear(), g_rows.reserve(400);
    memset(&g_table, 0, sizeof g_table);
    memcpy(&g_table, api, std::min<size_t>(api->size, sizeof g_table));
    g_table.size = uint32_t(std::min<size_t>(api->size, sizeof g_table));
    std::fill(std::begin(g_page), std::end(g_page), 0);
    for (const Page& p : kPages) g_page[int(p.id)] = p.id == JOURNAL ? 0x7EFFFFFFu : p.id == BODY || p.id == ROOM ? 0 : api->menu_create(api->context, p.title);  // (the journal is no page any more; two are made by their own code)
#define HW_OVER(f) g_table.f = f
    HW_OVER(menu_create); HW_OVER(add_action); HW_OVER(add_toggle); HW_OVER(add_int); HW_OVER(add_float); HW_OVER(add_list); HW_OVER(add_link); HW_OVER(add_info);
    HW_OVER(item_set_visible); HW_OVER(item_set_toggle); HW_OVER(item_set_int); HW_OVER(item_set_float); HW_OVER(item_set_list); HW_OVER(item_set_label); HW_OVER(item_set_badge);
    HW_OVER(item_remove); HW_OVER(item_set_description); HW_OVER(item_set_saved); HW_OVER(add_header);
    if (KEROSENE_API_HAS(api, add_text_input)) HW_OVER(add_text_input);
#undef HW_OVER
    g_noting = true;
    return &g_table;
}
bool fits(const char* want, const std::string& label) {  // "abc", "abc*", "*abc", "*"
    const size_t n = strlen(want);
    if (n && want[0] == '*') return label.size() >= n - 1 && !label.compare(label.size() - (n - 1), std::string::npos, want + 1);
    if (n && want[n - 1] == '*') return !label.compare(0, n - 1, want, n - 1);
    return label == want;
}
std::string keyOf(const char* title, const std::string& label) {  // as Kerosene writes it
    std::string k = std::string(title) + "/" + label;
    for (char& c : k) if (c == '=' || c == '\n' || c == '\r') c = '_';
    return k;
}
const char* titleOf(char id) { for (const Page& p : kPages) if (p.id == id) return p.title; return ""; }
void put(void* c, KeroMenu m, Row& r) {
    const KeroseneApiV1* a = g_real;
    const char *l = r.label.c_str(), *d = r.desc.c_str();
    switch (r.kind) {
        case ACTION: r.real = a->add_action(c, m, l, d, reinterpret_cast<KeroActionFn>(r.fn), r.user); break;
        case TOGGLE: r.real = a->add_toggle(c, m, l, d, r.i[0], reinterpret_cast<KeroToggleFn>(r.fn), r.user); break;
        case INT: r.real = a->add_int(c, m, l, d, r.i[0], r.i[1], r.i[2], r.i[3], r.fmt.c_str(), reinterpret_cast<KeroIntFn>(r.fn), r.user); break;
        case FLOAT: r.real = a->add_float(c, m, l, d, r.f[0], r.f[1], r.f[2], r.f[3], r.fmt.c_str(), reinterpret_cast<KeroFloatFn>(r.fn), r.user); break;
        case LIST: { std::vector<const char*> o; for (auto& s : r.opts) o.push_back(s.c_str()); r.real = a->add_list(c, m, l, d, o.data(), uint32_t(o.size()), r.i[0], reinterpret_cast<KeroIntFn>(r.fn), r.user); break; }
        case LINK: r.real = a->add_link(c, m, l, d, r.to); break;
        case INFO: r.real = a->add_info(c, m, l, d, reinterpret_cast<KeroTextFn>(r.fn), r.user); break;
        case HEADER: r.real = a->add_header(c, m, l); break;
        case TEXT: r.real = a->add_text_input(c, m, l, d, r.prompt.empty() ? nullptr : r.prompt.c_str(), r.initial.c_str(), reinterpret_cast<KeroStringFn>(r.fn), r.user); break;
    }
    if (r.saved && r.real) a->item_set_saved(c, r.real, 1);
    if (!r.shown && r.real) a->item_set_visible(c, r.real, 0);
}
struct Place { char page; int row; const Spot* spot; };  // what goes down, in order
// (0.73.95) The release build (build.bat release) leaves the developer's rows out of the menu: readings and tests for finding
// faults, and the look-only preview past Max (no weight goes past Max). Their code stays; nothing of theirs is saved.
#ifdef LL_RELEASE
const char* const kDevOnly[] = {"M/Game Record", "W/Game's Balance", "M/Clothes Fit Now", "T/List What Is Drawn", "T/Test Game Subtitles",
                                "T/Test Game Notices", "T/Show a Tip Now", "T/Cycle Through Tips", "T/Test Butt Bones", "T/Probe Cloth Copies",
                                "T/Preview Past Max", "T/Past Max Now"};
#endif
std::vector<Place> plan() {
    std::map<char, std::vector<Place>> on;
#ifdef LL_RELEASE
    int dev = 0;
    for (Row& r : g_rows)
        for (const char* d : kDevOnly)
            if (!r.done && r.src == d[0] && r.kind != HEADER && r.kind != LINK && fits(d + 2, r.label)) r.done = true, ++dev;
    logf("menu: release build: %d developer rows left out", dev);
#endif
    // first the list, for all pages; then what it doesn't name, at the end of its own page
    for (const Spot& s : kSpots) {
        if (s.what[0] == '#' || s.what[0] == '>') { on[s.page].push_back({s.page, -1, &s}); continue; }
        for (size_t i = 0; i < g_rows.size(); ++i) {
            Row& r = g_rows[i];
            if (!r.done && r.src == s.what[0] && r.kind != HEADER && r.kind != LINK && fits(s.what + 2, r.label)) r.done = true, on[s.page].push_back({s.page, int(i), nullptr});
        }
    }
    for (size_t i = 0; i < g_rows.size(); ++i) {
        Row& r = g_rows[i];
        if (r.done || r.src == JOURNAL) continue;
        const Page* p = nullptr;
        for (const Page& q : kPages) if (q.id == r.src) p = &q;
        bool drop = !p;
        if (r.kind == LINK) for (const Page& q : kPages) drop |= g_page[int(q.id)] == r.to;  // links to pages are the list's business
        if (r.kind == HEADER) {  // only where the page keeps its own, and something is left under it
            bool any = false;
            for (size_t k = i + 1; k < g_rows.size() && !(g_rows[k].src == r.src && g_rows[k].kind == HEADER); ++k) any |= g_rows[k].src == r.src && !g_rows[k].done && g_rows[k].kind != LINK;
            drop |= !p || !p->heads || !any;
        }
        r.done = true;
        if (!drop) on[r.src].push_back({r.src, int(i), nullptr});
    }
    std::vector<Place> out;
    for (auto& page : on)
        for (size_t k = 0; k < page.second.size(); ++k) {  // (a heading with nothing under it is left out)
            const Place& a = page.second[k];
            const Place* b = k + 1 < page.second.size() ? &page.second[k + 1] : nullptr;
            const bool head = a.row < 0 && a.spot->what[0] == '#', next = b && b->row < 0 && b->spot->what[0] == '#';
            if (!head || (b && !next && !(b->row >= 0 && g_rows[b->row].kind == HEADER))) out.push_back(a);
        }
    return out;
}
// Values of rows that moved: copied in values.ini to where they are now, before Kerosene reads it. One copy of the file as it was is kept.
int moveValues(const std::vector<Place>& all) {
    const std::string path = g_dir + "values.ini";
    std::ifstream in(wpath(path), std::ios::binary);
    if (!in) return 0;
    const std::string was((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();
    std::map<std::string, std::string> kv;
    for (size_t a = 0; a < was.size();) {
        size_t e = was.find('\n', a);
        if (e == std::string::npos) e = was.size();
        std::string l = was.substr(a, e - a);
        a = e + 1;
        while (!l.empty() && l.back() == '\r') l.pop_back();
        const size_t q = l.find('=');
        if (q != std::string::npos && l[0] != '#' && l[0] != ';') kv[l.substr(0, q)] = l.substr(q + 1);
    }
    std::string more;
    int n = 0;
    for (const Place& p : all) {
        if (p.row < 0 || !g_rows[p.row].saved || g_rows[p.row].src == p.page) continue;
        const std::string to = keyOf(titleOf(p.page), g_rows[p.row].label);
        const auto old = kv.find(keyOf(titleOf(g_rows[p.row].src), g_rows[p.row].label));
        if (old != kv.end() && !kv.count(to)) more += to + "=" + old->second + "\n", ++n;
    }
    if (!n) return 0;
    const std::string keep = g_dir + "values before 0.60.ini", temp = path + ".new";
    if (GetFileAttributesW(wpath(keep).c_str()) == INVALID_FILE_ATTRIBUTES && !CopyFileW(wpath(path).c_str(), wpath(keep).c_str(), TRUE)) return -1;
    {
        std::ofstream f(wpath(temp), std::ios::binary | std::ios::trunc);
        f << was;
        if (!was.empty() && was.back() != '\n') f << "\n";
        f << more;
        f.flush();
        if (!f) return -1;
    }
    return MoveFileExW(wpath(temp).c_str(), wpath(path).c_str(), MOVEFILE_REPLACE_EXISTING) ? n : -1;
}
void finish(void* c) {  // all rows are known: down with them
    g_noting = false;
    g_page[BODY] = g_bodyPage, g_page[ROOM] = g_roomPage;
    const std::vector<Place> all = plan();
    const int moved = moveValues(all);
    if (moved) logf(moved > 0 ? "menu: %d saved values copied to their new pages" : "menu: values.ini couldn't be written: moved rows start at their defaults", moved);
    std::vector<KeroMenu> to(128, 0);
    int rows = 0;
    for (const Place& p : all) {
        KeroMenu m = g_page[int(p.page)];
        if (!m && p.row >= 0) m = g_page[int(g_rows[p.row].src)];  // (no more pages to be had: on its old one)
        if (!m) continue;
        if (p.row >= 0) { put(c, m, g_rows[p.row]), ++rows; continue; }
        if (p.spot->what[0] == '#') { g_real->add_header(c, m, p.spot->what + 1); continue; }
        for (const Page& q : kPages) if (q.id == p.spot->what[1] && g_page[int(q.id)]) g_real->add_link(c, m, q.label, q.desc, g_page[int(q.id)]);
    }
    int lost = 0;
    for (Row& r : g_rows) lost += !r.done;
    logf("menu: %d rows on their pages%s", rows, lost ? ", some without one" : "");
}
}  // namespace menu
