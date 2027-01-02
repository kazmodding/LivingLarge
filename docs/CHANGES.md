# Living Large (from Heavy Weight): every version and idea so far (2027-01-01, up to 0.73.98)

| Mark | Meaning |
|---|---|
| ✅ | Built, and you said it works, or the log shows it working |
| 🔵 | Built, but nobody has confirmed how it looks in game |
| 🔴 | A fix for something found broken |
| 🟡 | Partly built, or built with something missing |
| ⬜ | Not built yet |
| ❌ | Dropped, or not possible right now |

## 0.73.98

- 🔵 The save slots are recognised on CNF 2.0 (`cnf.exe`) too, so weight, stages and the rest go with each save there. CNF names a save's
  folder by a number worked out from the slot's name, and keeps the save and its header the other way round. Nothing changes on LarpCity.

## 0.73.97

- 🔴 No more short freeze when a piece of her clothing changes (a vest, a bag strap, a necklace; getting in or out of a car swaps some of
  them). Once the closest shape was moved, the mod looked for the piece's other levels of detail, and first asked Windows how large the
  game's main heap is, in a way that counts all its pages: 41 to 69 ms on the game's own thread, 12 times in 49 minutes of play. It now
  asks the allocation's own record (0.002 ms on a test block against 3 ms) and tells the pages to read by what the working set says of
  each. What is looked for, moved and put back is as before. The same question in the skin masks' search is gone too.

## 0.73.96

- 🔴 Gaining works again: a full stomach digests in 5 hours of the game's clock (was 12), and the new row Digestion Time (Weight and
  Measurements, 1 to 24 hours) sets it. Calories reach the body only as the stomach empties, so in 12 hours ordinary meals let
  through about 2600 kcal a day at Fullness per Bite 60 (1300 at the default 120), near or under what she uses at rest: eating all she could held the weight at best, while a day without food
  took off about 1 kg, so losing beat gaining whatever Gain Speed and Loss Speed said. In 5 hours it is about 6300 (3200). She is
  hungry again sooner, and the full belly and being full pass sooner; a bigger stomach still takes longer. 12: as before.
- The log notes stretches of the game's clock the scale lets go, and why (a game day of 7 minutes of play counted 876 kcal used).

How it compares, worked out with the mod's own code: 93.5 kg, 105 points of capacity, the default Gain Speed 100 % and Loss Speed
50 %, a 735 kcal burger as the meal, per day of the game's clock over five days.

| What she eats | Fullness per Bite | 12 hours (0.73.95) | 5 hours (0.73.96) |
|---|---|---|---|
| Nothing | any | -0.97 kg | -0.97 kg |
| 3 burgers a day (2205 kcal) | 120 % (default) | -0.36 kg (only 1336 kcal fit) | +0.72 kg |
| 5 burgers a day (3675 kcal) | 120 % (default) | -0.36 kg (only 1336 kcal fit) | +0.88 kg (2271 kcal fit) |
| 3 burgers a day (2205 kcal) | 60 % | +0.49 kg | +0.78 kg |
| 5 burgers a day (3675 kcal) | 60 % | +1.55 kg (only 2671 kcal fit) | +5.38 kg |
| A burger whenever one fits, 7:00 to 23:00 | 60 % | +1.48 kg (2646 kcal) | +9.56 kg (5145 kcal) |

## 0.73.95

- The release build (`build.bat release`) leaves the developer's rows out of the menu: Tools > Game Record, Game's Balance, Clothes
  Fit Now, List What Is Drawn, Test Game Subtitles, Test Game Notices, Show a Tip Now, Cycle Through Tips, Test Butt Bones and Probe
  Cloth Copies, and the look-only Preview Past Max with Past Max Now. Their code stays, and a build without `release` still has them.
  Players keep Levels, Save, Test Stage, Reload Settings Files, Reset Tips, Build Her Again, Detailed Log and Free Look in Scenes.
- `make_release.py` packs only a release build of the version in the source.

## 0.73.94

- Leaving a rest or a lean with the stick or a button plays the game's own way out again (the getting up, stepping off the wall).
  Since 0.71.4 the player's input asked for the game's quick way out, which often has none, and the mod cut what did play 1 s in:
  she stood straight up at once. Now the player's input asks for the normal way out and nothing cuts it while it plays (8 s at
  most). A weapon in the hands or a fight still uses the quick one.

## 0.73.93

- Catching breath and leaning on a wall no longer end without the player. The mod read the pad's stick by itself and took anything
  past 7000 as the player moving; a pad that rests at 7000-9300 (stick drift), or a thumb resting on the stick, ended a rest a second
  or a few in, and a lean before it began. The game's own move control (with its dead zone) still reads the stick; the raw stick now
  counts only past half its way.
- A lean given up before it starts says why in the log.

## 0.73.92

- 🔴 The shower put her own clothes back on for a few seconds (2026-12-30 18:08:04: WardrobeStudio logged her outfit FD375F91 between the shower's bare A714BF1A and E2C176D8, 3.5 s). Build Her Again (Body Under Clothes) builds her look from her outfit record, and a scene dresses her in an outfit of its own that the record doesn't hold. Her look is now built again only once no scene plays, 1.5 s after it ends (the game builds her itself as a scene ends); the log says so once when it waits.

## 0.73.91

- ❌ Body in Motion > Constant Hurt Look removed, with Tools > Hurt Look Now, at the user's word. The limp after a hard landing and the food coma's hurt look stay (Heavy Gait).
- ❌ Body in Motion > Still in Photo Mode removed: the mod always stands still while the game's time does (the user: it is expected, not an option).
- 🔵 Defaults: the user's own settings (values.ini, 2026-12-30) are now the mod's defaults, every row but Body Shapes and Room in Clothes: 43 rows, each with its menu default and the value the mod starts from (Kerosene calls a row back only with a saved value). Among them: Cloth Follows Body, Cloth Follows Belly, Belly Shape in Cloth and Top Shape in Cloth 100, cloth room 0.5 cm, Chest Shape Under Tops 100, Clothes Move Together 100, Clothes Region Size 20 cm, Cloth Stretch Between 100 and Below 40, Belly Breathing 100, Double Chin Looking Down off and Strength 100, Loss Speed 50, Fullness per Bite 120, Food Coma Stagger 80, Full Belly Weight 200, Hiccups 30, Heavy Steps 100, Skin Sounds 50, Step Timing 50 ms, Panting Sound 3, Effort Sound 7, Lean When Idle 20 s, Wall Distance 0.60 m, Chafing 50, Limp Strength 200, Lucia Self-Conscious, How Often 20, Messages 0, Seats That Break 1, Dip Timing 1.7 s, City People 50 and Heaviest 100, Goal Reach a Stage at stage 4, status icon names always, at 0.98 / 0.12, size 90, Fitness box at 0.995 / 0.985.
- 📄 Weight Past Max: never built past the preview. MORBIDLY-OBESE-STUDY.md (2026-12-21) planned a real state past Max (Allow Morbidly Obese); only its first step, Tools > Preview Past Max (look only), went in (0.63.0). The weight still stops at Max + 5 kg.

## 0.73.90

- 🔵 Catch Breath: the log now names the input that ended a rest "by the player" (the move control, a pad stick, button or trigger, a key). The rests were cut after 0.4 to 9 s with nothing pressed (2026-12-30), and the check has not changed since it was written, so something now reports input: this line finds what. A lean on a wall goes through the same check: the only lean that started on 2026-12-30 ended after 0.0 s "by the player".
- 🔵 Leaning on a wall: when no wall is found, the log now says how many of the 16 rays hit something, how many of those were upright and how near the nearest was. Tools > Lean on Wall found "nothing upright within 1.8 m" beside a wall (2026-12-30).
- 🔴 Pushing Through Crowds (F031): people were pushed from up to 1.45 m away and thrown to the ground. Now only who touches her (0.48 m + a quarter metre at Max, a little more with speed), and a nudge of at most 1.4 m/s instead of up to 4.6 m/s. Body Check's reach is down from 1.0 m to a touch as well; its knock-down stays.
- 🔵 Early access: Detailed Log starts off on a new install (a saved value is kept). The rows still being worked on say "Experimental." at the start of their description: Cloth Stretch (3 rows), Laughs and Coughs, Furniture Complains, Seats That Break, Workouts, Build Conditioning, Metabolism, Feelings About Gaining and the Strangers rows. Labels unchanged, so saved values still load.

## 0.73.89

- Room in Clothes, Vest: a vest without values of its own takes All Other Clothes' values, never its layer's. Since 0.73.85 the shirt under it owns the top layer, and the vest (it hangs on the skin's bones, moved by its own vertices) took the layer's values, the shirt's. The user: "the top detects the shirt, but the sliders still change the vest, not the shirt underneath".

## 0.73.88 (2026-12-30)

- 🔴 A freeze as the game saved (an update of 608 ms on 2026-12-30, 10:13:51; the user: "Fix it"). One save of the game is about four files, and for each of them the mod wrote its own files again (stages, body, mood, playthrough: some twenty writes on the game's thread). Now they are written once per save, at its first file. In a test of 48,000 made-up saves, in play and in the pause menu, with loads between them: once instead of four times in play, the same kept as before.
- If a stage changes in the middle of a save, the save keeps what she had as it began (before: what she had at its last file).
- The log says when keeping a save took more than 20 ms, and which files took it.

## 0.73.87 (built 2026-12-30)

- 🔴 The quarter-second freezes of the evening of 2026-12-29 (the user: "there were still a lot of stuttering"). The names of worn models were read from memory the game had already used for something else; each failed read was caught, but LarpCity writes a report for every one, about 4 ms, and one lookup made about 45. Such reads now go through Windows, which only says no. An address no memory can have isn't tried at all. A garment whose model is gone is looked at once a second, not every update.
- 🔴 Skeletons were checked with Windows' memory question (VirtualQuery), which takes 5 to 23 ms in the game's 1.1 GB heap: four times a second for the played character, twice for each change of a slider or of clothes, twice a second for each of up to 12 people with Body Physics, twice a second for Keep Its Skin Mask, and in every look at the people or vehicles nearby (a near miss: eight times a second). One byte of each page is read instead, under 0.01 ms.
- The same question to the game is asked once an update (is she aiming, armed, in a car, where is she, and 18 more). Any call that may change something drops the answers.
- People nearby: not asked whether each is a person (the list holds nobody else); in the look for a fight, whether they fight comes first.
- The search for a garment's other levels of detail asks about each area of memory once, not for every MB.
- Log: the steps before the timed parts of an update, when over 20 ms (one of 608 ms just after an autosave was in none of the parts: cause not known yet), and how many questions a frame were answered from the same update.

## 0.73.86

- Fitness app: log lines of why our text is in the app or not (on, stage, words made, ViceHook's label set), each time that changes. The user: "the information is still not there". The last log showed the body line read and our words made ("Musculatura - ~2~ ... Gordura corporal - ~3~"), but never "set through ViceHook" nor a refusal.

## 0.73.85

- Room in Clothes: For has a new choice, Vest: body armour (the swat, military, law and motocross vests, the swat loadout), gilets and life vests, waistcoats. The user: "When the character is wearing a bulletproof vest, the sliders dont align correctly. We need a new page for vests in room for clothes". The swat vest owned her top layer, so Top or Dress set the vest and the T-shirt under it took the vest's values. A vest is now like a jacket: never the top or the top layer's owner, its own values on its own parts.

## 0.73.84 (built 2026-12-29)

- Stomach capacity grows with the weight: Low 30, Chubby 1 50, High 3 100 (what every size held before), Max 130, straight between them and by the weight itself, not in jumps at a new stage. Weight and Measurements: Capacity at Low, Chubby 1, High 3 and Max.
- Digestion is the same speed at every size: 100 points in about 12 hours of the game's clock. A bigger, fuller stomach stays full longer (a full Max stomach about 15.6 hours, a full Chubby 1 about 6).
- Stretching as before: each stretch is a tenth more of the capacity, up to +100%; stuffed is a fifth over full.
- Fullness, the log and the meal notices are in points ("32 of 50, stuffed at 60"). Full Belly unchanged (by how full the stomach is, for its size).
- Room in Clothes: a log line of what the page reads when its pick or the clothes change (the user: nothing detected in Lucia's Top or Dress).

## 0.73.83 (built 2026-12-29)

- The Fitness box's ring now holds the mod's own icon for what the line is about: feet for the movement tier, fork and knife for the day's report, the scale for a new build. The ring's colour goes with it (red, blue, orange). 0.73.82's game stat icon was loaded but drawn as added light, which didn't show.

## 0.73.82 (built 2026-12-29)

- The Fitness app's lines (a new movement tier, the day's report, a heavier or lighter build) now come in a box of the mod's own drawing, shaped like the game's Fitness notification: a ring with the app's stat icon (the game's own pictures, read from the game files as it runs), a title and the text, sliding in at the bottom right. The game's own box can't be posted from outside: it is built inside one game script and handed to the phone's UI directly, with no native to call. ViceHook's phone card, used before, showed as plain side text.
- The ring: the tier of three, what was eaten of what was used that day, and the stage of all of them.
- On the Screen: Fitness Box Across, Down and Size, and Show a Fitness Box (sample words). Fitness as Phone Cards off: notices, as before.

## 0.73.81 (built 2026-12-29)
- 🔵 Room in Clothes > Body Under Clothes and Keep Its Skin Mask are each Jason's and Lucia's own (the user: "so Jason and Lucia can have their own settings"). The page shows the played character's, and what the game draws follows whoever you play. Both are kept in garments.ini (bodyunder.jason / bodyunder.lucia, keepmask.jason.<garment> / keepmask.lucia.<garment>); Body Under Clothes is no longer one of Kerosene's saved values. What was set before (one value, one list of garments) is given to both at the first start, so nothing changes until you change one.

## 0.73.80 (built 2026-12-29)
- 🔵 The stage names and details were gone from the Fitness app, and the stage from the pause menu's Body Fat row, since ViceHook 0.33.0 (with Kerosene 0.15.0). That ViceHook hooks the game's text lookup itself (for its text labels, pause rows and radio names), and the mod checked that function's first bytes before using it, so it found a jump there and gave up ("Fitness app names: the game's text lookup wasn't found"). With a ViceHook that has text labels, both now go through ViceHook's textLabelSet, the way it means them to be changed; the mod's own way only with an older ViceHook. A label holds up to 511 bytes: Fitness App Details lines past that are left out from the end.

## 0.73.79 (built 2026-12-29)
A pass for hitches (the user: "refine anything that could create a hitch. Also clean up unused parts of the mod or trash from older versions").
- 🔵 Changing clothes binds her skeleton again, up to 12 times while it settles, and "span and front" took up to 87 ms of each. The rest place of a bone was worked out by walking every garment part once for the bone and once for each bone above it, hundreds of times a bind. Now each is worked out once an update.
- 🔵 Lean When Idle looked for a wall with 24 blocking probes in one frame, every 10 s while she stood still. Its 16 rays round the body now go two a frame in the second and a half before, and are kept for 2 s.
- 🔵 Lifestyle's once-a-second work (calories, workouts, the mirror, the figure, the goal) is spread over four frames (2-3 ms in one before).
- 🔵 cloth_follow.txt (Cloth Follows Body's report) was written every 5 s, the file opened for each line: now once a report, only with Detailed Log on, and started afresh past 1 MB. The same for cloth_probe.txt.
- The log names the effects' slowest parts on a slow update ("slow update: the effects' slowest parts: ..."), and says it every 2 s (was 5 s), for the next pass.
- Removed: what was left of Belly as a Shelf (removed in 0.73.62): its check at each start for a thing an earlier copy left listed every object in the world.
- 🔵 Tight Clothes: a garment's close-up model ("+hi", streamed in near the camera; the sun dress has one of 5581 vertices) is found and moves too, looked for again every 3 s; one streamed out is forgotten. The log: "tight clothes: ...: its close-up model (...) found" and once the names next to it in the game's draw table.
- 🔵 Hands Follow the Body: the gap between the skin and the palm goes by what she wears (bare 4 mm, a top 9 mm, a jacket, hoodie or coat 20 mm; 8 mm for all before), and 14 points over the palm, its heel too, keep it out of the body (8 before).
- 🔵 Midday Heat: none in the rain or in a car (a bike still counts).
- The mods folder: 84 old copies of the mod (279 MB) moved to Larp\backups\old-livinglarge-copies-2026-12-29.

## 0.73.78 (built 2026-12-28)
- 🔵 Sitting or lying, the arms' angles are the game's (the user: "While the character is sitting, laying on a bed, on a couch etc, I'd rather have the arm angle adjustments turned off... The arm is contorted into the leg"). Found by the body itself, as the seat effects are: seated (the thighs out of line with the torso), or the torso laid back (a bed, a couch's back). Every seat counts, not only the game's bench scenarios. Arms Out, the arms off the hips, Arms Into the Belly's elbow and the gestures stop there; they come back over half a second once she is up. The played character only. The log: "arms: sitting or lying: ..." / "arms: up again: ...".
- 🔵 Arms Against the Chest, the rest of the arm collision study (steps 3 and 4):
  - Each breast is an ellipsoid from Breast Upper, Front and Bottom instead of one ball: further ahead with Upper and Front Size, lower and wider with Bottom Size, higher or lower with the heights. With those rows at 0 it is the ball as before.
  - The arm the chest is pushed off is the one of this frame: when the gun comes up (or she sits), our last frame's move of the arm no longer counts. Before, the chest felt the arm where our pose had it a frame before.

## 0.73.77 (built 2026-12-28)
- 🔵 The phone and looking at a thing in the hands leave the arms alone (the user: "the mod's arm movement changes apply to both cases, thus sometimes completely moving away from the screen"). Both go to a first-person view with the hand in front of it. As with the gun up (0.73.59): the arms, the back and the hips the game's alone while she uses the phone or the camera is within 0.45 m of her eyes, and ours back over 0.6 s from half a second after. The log: "hands: the phone: ..." / "hands: a first-person view (the camera at her eyes): ..." / "hands: the view is back".

## 0.73.76 (built 2026-12-28)
- 🔵 Fixed: Room in Clothes' rows for a dress or top worn under a gun strap, a bag or a belt (the user: "The chest sliders for the dress I am wearing do not work at all"). The strap owned the top layer (the log: "top gunstrapswoven_fr1_000 with dresssun_fr1_005"), so the layer's values were the strap's (none: the general ones), and the dress's chest bones took those. Since 0.73.47 Top or Dress passes the strap by and shows the dress, so the dress's own values were set and never reached them: what broke it. Now the real garment owns the layer under a strap too, as under a necklace (0.73.29).
Found by comparing: the Room in Clothes bone code and its helpers are the same as in 0.73.29. The user: the sun dress was affected by the sliders days ago.
Also a measurement. The chest sliders on the sun dress (dresssun_fr1_005). Its model (vicerpf): the bodice hangs 64 % on its own GM_U01_C_Spine4_LF and _RF, whose vertices lie at the breast (x 0.11, y -0.11, z 0.27), where the chest rows reach; the skin's bones carry 1.4 %. The 0.73.75 log: Chest Fat at 200 % moved the dress's vertices on the skin's bones by up to 57 mm and Room in Clothes moved 4 of its bones. And the close-up model (+hi, 5581 vertices) is not among the 3 levels found (997, 2444, 3939).
- The log: "room: the chest bones of what she wears (rest place; moved): ...", each top's spine3/4/5 bones, where they are at rest and how far the rows move them.

## 0.73.75 (built 2026-12-28)
- 🔵 Limp Now and Hurt Look Now are on Tools > Mishaps and Tired Feet, after Stumble Now (they had fallen to the end of Mood).
- 🔵 Mirror Check at Home needs a real mirror (the user: "Needs in-game interaction with mirror objects"): standing still at home facing one of the game's mirrors (a look straight ahead, about 115 mirror models from the game's file list), or right after the game's own safehouse mirror interaction (then in words only, the game moved the hands). Before, anywhere at home. The log: "mirror: in front of a mirror (model ...)", "mirror: in front of something not on the mirror list (model ...)", "mirror: the game's mirror interaction ended at a mirror".
- 🔵 Fitness App Details: more lines (the user: "Needs more information"): the next stage and how far, this week's change, waist, last night's sleep and Out of Shape, with weight, how full, conditioning, mood and today's calories as before. Its text has room for them (it had 320 characters; too much showed nothing).

## 0.73.74 (built 2026-12-28)
The arm collisions from ModDev\arm-collision\STUDY.md, steps 1-2 and part of 3.
- 🔵 Arms Into the Belly (Body in Motion > What Touches What, 100 %): the upper arm and the forearm each sink into the belly and the waist, front and sides, aiming too (the user: "the arm would squish into the geometry instead"). The arm stays where the game has it; only the body gives way. Before, the two were one dent between them, 3.5 cm at most, while an aiming upper arm was 8 cm and more into her side (the 0.73.71 log). Now as deep as each part is in, up to 3.5 cm at the first stages and 11 cm at Max. Above 0 it takes over the arm's dent from Arms at the Sides; 0 is as before. The log: "press: into the belly: the upper arm ... mm, the forearm ... mm (gun up/down)".
- 🔵 Arms Against the Chest: a breast gives 4.5 cm back towards the ribs (was 2.8), so a forearm across the chest flattens it rather than passing through.

## 0.73.73 (built 2026-12-28)
Third batch of the Menu features notes, the rest of it.
- 🔵 Shade Cools shows itself (the user: "I can't be sure if I saw this working"): in the shade at midday the heat tile says "Cooling in the shade", a line says she cools off (once in five minutes at most), and the log counts it.
- 🔵 Heavy Gait and Limp Strength can be tried (the user: "Needs testing... didn't finish this part"): Mood > Try It > Limp Now (six seconds of the hard landing's limp, no fall, no health lost) and Hurt Look Now (fifteen seconds of the hurt walk, at least half of it).
- 🔵 For more Panting and Effort sounds (the user: "look further into the game's audio files for more sounds to choose"): the log now records which of the game's voice lines play for her and what she was doing (out of breath, after a climb, sprinting, in a fight...). Read only. The lines have no known names; once one is heard often enough in one state, it can be tried as a sound of ours.

## 0.73.72 (built 2026-12-28)
- 🔵 Double Chin Looking Down on every level of detail of her head, not the nearest alone: the 0.73.71 log had the chin at 242 % and the user still saw nothing; the game may draw her head from a further level at the camera's distance. The log line says which level.

## 0.73.71 (built 2026-12-28)
- 🔴 Double Chin Strength did nothing you could see (the user: "I've tested it at both max and minimum, and there is no difference"). Looking down only counted from 12 deg of head tilt and was all there at 38; a head as it bends in play gave the chin 5-19 % of its shape, and the slider only doubled that. Now from 4 deg, all of it at 23, and 100 % is the whole chin shape when she looks right down (at least 60 % of it from the first stages).

## 0.73.70 (built 2026-12-28)
- 🔵 The walking-snap measurement, corrected: 0.73.69 measured our part of a bone on the bone itself, so an offset we put on its parent (the wrist rolls, the lean) counted the game's own swing as ours. Both ways are now measured and the smaller taken. The arms line also counts the hand's frames and how many came from a frame copy, and says whether Hair Follows Lean (the copies) is on. 0.73.69's walk: up to 60 deg, mostly the hand, wrist rolls and forearm, nearly all in copy frames; whether copy frames are simply most frames is what this tells.

## 0.73.69 (built 2026-12-28)
- 🔵 For the snaps the user saw while she walks ("small snaps in the animations, especially in her torso and arms"): the log now measures our own part of each arm bone and each spine bone from one frame to the next, in the bone's own space, so the animation's swing isn't counted. "arms: our part jumped..." names the bones, how far, and how many came from a frame copy, with her speed, gesture and carriage; the torso line adds "our part alone" per spine bone. In 0.73.68's log our lean never stepped more than 0.74 deg a frame and the frame copies were taken steadily; the game ran at 18-21 frames a second.
- 🔵 Gaze: a glance down at herself every 40-90 s (sooner when full, in tight clothes or sore), about 2.5 s. Before, it only answered a low mood or a stranger, and it never acted in a day of play.
- 🔵 Mood Shows is plainer: slumped 0.13 (was 0.075) when low, more upright 0.07 (was 0.035) when high; pace down 9 % (was 5) when low, up 5 % (was 3) when high.

## 0.73.68 (built 2026-12-28)
Second batch of the Menu features notes.
- 🔵 The Fitness app's lines in the game's own phone card (the user: "the game sends the fitness app notification with our own information inside of it"): a new tier, the day's report and a new stage come as a card from "Fitness", through ViceHook's hudTextCard. That needs ViceHook 0.33.0 (Kerosene 0.15.0); with 0.29.2 they stay notices at the side, and the log says which. On the Screen > Fitness as Phone Cards (on).
- 🔴 Belly Folds never showed (the user: "I couldn't see any difference"): the crease was 2.6 cm wide and the rolls about 4 cm, but the belly's skin bones are 8-12 cm apart, so no bone sat in the crease and the rest cancelled. Each is now about as wide as the bones are apart, and deeper (5 cm at full, was 3).
- 🔵 Tired of Standing is plainer: she sinks forward further (0.13, was 0.075) and shifts from leg to leg wider (0.20, was 0.14), no longer held down by a low Waddle.
- 🔵 Getting Up is plainer: a deeper lean (0.14, was 0.08), up to 40 % slower first steps (was 28), over 2.2 s (was 1.6), and after a second seated (was 1.5 s).

## 0.73.67 (built 2026-12-28)
First batch of the Menu features notes.
- 🔴 Free Look in Scenes took over at a load (the user's screenshot, 2026-12-28 10:42): the load's fade began a "scene", our camera came up in it, and as ours is not the game's camera the scene never ended: over 2 minutes in which the mod held its pose changes back (her arm through her body). Now it never comes in a fade, a character switch or a scene that began with one, and only after the scene's own camera has shown for a second.
- 🔵 Body in Motion > Double Chin Strength (new, 200 %): how far looking down pushes the chin up; 100 % was the old, subtle amount.
- 🔵 On the Screen > Weight in Pounds (new, off): the icons, readings, notices, the journal and the mirror check in pounds. Files and the log stay in kilograms; sizes stay in centimetres.
- 🔵 Seats, Cars and Gaps > Used to Each Car (new, on): off, every ride in a small car is as hard as the first. Tight Seats is slower: in by up to 60 % (was 45), out by up to 75 % (was 60) and 85 % while heaves are still to come; up to 5 heaves (was 4).

## 0.73.66 (built 2026-12-28)
Groundwork for 1.0.
- 🔵 Tools > Detailed Log (on): what each feature did and found. Off: only the start and what failed (13 such lines, and the unload).
- 🔵 The mod's log lines show the Windows user's folder as %USERPROFILE% (its long and its short C:\Users\ABCDEF~1 form), so a log can be shared.
- 🔵 docs/GUIDE.md and README brought up to date: Belly as a Shelf gone; Free Look, Detailed Log, tall walls, leaning, the vehicle dip, aiming, Belly Type, photo mode; sharing a log; tested with Kerosene 0.14.5 and larp 1.4.0.

## 0.73.65 (built 2026-12-28)
- 🔴 Clothes with no part of their own (the romper) found the same way every time: by the models of her own worn pieces, in all of the game's look lists, and kept once found. 0.73.60 picked one look list as hers: when the game's lists were empty (paused, after a restart) the romper fell out of Room in Clothes, and once it picked another woman's list.

## 0.73.64 (built 2026-12-28)
- 🔵 Free Look in Scenes: L2 zooms in, R2 zooms out (0.6 to 5 m, as far as the trigger is pressed). While our camera shows, the two do nothing else in the game.
- 🔴 Free Look in Scenes stayed on after the scene (the user): a scene is told mostly by the game's camera not showing, and ours kept that true. Now the move stick, or her walking off, gives the game's camera back at once.
- 🔵 Free Look in Scenes starts at least 2 m from her (the shower's camera, 1.2 m, had the card 100 % busy with her hair and skin over the whole screen; the mod's own work stayed at 5-10 ms a tick).

## 0.73.63 (built 2026-12-28)
The refinements from the menu review.
- 🔵 Sore Feet and Back balanced: it shows from 30 % (was 15 %), at most 12 % slower (was 28 %), and a short catch at each step instead of up to a third of the step stopped dead.
- 🔵 Stamina and Breath never make a task impossible: no sprint while getting breath back, but not in a fight or while wanted; time underwater at least 60 % of the game's (was 10 %).
- 🔴 Climbing and Falls: dropping off the far side of a fence or a wall she just climbed is 1.5 m safer, and no limp below 3.5 m (a 2 m fence held her to a walk: "stuck walking").
- 🔴 Tall Walls Out of Reach never worked: the game says "vaulting" through wall climbs too, and only other climbs were measured. Now every climb is measured by height. A second go at the same wall within 30 s gets up (it costs breath), and never in a fight or while wanted. The log says how high each climb went.
- 🔵 Belly Against Things presses much more: from 6 cm before it touches (was 3), 1.8 times what is in the way (was 1.35), up to 17 cm (was 13); wider to the sides. At counters and with Belly Reaches Walls too.
- 🔵 Falls with Gravity: bent over, the belly hangs towards the ground (ahead and down, not only straight ahead), the lower front the most, and it swings on longer.
- 🔵 Belly on the Lap: it rests on the thighs and drapes over them, far less pushed ahead, wider.
- 🔵 Soft Touch and Arms at the Sides: a wider dent with a raised ring round the hand, to match how far apart the belly's skin bones are; more drag and rebound. The body is moved by bones only, so the skin can't close round a hand vertex by vertex.
- 🔵 Arms Against the Chest keeps up: the breast moves out of an arm's way at up to 4 m/s (was 0.8), 1 cm sooner, up to 8 cm.
- 🔵 Lean When Idle: a wall a little out of upright, uneven by up to 10 cm, or with a door frame beside her counts; the log says why when there is no lean.
- 🔵 Still in Photo Mode: the body's clock stops after 0.12 s without an update (was 0.25), so the body moves less past the hair, which stops at once.
- 🔵 Free Look in Scenes: our own camera now, made where the scene's camera is, circling her with the look controls and kept off walls; let go when the scene ends, when switched off, or on Insert.

## 0.73.62 (built 2026-12-28)
- ❌ **Belly as a Shelf is removed** (the user's pick of three: "Remove it"; their sheet note: "more of a hassle than anything interesting"). Its rows Belly as a Shelf, On the Belly, Shelf: Least Lean Back and Show Lean Angle and the Try It action Something on the Belly are gone; nothing comes to stand on the belly any more. A thing an earlier copy left on the belly is still cleared away at the start and on Insert.
- 🔵 **Out of Shape moves as things happen** (the user picked "Activity as it happens" and "Rest and healthy food"; their note: "More situations covered to manage this stat"). It changed only when a game day ended. Now:
  - Activity comes off at the time: 0.9 a minute of sprinting or climbing, half that running, about 0.3 a minute on a bike, 0.7 swimming, and walking about a tenth (0.085 a metre). Up to 10 a day, less and less as the day's share fills.
  - A good night (60 or more of 100) takes up to 3 off at waking.
  - Fresh things and water take 0.6 off each, 3 a day at most. Fried, sweet or fizzy things put 0.4 on each, but only past the third of the day, 2 a day at most.
  - The size and eating more than was used still count when the day ends.
  - Mood > Out of Shape shows today's parts so far (activity, sleep, food) and the last day's. Log lines: "mood: …'s good night: out of shape … off", "mood: <food>, out of shape …", and the day's end with both parts.
- 🔵 **Health: hits the padding takes are felt** (the user's pick: "A felt reaction to hits"; their note: "make it more tactile, the player should know about this"). When Health (Stronger) takes part of a hit back, the belly and chest shake with it (how much: Laughs and Coughs), with a grunt if an Effort Sound is picked and a short rumble (Controller Rumble). At most once in 1.2 s. With the gun up, only the belly shakes, nothing on the shoulders (nothing of ours on the arms, back, head or hips while aiming). Log line: "health: the padding took N of the hit back: felt".
- Checked outside the game: the menu harness gives the same as 0.73.61 apart from the version and the five shelf rows. Built with no warnings.

## 0.73.61 (built 2026-12-28)
- 🔴 **Vehicle Dip no longer fires at the trunk or the hood.** The user: "make it so the car does not dip when we open the trunk or the hood". The enter button opens them too, and there the press was the only sign the mod had (the log: "told by 32", 0.2 m to the side, 3.8 m back along the car); the game itself never said she was getting in. The press alone counted as getting in, so the car dipped. Now, with the press as the only sign, it counts only at a door (at least 0.6 m to the side and within 2 m of the middle along the car). Real entries, where the game says so as well ("told by 55", 1.1 to 1.8 m to the side), are as before. The Squeeze Through Doors look at the vehicle follows the same rule. Log line: "effects: at the vehicle's end (...), only the button: the trunk or the hood, no dip".
- Checked outside the game: the menu harness gives the same as 0.73.60 apart from the version. Built with no warnings.

## 0.73.60 (built 2026-12-27)
- 🔴 Room in Clothes now finds clothes that hang on the body's own bones alone. The user: "The overall was not detected in the room in clothes page." Her one-piece was the compression romper `fullbodyromper_fr1_003_compression_ws00`, worn under the zip hoodie.
  - Its model carries no garment bones at all: 91 of her body's bones (read from the game's file with vicerpf). So the game gives it no part on her skeleton (read in the running game: its drawable has none).
  - The mod found every garment through the skeleton's parts, so it never saw the romper. Room in Clothes' For said "nothing known is worn there", Tight Clothes never moved it, and Keep Its Skin Mask couldn't name it. The mod also had no rule at all for the game's "fullbody" category (rompers, overalls, boiler suits, bodysuits).
  - Now, when her clothes are read, the mod also reads what the game draws on her: each character's look list, kept in the game (1.0.2.1: 128 of them). Hers is the one holding her skeleton's own models; when nothing she wears has a part, the one holding the most of her worn pieces' models. Every clothing model in it with no part of its own counts like any other garment.
  - A one-piece fills the top (Top or Dress, when the top is a jacket or nothing) and the bottoms, as a dress does. Tight Clothes moves its vertices by the Room in Clothes rows. Keep Its Skin Mask can keep its mask.
  - Log: "clothes: drawn with no part of their own: …".
- Undo: put 0.73.59 back. No saved value changes.

## 0.73.59 (built 2026-12-27)
- 🔴 Aiming is the game's alone. The user: sometimes she aimed, something turned her arms the wrong way, and the shot didn't go ("almost died several times"). While the gun is up, the mod changed her spine, arms and hips on top of the game's aim, and nothing checked for aiming:
  - The back's lean (limp, waddle, rocking, posture, breath): up to 24° to the side and 29° forward. The gun turns with the spine.
  - The turn in doorways and narrow gaps: the torso and hips turned sideways. It was meant to stay out of chases, but see "wanted" below.
  - Arms Out, the hip's push on the arm and the wide side's push. Since 0.27.3 these were kept off by guessing from the arm's angle (that guess once pointed the gun at the ground), not by knowing she aims.
  - The head's turn, the hips' turn and roll, the carried arm and the gestures.
  - Now every frame the mod reads whether the gun is up: aiming with a weapon (free or locked on; the unarmed focus, L3+R3, does not count), shooting, reloading, aiming from cover, or a drive-by. While it is, all of the above is left out of her arms, back, head and hips at once, and in the clothes' copies too. It comes back over 0.6 s, from half a second after the gun goes down. Log: "gun: up …" and "gun: down …".
- 🔴 "Wanted" never held anywhere in the mod. GET_PLAYER_WANTED_LEVEL takes the player's index; the mod gave it her ped, which names nobody, so it always read 0 (Kerosene's notes and its own code say the same). Every "not while wanted" now works: gestures, the doorway turn, the shelf, people's remarks, tips, and the rules below. Log: "wanted: N stars by the player's index; M by her ped".
- 🔴 Fights are seen all the time. The check (the gun up, a punch, a shot, anyone near in combat with her) ran only while she was catching her breath, so every "not in a fight" missed most fights. Now it runs every 0.4 s and lasts 8 s. Log: "fight: begins …".
- 🔵 Never stuck: being out of breath, the limp after a hard landing or heat strain holds her to a walk. In a fight or while wanted that is now a run instead (still no sprint), and no walk-hold lasts more than 6 s in one go. A mission can't be detected: this build of the game has no GET_MISSION_FLAG, so the 6 s limit is what covers missions. Log: "never stuck: a run, not a walk (…)".
- 🔵 Sore feet build half as fast, from everything that builds them (the user: "Sore builds 1x slower"): about 1.3 km of jogging at Max instead of 640 m. A seat now takes them below the point where they show in her walk in about 4 minutes (before, it left a third of the day's worst); sleep still clears it all.
- 🔵 Constant Hurt Look follows how she is: it shows only while she is sore, out of breath or getting too hot (all of it while winded or in a heat strain), and goes when she is fine again. Never in a fight or while wanted. Before, it was on all the time from High 1. The row keeps its name and value.
- 🔵 Gestures and Arm Carriage are Lucia's only (neither checked who was played). The menu's gesture buttons say so while Jason is played; the mirror check's gesture is skipped for him.
- 🔵 Gestures follow her state: a pat after a meal or when full, the top tugged down in tight clothes, a stretch with the hands to the back when sore or tired of standing, and a hand on the belly the rest of the time. Without its reason, each one is rare.
- 🔴 Stairs: the hands no longer stay on her thighs after the stairs. When she was sore, the hand on the back came next and wasn't allowed to replace the thighs pose, so the hands stayed there for up to 12 s, standing still too.
- Undo: put 0.73.58 back. No saved value changes.

## 0.73.58 (built 2026-12-27)
- 🔴 The same food in the second hand counts again. Seen with two apples in hand on 2026-12-27: 8 bites and 10 of the game's points each time, but only one apple counted. With one in each hand the game shows a single item, so the mod tells them apart by the points one whole item brings. Three faults broke that:
  - The game keeps one food under several ids (the apple under three, the candy bar under four). Only one apple id knew its 5 points, and this apple came under another one. Now an id that has not learned its points takes those of the same food under another id.
  - The learning step read how many were held after the next helping had already reset it. So two apples eaten together were learned as one apple of 10 points. It now keeps the most held over the run's own bites.
  - Nothing learned was ever saved: food-points.ini was written by a narrow path, which fails in a folder with an accent in its name. It now uses the wide path, like every other file of the mod.
- Undo: put 0.73.57 back. Nothing else changes, and nothing in the data folder needs to be removed.

## 0.73.57 (built 2026-12-27)
- 🔴 **Crouching: the mod no longer stands her up.** The user: "Investigate the character getting out of the crouched stance on its own. I want no workarounds". What started it, and the fix:
  - **The cause.** The game keeps the stance in the motion component (ECS type 0x2C): +0x14 is the stance she is in, +0x18 the one asked for (0 standing, 1 crouched; watched live, read only). SET_PED_USING_ACTION_MODE (the combat stance) asks for stance 0, standing, every time it is called, on or off (game+4BDFF80 → 9C4A90 → A00F00). CLEAR_PED_TASKS and CLEAR_PED_TASKS_IMMEDIATELY ask for it too. The log shows the game also drops a crouch while a script holds the combat stance on her.
  - **When it started: 0.69.1 (2026-12-22).** A press of the run key with a gun out switched the combat stance on, so she could run. Running had really been lost to the top-speed mark, found two days later (0.71.11), and the stance never made her run: in 0.73.55's log every press with a gun out and our stance on still walked, and one without it ran. The run key is L3, and focus is L3+R3. So in a fight with the gun out, every focus press switched the stance on and stood her up.
  - **Why the guards never held.** 0.71.10, 0.73.25 and 0.73.53 kept the helpers away from a crouch, but they went by a guess from bent thighs and two rays down. The guess missed real crouches ("crouch 0" while crouched) and took a run for one ("low" at 5.5 m/s). 0.73.25 even kept the stance on while the guess said she was low.
  - **Removed, with nothing in their place:** the run key's combat stance (0.69.1); the pace lifted at a run press (0.71.5; 20 of its 40 lifts in 0.73.55's log still walked); "asked to run, still walking", which put the hurt walk, the sway and the top speed back (0.71.5); the deferral of a press made while low, the crouch watch and the config-flag scan (0.73.53); the thigh-and-ray crouch guess (0.50.1-0.50.5); and the leftovers of flag 535 (0.73.5). The heavy gait still gives way to a run press: it is the game's hurt walk, which doesn't run, and it never touches the stance.
  - **The crouch is now the game's own:** `cfit::stanceOf` reads +0x14 and +0x18 by the same path as the top-speed reader. Stance 1, stance 2 (the game's set-stance native treats the two alike) and the cover natives count as crouched. Loud Sneaking, Tight Fit Holds Back, the seams, the capsule, the desk, gestures, the belly shelf, sticky seats and Tired of Standing all use it.
  - **While she is crouched (or a crouch is asked for), nothing of ours can stand her up:** no rest, lean or ground scenario starts, she is not turned to a wall, and her tasks are never cleared. Every such call goes through crouch.inc, which refuses it. The one combat-stance call left takes off a stance an older copy wrote in left_on.ini, and it waits until she stands.
  - **The log** says "stance: crouched / up again", with the game's numbers, the pad, the gun, aiming, the game's combat stance and what of ours is on. If she still stands up, that line shows whether anything of ours was on. The mod now makes no stance call during play.
  - Sitting on bare ground used to count as a crouch by the guess; now it counts as sitting, so the belly shelf and sticky seats can act there.
  - Undo to 0.73.56 is safe: nothing new is saved. left_on.ini no longer writes gait= or stance=, and the older version reads a missing key as off.

## 0.73.56 (built 2026-12-27)
- 🔴 **Hiccups no longer start over when the mod lets go and takes her back.** The user: "If the mod is disabled during the food coma, the hiccups keep going on forever." The mark that says she has had her hiccups for this meal was kept with the mod's movement state, which starts over each time the mod lets go of her (Enabled, the profile, a scene, a character switch). The stomach was still full, so the 75 seconds of hiccups began again every time. The mark is now kept apart for each character, and it is cleared only once the stomach goes below 85 % full, as before.
- 🔴 **The food coma's drunk sway is always taken off.**
  - Insert during a food coma left the game's own drunk state on, with nothing to take it off later. Now ViceHook's unload handler takes it off while the game still runs the mod's calls. left_on.ini also records it, so the next start takes it off if that failed. A switch off and on in Kerosene looks for it again too (that check ran once per copy before).
  - Letting go sets the level back to sober first, then lets go. The log says what the game still reports afterwards ("drunk sway let go (the game now says ...)"). If the game's own hiccups still come after that, those lines will show it.
- **Removed: Clothes > Jackets Hide What Is Under.** The user: "This is already handled by the newer function for masking or unmasking for each garment. It should be removed." It stays off (the jacket's hidden shell as the game has it), which is how it was set in play.
- **Removed: the Breath Bar** and its Across, Down and Width rows. The user: "The breath is already created and linked to the game's own stamina. Breath bar is no longer needed." The Breath status icon now always shows; before, it was left out while the bar was on. It was off in play.

## 0.73.55 (built 2026-12-27)
- 🔵 **Playthroughs: a new game starts the mod from zero, and each save keeps its own.** The user: "So campaign 1 has 2 saves, the mod has its own data following each save, so a new campaign 2 will start from 0".
  - **Each save carries a playthrough number** (saves.ini, `<slot>.playthrough`). The saves from before are playthrough 1. Loading a save makes its number the one played; saving carries it. Tools > Playthrough shows it, and the main page's Save row shows the slot and the playthrough.
  - **What was shared now goes with each save too:** the perks, the weight each outfit was first worn at, the outfits that lost a button or a seam, the rides and how often each food was had. They are written to `progress\slot<N>.ini` when the game saves there and read back when it loads from there, so loading an older save puts them back as they were then. The body, day, stomach and mood went with each save already.
  - **Restaurant visits** were kept by the slot loaded; a save into another slot now takes them along.
  - **The journal and the measurements** carry the playthrough on each line (a new last column; old lines are playthrough 1) and show only the one played.
  - **Tools > Start a New Playthrough** (press twice within 10 seconds): both at the game's own level with no stages added, each at that stage's weight, day 1, an empty stomach, a fresh mood, no perks, visits, outfits, rides or foods. Settings and clothing adjustments stay. Nothing is deleted: what the playthrough left had is kept in `progress\playthrough<N>.ini`, and loading any of its saves brings it back.
  - **A new game is noticed but never acted on alone.** The game reads no save for a new game, so the mod would go on with what it had. When the played character changes after a loading screen with no save loaded, or the game's first character comes with no save loaded, a notice asks, and Tools > Playthrough says so. It never starts over by itself: a wrong guess would zero her, and the next autosave would keep it. The log says what was seen (how long the frames stood, the fade-in, a character switch), to tell how a new game looks in this build.
  - Over Insert the slot played is kept (it loads no save), in the same run of the game only.
  - Undo to 0.73.54 is safe: the older version skips the new keys, and its journal and measurements read the lines as before.
  - A new game's first autosave goes into the game's autosave slot (15) as the game does it; slot 14 is the newest manual save.

## 0.73.54 (built 2026-12-26)
- 🔴 **A save made in the pause menu is kept at once.** The user: "How did lucia go from 107 to 85 so quickly?" She hadn't lost anything: the day-24 game was saved into slot 14 at 21:25:36 and the game was closed five seconds later. The pause menu stops the mod's frames, and a save was only taken in on the next frame, so a save made from the menu right before quitting was never kept. Loaded again, slot 14 had only what the mod wrote when the slot was first used, ten days before: Lucia four stages lower, no weight (so the stage's own 85 kg), and the mod's day count back at 1. Now while the game sits in the pause menu, a save is kept as it is written: the stages, the weight and the day, and the mood's part, as the last frame left them, which is what the game saved. Only the mod's own files are written there; the frames wait for it and it waits for no frame. The log says "save slot N written in the pause menu: stages kept with it at once" once the game goes on.

## 0.73.53 (built 2026-12-26)
- 🔴 **Crouching: the run key is left alone while she is low.** The user: "While crouching, if I press L3 or L3+R3 for the focus, the character stands up. Usually when in combat." Focus is L3 and R3 together, so to the mod it was a run press too. The game never says she is crouched in this build, and the mod's guess (thighs bent past a quarter, bare ground under her) misses a crouch over a floor with something below it, takes it for a seat, and can lag. When it missed, an L3 press acted at once: the combat stance with a gun out (known to stand her up), the pace lift, the heavy gait giving way, and 1.5 s on, "asked to run, still walking" put back the hurt walk, the drunk sway and the top speed (tonight's log has that twice while she was crouched). Now a press made while she is low (crouched, or seated) waits until she has been up for 0.3 s, and is dropped after 2 s: none of that happens while she is down, and once the game stands her up to run, the helpers still help her run.
- 🔵 **A crouch watch, for the log only.** After a run press while she is low, the log says whether and when she rose, and what of ours was done to her in the 1.5 s before (combat stance, top speed, hurt walk, sway, tasks cleared, scenarios, footing flags, pace), so the next time she stands up the cause shows. Every crouch the pose shows begins and ends with the pad's buttons, and the game's ped config flags that changed with it (read only, a few a frame), to find a real crouch signal. If she still stands up with nothing of ours in that list, it is the game's own (its crouch-to-sprint).
- Checked by reading the game file (read only): `GET_PED_CROUCH_MOVEMENT` (0x294D59B6750719B8) takes a vehicle and a ped and gives a seat, not a crouch; `_IS_PED_COWERING` and `_0xD694CD2B5ED980B4` always give 0; `GET_PED_CONFIG_FLAG` reads flags 0 to 1115 and gives 0 past that. Kerosene has no pad combo on L3+R3 and its Sprint Indoors is off.

## 0.73.52 (built 2026-12-26)
- 🔵 **Furniture Complains, reworked: the seat answers what they do.** The user: furniture "does not really seem that interesting. Give me a suggestion to change or improve it, otherwise I'd rather remove this", then "Rework it".
  - **Sitting down:** one creak as they drop onto the seat, more likely the heavier they are, with a small jolt. It was a creak from 30 % of the way to Max with no slider of its own; now it is Furniture Complains'.
  - **Getting up:** a loose chair or stool is pushed back a little and scrapes over the floor; one fixed to the floor stays put and creaks instead (a bench creaks, it is too heavy to push). The scrape is heard only if the chair really moved (the log says how far).
  - **No more creaks on a timer** while they sit (every 14 to 40 seconds before).
  - **A seat about to give way warns first:** it groans and creaks for about five seconds, with a line on the screen ("the chair groans: get up before it gives way"). Up in time, it holds ("up in time: the chair holds") and no seat breaks for two minutes. It gives way 9 to 18 s after they sit (was 5 to 14, with 3 s of creaks). Tools > The Chair Gives Way: 3.5 s, the groan first.
  - Still on the two sliders (Furniture Complains, Seats That Break), and at home seats stay silent and never break.
- 🔵 **Two new body sounds, made by the mod:** a groan (wood under a load, deep and slow) and a scrape (chair legs over a floor). Recordings take their place as for the others: `recorded\groan1.wav` to `groan9.wav`, `recorded\scrape1.wav` to `scrape9.wav` (44100 Hz, mono, 16-bit). Tools > Hear the Sounds plays them in turn with the rest.
- 🔵 **Mood page: Out of Shape and Out of Shape Now back at the top**, under Mood. Renamed from Long Run in 0.73.50, the menu's layout no longer knew them and they had fallen to the end, under Strangers.
- 🔴 **The day's weight change is measured in this save.** The user: "Jason ingested no calories, yet he gained 4kg. That makes no sense." He didn't gain it: save slot 14 was loaded (day 1, with no weights of the mod's, so each took the weight of their stage), and the day's report took the change from the journal's last line for each of them, from the other save (Jason 88.8 there, 93.5 here: "+4.7"; Lucia 107.0 there, 85.1 here: "-21.9"). The scale's mood effect came from the same numbers (Jason -4.7, Lucia +8). Now each keeps the weight the day began with, or the one the save loaded with, and the change is from that (saved in lifestyle.ini as `kg_start`).
- **GUIDE.md rebuilt from the menu as it is:** it still pointed at the pages before 0.63.4 (Mood and People, Effects > Debuffs, an in-game guide page that is gone).

## 0.73.51 (installed 2026-12-26)
- 🔵 **City > Heaviest goes to 200 %.** The user: "Expand the npc maximum slider up to 200". Up to 100 nothing changes: the heaviest of the city's people stop at the body at Max. Past 100 they may go past it, as far as Heaviest / 100 of the way (200: twice as far from their own body as the body at Max is), and the game's body controls stop at 3.0 (kCtlMax). Their body physics still goes by weight up to the body at Max and no further. Muscle stays their own, as before.

## 0.73.50 (built and installed 2026-12-26)
- ✅ In play: the game's calorie count kept between 40 and 60 (a pizza slice took it 50 -> 65 and it went back to 50; the game's day end left it at 0 and it went back to 50). A short day with nothing eaten took 0.1 kg off. (Calories and Weight had been switched off in the menu for a while: then the weight moodlet shows the stage alone, no kg.)
- 🔵 **Weight comes off: a meal no longer counts as a gain on a day she is short.** The user: "It seems I'm always gaining weight, and never losing it. Even in days that I burn a lot of calories." Two faults:
  - **The minute instead of the day.** As a meal is digested its calories come in faster than she uses them, so each of those minutes was over and went on at the gain rate (300 kcal a kilogram), though the day as a whole was short; the shortfall came off at the loss rate (1000 kcal a kilogram, 2000 at her Loss Speed of 50 %). From the log: two energy drinks, 338 kcal, on a day she used 3739, were +0.75 kg in the next four game hours. Now what was short (up to a day's use at rest) is paid back first, at the rate it came off, and only what is left over gains; the other way round, effort first takes off what a meal just put on, at the rate it went on. Tested outside the game on this code: eating what she uses, three meals a day for five days, was +11.6 kg, now -0.05; 870 kcal short a day for five days was +1.2 kg, now -4.3 (-4.35 by the rates); 930 kcal over a day for five days +20.0, now +13.6; that day of energy drinks -0.66 before, now -1.02; Hold This Size still changes nothing.
  - **A save's stomach came back as far too many calories.** A save slot kept how full the stomach was but not the calories in it, and on loading the room was taken as calories. Her save loaded at 09:13 with the stomach at 123 % of full, about 3200 of room, which came in as 3200 kcal: 101.7 to 108.4 kg over the next game hours on 142 kcal eaten (the journal's day 20, +5.6 kg). Room is the calories times how much the food fills (meat and bread twice) times Fullness per Bite. Now each slot keeps its calories; a slot from before gets as much as food of no known kind brings for that room (at Fullness per Bite 120 %, 1 kcal for 1.44 of room). Slot 15 was saved with an empty stomach, so it loads the same either way.
  - Not changed, and part of why: Gain Speed is 100 % and Loss Speed 50 % (300 kcal over is 1 kg, 2000 short is 1 kg), and while she runs on empty (Crash Diet, a day or more with almost no food) weight comes off 40 % slower and goes on 50 % faster. Both are settings.
- 🔵 **The game's own calorie count is kept lower: 40 to 60 of its 100, back to 50** (was 60 to 90, back to 75; Weight and Calories > Game's Own Weight Off). The user: "it sends notifications of weight gain everytime I eat something"; reduce it "for something in the middle that will not call the weight loss or weight gain notifications". From the log: a meal took the game's count from 75 up to 95, five at a bite, before the mod put it back, close to the game's 100 (an excess). Now it goes back to 50 once past 60, so a meal gets to about 65 at most; below 40 (the game's day ends with 100 taken off, and activity takes some) it goes back to 50 too. Every meal is still read from it as before. Not seen in game yet: where the game's own notices start isn't known exactly.
- 🔵 **Strain is now Out of Shape** (the heart moodlet; the user: "This strain moodlet is not very informative. This needs more identification within the mod. There is also another strain moodlet about the clothes"; the name is the user's pick). The moodlet reads "A bit out of shape" from 40, "Out of shape" from 70, "Badly out of shape" from 90 (was "A bit sluggish", "Sluggish lately", "Worn right out"), so it no longer shares a word with Seams straining. On Mood and People: **Out of Shape** (was Long Run) gives the number and what the last game day did to it, "54 of 100, a bit out of shape. Last day +4: size +4, ate more than used +0, 1 active minutes -1", with what adds to it in its help (a day past the game's Max 1 to 5, eating more than burned up to 3; activity takes up to 9 off, 0.9 an active minute: sprinting and climbing count whole, swimming 0.8, running half, cycling 0.4, walking not; a day at or below the game's Max takes 5 off). **Out of Shape Now** (new) says what it does now: how much sooner the breath runs out, the out-of-puff spells (or from where they start), the mood and the night's sleep. The notice, the legend, Settles Toward, Last Night and Health Over Time's help use the new name; the log's day-over line gives the parts. The sum itself is unchanged; the last day's parts are kept in mood.ini.
- Checked: built with no warnings; the menu harness the same apart from the version and those rows (no saved row changed).

## 0.73.49 (installed 2026-12-26)
- ✅ In play (the log, 2026-12-26): the T-shirt's cull model under the denim jacket found (709 of 709 vertices on the skin's bones) and moved on all three levels of detail by its own values as they changed.
- 🔵 **The top under a jacket is moved by its own Room in Clothes values, and Top or Dress shows it.** The user, with the denim jacket over the crew-neck T-shirt: the T-shirt's own values did nothing while the jacket was on, and Top or Dress had nothing to show. 0.73.48's note on this was wrong: the T-shirt is on her skeleton. Read in the running game with that outfit on: under a jacket the game doesn't draw the T-shirt's own model but its "cull" one (`tshirtcrewneck_fr1_035_slim_cc_un_short_cull_00`), with two parts on the skeleton on GM_CULL bones (32 and 9 bones). That model hangs mostly on the skin's bones: all 13 of its lowest level's bones, 70 of 92 and 83 of 95 on the other two. Tight clothes took GM_CULL parts only while Clothes > Jackets Hide What Is Under is on (it is off here), and Top or Dress never did. Now tight clothes always takes that model, by the T-shirt's own values (the garment's name, so the same values as without the jacket), and Top or Dress shows it when no other top is on the skeleton. A jacket's own model is never taken for Top or Dress. Nothing else in the fit changes; Jackets Hide What Is Under still decides whether the GM_CULL bones follow the body's shape. Not seen in game yet.
- 🔵 **Keep Its Skin Mask says when Body Under Clothes leaves that half hidden anyway.** The user turned it off for the story jeans and still saw no legs: Body Under Clothes was on Upper Body, which hides the legs under every garment whatever this says. Turning it off now says so: "Body Under Clothes would draw the body under it, but it is set to Upper Body: the legs stay hidden under all clothes" (and the same for the upper body, and for Off).
- Tried first and dropped: reading every model drawn on her from the look's draw table (a group of 0x60 bytes per model, three levels of detail each; found in memory, socks and the rest are there too). Not needed for this, since the cull model is on the skeleton.
- Checked: built with no warnings; the menu harness the same apart from the version.

## 0.73.48 (installed 2026-12-26)
- 🔵 **A breath moves the shirt under a jacket again.** The user: "While a jacket is worn, the breathing affects only the jacket. Any shirt below it is not affected, thus the jacket now keeps moving on its own without the rest of the body". Jacket Edges (a jacket over another top) takes the skin between the breasts back by as far as the tops' middle came out, so the jacket's cloth edges come out with it. It counted the breath (and the breasts' swing and presses) as the tops coming out: each breath in, it took that skin back by as much as the breath brought it out. The T-shirt hangs on that skin, so it stood still, and the jacket's edges came out on their own. Now Jacket Edges leaves out what the breath, the swing and the presses give those bones, and follows only the tops' shape. Tested outside the game on Jacket Edges' own code: a 12 mm breath took the skin back 12 mm before, 0 now; a 20 mm push from the shape still moves it 20 mm.
- 🔵 **Neck accessories are no garments in Room in Clothes.** The user: "Bandanas are detected as a top & dress piece in the room in clothes tab. We need any neck accessory to not be assigned to this page either." The bandana (wrapbandana) took the top over the crop T-shirt. Accessories now also take in everything worn at the neck and the game's other kinds of the sort, read from the game's own name list: bandanas, neck gaiters, balaclavas, ties, bow ties, stethoscopes, sunglasses and glasses (the game calls them shades and specs), masks, goggles, badges, pins, name tags, headphones, hair accessories, body chains and piercings, grills. Like necklaces since 0.73.29: never Top or Dress, never a layer's garment while a real one is worn with it, and they take the real garment's values. Checked against all 388 garment kinds in the game: no top, dress or bottom is caught.
- 🔵 **Duffle straps and belts are no Top or Dress either** (with gun straps and bags since 0.73.47). An accessory or strap worn with nothing else on its layer shows no garment there.
- Found, not changed: a T-shirt under a jacket uses the same set of bones, and only one garment's set sits on the skeleton (the jacket's). So tight clothes only moves the jacket, the T-shirt's own Room in Clothes values don't apply while the jacket is on, and Top or Dress has nothing to show then.

## 0.73.47 (installed 2026-12-26)
- 🔵 **No more loose vertices on jackets and hoodies.** The user, with the denim jacket over the T-shirt: "There are still loose vertices ... Possibly the bone movement you managed to create is moving only the single vertice the bone may be attached to". Close: it was Room in Clothes' vertex moves (0.73.43), not the bones. The jacket's two closest levels of detail hang on its own cloth bones except a few lone vertices on her skin's bones (2-4 % of it: one at the chest pocket, a few down the front edge, under the arm, at the back hem), the game's pins holding the cloth to the body. Every row moved those pins by what the skin's bones there get (Breast Spacing 185 % about 55 mm), while the cloth around them stayed: spikes out of the jacket. Now, in a level that hangs less than 30 % on the skin's bones, each vertex moves only as much as its 10 nearest places hang on the skin's bones too. Lone pins stay where they are; whole parts on the skin's bones still move, their edges fading into the cloth. Measured on the game's models: the denim jacket keeps 5-8 % of those moves (132 of 158 pins on its closest level don't move at all), the story zip hoodie 2 %; the sun dress keeps 89 % (its back and shoulders), the pullover hoodie 81-84 % (its hem band and shoulders). Tight clothes (85 % or more on the skin's bones: the strapless bra, the T-shirt, the sports bottoms) move exactly as before, and every lowest level too. The log line per garment says how many lone ones were left with the cloth.
- 🔵 **Room in Clothes > For: Top or Dress** passes over the jacket (it has For: Jacket since 0.73.38) and gun straps, bags, holsters and the like (the user: "It still detects the jacket ... Also it still detects the gun strap. We don't want to change that one"). It picks the top worn under them; with no other top on it says nothing is known worn there. What the layers do in the fit is unchanged.
- 🔵 **Room in Clothes > Hips and Butt > Waistband Back** (new, -200 to 200 %, per garment like the others, 0 does nothing; the user: "One to push the waistband backwards"). The clothes at the back of the waist go straight back, away from the body, 3 cm at 100 %; it fades out towards the hips' sides and down onto the butt, and the front stays. Trousers move by their own waist bones there; tight bottoms by their own vertices (her sports bottoms, from a copy of the game's buffers: 534 vertices at the back of the waist, up to 30 mm at 100 %; her crop top nothing).
- Also from the bra report on 0.73.45 ("it randomly wrecks the whole shape"): not a bug of the mod. The strapless bra had values of its own from tests on 2026-12-23 (Chest Fat and Breast Size 200 %, Breast Upper and Bottom Height -120 % and -115 %, right breast rows), which moved nothing then; since 0.73.43 they move its vertices, up to 187 mm. "Set All to 0" for it fixed it (the user confirmed). Other garments still have values of 100 % or more from then.
- Checked outside the game: the new fade in C++ on the jacket, dress, both hoodies, bra, T-shirt, sports bottoms and cargo trousers models matches the measurement exactly; both tight test suites on copies of the game's buffers give the same results as 0.73.44 apart from the new row; the menu harness the same apart from the version. Built with no warnings.

## 0.73.46 (installed 2026-12-26)
- 🔵 **Cloth Follows Body works in the wardrobe** (all its sliders: Cloth Follows Body and Belly, Belly Shape in Cloth, Top Shape in Cloth, the rooms). The user, after 0.73.45: Top Shape in Cloth "does seem to work making the cloth follow the body shape, but the slider itself has no effect", and Room in Clothes did not move the jacket's cloth. The log of that test: every slider move was made in the wardrobe (09:14 to 09:40, "quiet: ... a double of the character"). The wardrobe shows a double of her, not the played body; since 0.71.0 the quiet state eased every follow slider to 0 there, and the follow only ever worked on the played body's copies, so the double's cloth never had the mod's changes: Room in Clothes moved the double's solid parts and left its cloth. Now, while a double is there and no scene plays, the follow works on the double (the newest, when two overlap). A change of body eases everything out on the old one first, then moves over (once nothing of it is left in the old body's copies, or after half a second at 0) and binds again; the log says "cloth follows body: now on the wardrobe's double of her". A scene still stops it. Not seen in game yet.
- 🔵 **Jacket Edges Follow Chest moves only out and back, and fades in.** It moved the skin's bones between the breasts and above the belly (bm_cleavage, bm_stomachupper, the chest muscles, the full breast) by the whole push of the tops' middle, the other way, sideways and up as well, and switched on at once where that push's out part passed 0.5 mm. With Left Spacing at 200 % on the T-shirt under the denim jacket the push was nearly all sideways; as the torso turned, its out part crossed 0.5 mm and those bones jumped by up to 12 cm (the log: "a jacket's edges by up to 120 mm", its limit). The user saw a glitch at the lower middle of the sternum each time she turned her torso, a dark speck there, and loose vertices moving. Now only the out part is used, faded in over its first 5 mm. In ordinary use (the tops pushed ahead) it moves as before. Not seen in game yet.

## 0.73.45 (installed 2026-12-26)
- ✅ **Resolved: not a bug of the mod.** It was the strapless bra's own values left from tests (see 0.73.47); reset, the glitch was gone. Kept for the record: **marked as a possible problem by the user (2026-12-26):** "I saw a weird glitch that I could not yet reproduce. It started on this build." Not known what it was. What else the user reported with it: the Top Shape in Cloth slider had no effect, Room in Clothes did not adjust the jacket's cloth, loose vertices moved, and the lower middle of the sternum glitched when she turned her torso (0.73.46 for those). Read from the code: 0.73.45's new part writes only into the played body's cloth copies, and never in the wardrobe, so it could not change what the wardrobe's double showed; the sternum and the loose vertices most likely came from Jacket Edges Follow Chest (0.59, see 0.73.46) with the exaggerated test values. The unreproduced glitch stays open.
- 🔵 **Clothes > Top Shape in Cloth** (new, 0 to 200 %, saved; starts at 0). The user: jackets, hoodies and open hoodies "have small static bones holding cloth simulation around them"; the cloth should follow the bone "instead of being left behind (thus creating that sharp geometry bump)". The zip hoodie hangs on a grid of 69 garment bones of its own (and 32 twins); the game works its simulated cloth out from its own copies of the animation, not from the skeleton the mod changes (found for the robe, 0.73.12; the hoodie hem, 0.73.18-0.73.24). So a Room in Clothes row, or the clothes following her shape, moved such a bone in the skeleton alone: the solid part on it went along and the cloth hung beside it stayed. This writes the same change, the place and the turn (at most 15 cm and 30 degrees; no sizes), of every worn garment's own bone above the waist (the chest, the upper back, the shoulders, the neck, the armpits, the arms) into those copies, as Belly Shape in Cloth does for the belly: the same code in the game's workers, the same checks per copy, put back where a copy goes back into the next frame, taken out when it goes off. Never the waist (Spine0 to Spine2, the belly's), the hips, the butt or the legs, by name, nor anything resting under 10 cm over the pelvis but the arms' (0.73.13 wrote the legs' too and made them jumpy). While it is on, the lower-sternum bones take the whole change (their Lower Sternum room is in it). cloth_follow.txt lists each bone and its change 3 s after a slider moves; the log names the bones it took. The record of what was written into each buffer is 768 places and turns (was 320).

## 0.73.44 (installed 2026-12-24)
- 🔵 **Breast Upper, Front and Bottom on the body** (the user, on 0.73.43: "extremely subtle ... 200% is barely different than 0"). Read from her skeleton in the running game (bone parents, places and axes) and her skin model's weights: the rows were put on `bm_*_top_breast`, which hangs alone under `bm_*_breast` and carries no skin at all, and `bm_*_bot_breast`, about 6 % of the skin under the breast. So on the body Upper did nothing and Front and Bottom next to nothing, whatever the range. Now the six rows also move the bones the breast's skin does hang on: `sec_*_full_breast` (with `sec_*_mid_breast` and `bm_*_bot_breast`, which hang below it), the tip `sec_*_mid_breast`, and `bm_*_pectoralis` and `bm_*_pectoralislo`. Each bone's size (on its own axes), turn and move for 1 of each row was found once by least squares over the skin, as near the asked shape as those bones bring it with sizes and turns kept small (shape.inc `kSkinBy`, `breastSkin()`). Per 100 % at a strength of 1, checked by redoing the game's own steps (add, the pose, the bone chain, skinning) on her skin: Upper Size 7 mm, Upper Height 17 mm, Front Size 12 mm, Front Height 17 mm, Bottom Size 7 mm, Bottom Height 10 mm in the middle of that part, so at the default Breast Slider Strength (2) about twice that at 100 %, four times at 200 %. The right side mirrors the left within 0.04 mm. The skin under the breast hangs mostly on the ribs and belly, which this leaves alone, so Bottom Size shows least. Each bone's sum is held (size -45..+120 %, turn 34°, move 8 cm), so very large values run out rather than fold. All six at 0: those bones are not touched at all; the four old parts' fields (`breast()`) are byte-identical to 0.73.43 for every row. The clothes still follow the old parts' moves, as before. The log gets a "breast skin" line for each side on each change.
- 🔵 **Armpit Fix goes down and out** (the user: "still does not work. It should move down and outwards"). Tight tops: it went along the normal by each vertex's share on the armpit's skin bones; on her crop top that was 15 mm at most at 175 %, none at all on the lowest level of detail, and "latissimus" reached down the side of the top. Now it goes by the place around the armpit (centred between the skin's armpit and the crop top's armhole, which sits 2-3 cm lower), down and away from the middle, half each, for the part of a vertex on the skin's bones. Crop top at 100 %: 404 / 373 / 60 vertices on the three levels, up to 25 / 23 / 20 mm, all of them exactly down and out. Tops on their own armpit bones (`GM_U01_*_Armpit`, the back of the shoulder 0.4 of it): the same way, 2.1 cm out and 2.1 cm down at 100 % (they went 3 cm straight out of what they hang on).
- Checked outside the game: both tight test suites pass (sports bottoms 223 checks, crop top 164; the bottoms' armpit moves nothing; Shoulder Fix as in 0.73.43, 174 / 966 / 1393 vertices up to 18 mm); every other Room in Clothes row bit-identical to 0.73.43 over 3.58 million calls, the same 89 rows in the same order; the menu harness the same apart from the version, saved rows identical. Two faults in this change, found by those tests before the build and fixed: a comment that hid the Shoulder Fix row (it shares a line with Armpit Fix), and the tight log's count reading vertex places that are let go once read (it would have crashed the first time a tight top was read).

## 0.73.43 (installed 2026-12-24)
- 🔵 **Every Room in Clothes row moves tight clothes** (the user, on 0.73.42: on her sports bottoms only Pelvis Size moved; the butt rows and the rest did nothing, the skin's butt rows and Body Size worked). Not a break from 0.73.41/42: those rows only ever moved a garment's own bones, and these bottoms hang 85 % on the skin's bones (their own bones carry only the waistband). Now each of a tight garment's vertices goes as a garment bone at its place would (the same rows, places and fall-off): Butt, Belly, Hips, Love Handles, Back, Chest, Breast (all its parts), Thighs, Calves, Arms, Shoulders, Neck, Lower Sternum and Chest Reach, on top of 0.73.41's six. The limb rows go by the skin bone it hangs on, named as the clothes' bone there: the upper or lower thigh by its height, the front, back, inner or outer side by its surface. Bandeaus and other clothes partly on the skin's bones get it too, for that part.
- A hem's or a collar's inside face no longer goes the wrong way: its normals point in, so pushed along them it went in while the outside went out and the hem opened up (0.73.41's six rows too, at the bottoms' leg openings: 154 vertices paired with an opposite one; now none). The way out is turned round where it points towards the middle of the bones the vertex hangs on.
- One level of detail a frame, the closest-up first: while a slider is held only that one is written each frame, the others once it stops. Reading a level about 1.5 ms, writing it 0.2-0.4 ms with a row or two (every row at once about 3-8 ms).
- Checked outside the game on her sports bottoms and crop top (copies from the running game): every row alone at 100 %: Butt Fat and Size 722 vertices at the back below the waist, up to 28 mm, Size straight back; the butt shape rows 433-739; Belly at the front; Thigh Fat 1473 on the thighs; the chest rows nothing on the bottoms (a few mm at the waistband's top, as a trousers' waist bones), on the top the chest's front, ahead; the neck rows out, no longer in. Every row at 200 %: never past 20 cm (12 cm, the breast parts' 8 more, as the bone rows). At 0 the game's own bytes come back exactly. The earlier checks pass (the six rows, a changed buffer left alone, the search, one log line per garment).
- The bottoms' own values the user had (Belly Fat 45 and others) went at 14:14:42 by Room in Clothes' "all back to 0" for that garment (the log), not lost by the mod.

## 0.73.42 (installed 2026-12-24)
- 🔵 **Body Under Clothes** (Room in Clothes, at the top): Off, Upper Body, Legs or Both. Tools > Test Skin Masks made a saved setting (asked by the user: always a body under the clothes, the player choosing whether to mask it). It applies from the start, follows what the played character wears, and builds her look again so a change shows at once (Tools > Build Her Again, still there for tests). Rests while Enabled is off: the masks go back. A notice only for a change made in the menu, not at load or for a change of clothes. Keep Its Skin Mask works as before, now for this.
- Her look is not built again while the screen fades or is black, the game switches characters or its time stands (a load, a pause): it waits until that is over. Past 3 builds in 30 s (a wardrobe's quick changes) the next is held until the 30 s are over, not dropped.
- Tight clothes: one log line for all of a garment's levels of detail, at most every 2 s, the last held until then (0.73.41 wrote one a level, three every 2 s while a slider moved, and Kerosene's cap of 40 lines in 10 s dropped others). The search for the other levels starts at her skeleton and goes round (in 0.73.41's test the draw table was about 77 MB after it, found after 43 s from the heap's start).
- Checked outside the game: the setting through the mask code (on at load: cleared, built again, no notice; Enabled off: put back; Legs: only the legs; Off from the menu: one notice); the search from the skeleton, before and past the table, and with nothing there; one line per garment with the 2 s hold; taken off, every level back to the game's own bytes; the earlier tight-clothes and keep-mask checks. The menu: Test Skin Masks gone from Tools, Build Her Again in its place, Body Under Clothes saved under "Room in Clothes/Body Under Clothes".

## 0.73.41 (installed 2026-12-24)
- ✅ Inner and Outer Thigh Depth, Pelvis Size and Height, Armpit Fix and Shoulder Fix now move tight clothes too (asked by the user: no masks; a body under the clothes at all times). Tight clothes hang on the skin's own bones (0.73.40's finding), so no clothes bone can part them from the skin. Now the mod moves the garment's own vertices instead, in the game's copy of its model: each vertex as much as it hangs on the skin's bones of that place (thighs, pelvis, armpits, shoulders), out along its own surface, up for Pelvis Height; Inner and Outer Thigh only on the thigh's inner or outer side. 100 is about 3 cm, never past 12 cm. The values are those of the garment's own rows (For), or All Other Clothes'. Clothes hung on their own bones (jeans, hoodies) go by those as before.
- Every level of detail: the one she wears close up is found once per garment by a short look through the game's memory, a little each frame (the log says "tight clothes: <name>: 2 more levels of detail found"); until then only the farthest one moves.
- The garment's model is shared: anyone else wearing the same piece gets the same room. Taken off, or the mod off, or unloaded: the game's own vertices go back. A buffer the game has changed meanwhile is left alone. The log says how much of each garment hangs on the skin's bones and how far its vertices moved.
- In play (user, 2026-12-24): "All sliders now work as expected." The log: her sports bottoms' other levels found after 42.9 s (581 MB looked at); each change moved all three levels (354, 1729 and 2169 vertices), up to 60 mm at 200 %. Armpit Fix and Shoulder Fix were set only on the bottoms then, which have no vertices there: on a top they are not in the log yet.
- Checked outside the game on copies of her sports bottoms and crop top read from the running game (three levels each): packed again unchanged they come back the same bit for bit; each row moves only its place (bottoms close up: inner thigh 479 vertices, all on the inner side; outer 777, all outer; pelvis 1813; crop top: armpits 491, shoulders 1393), out along the surface (straight up for Pelvis Height), up to 3 cm at 100 %; at 0 the game's own bytes come back exactly. The menu is the same as 0.73.40's.

## 0.73.40 (installed 2026-12-24)
- 🔴 Sudden dips in 0.73.39's test: with Build Her Again on, Test Skin Masks no longer searches the game's memory for her copies of the masks. Since 0.73.37 that search read about 1 GB (3 s on its own thread, at the moments she was rebuilt: 11:21:45 and 11:22:10 in the log) and found none of them; the rebuild is what makes the change show. With Build Her Again off it searches as before.
- The six clothes rows of 0.73.39 (Inner and Outer Thigh Depth, Pelvis Size and Height, Armpit Fix, Shoulder Fix) "had no effect" (user). Read from the models (vicerpf convert, each bone's share of the mesh): the t-shirt worn (tshirtcrewneck_fr1_035_slim_cc_un_short_full) hangs 92.8 % on the skin's own bones (upper arms, biceps, spine, stomach) and its armpits and shoulders only on those, while its part still has the garment's pelvis, thigh and armpit bones; the rows moved those (the log's room count went from 121 bones to 123 and 129), and no cloth hangs on them. The jeans (player_story000_00_pantsjeans_fr1_002_regular_hw_mid_full) hang 100 % on their own bones, the thigh's inner and outer ones and the pelvis's among them: the thigh and pelvis rows reach them, set under For on the jeans (they have their own values, so values for All Other Clothes never reach them). The rows' descriptions now say which clothes they can move. Nothing else changed in them.

## 0.73.39 (installed 2026-12-24)
- ✅ In play (user, 2026-12-24): the live update works, boots are found, and the new Breast Bottom rows work. The six new clothes rows did nothing yet (0.73.40 found why, 0.73.41 fixed it).
- 🔴 Test Skin Masks shows its change live (reported: she still didn't update until a scene). The game hides the skin under clothes when it builds her look, not when a mask changes afterwards. So each time the test clears masks in the game's garment list or puts them back, her look is now built again half a second later, from the same pieces she wears: an outfit collection with her look copied into it, built and put on her by the game's own completion. The steps and addresses are Kerosene 0.14.5's whole-look rebuild (metaped::guardedRebuild, MIT License), each routine's first bytes checked first; a fault switches it off for the session. At most 3 in 30 s. New switch under the test: **Build Her Again** (on; not saved). The log says "her look built again: started" or why not.
- 🔴 Footwear found nothing in boots (reported). The game files boots under a category of their own (777EC6EF), and 0.73.38 knew only shoes (D7C6BADD). Footwear now takes shoes, boots, altshoes, proxyshoes and proxyboots, for For: Footwear and for its Keep Its Skin Mask.
- 🔵 Breast Bottom Size and Height are now named **Breast Front Size** and **Breast Front Height** (asked by the user): they bring the lower part ahead, which made the breast pointed. Same values, same saved names (shape.breast_bottom_*), each side's too (Left/Right Front).
- 🔵 New **Breast Bottom Size** and **Breast Bottom Height**, both sides and each side's (Left/Right Bottom), for the skin and, in Room in Clothes, the clothes. Size: the underside's arc fuller and lower, never ahead: on the skin the bottom bone's skin wider, deeper and taller downwards, lowered up to 8 cm and a touch back; on the clothes their bones below the breast's middle go out from it along the curve, as much as they lie below it (outside the game at 100 %: the tip 0.1 cm, the lower front 2.0 cm ahead and 1.5 down, the underside 2.4 ahead and 4.5 down; Breast Front moves the tip 3.1 cm and the lower front 4.4 cm straight ahead). Height: where the fold under it sits, above 0 shorter and higher. Saved as shape.breast_under_*, shape.left_under_*, shape.right_under_*.
- 🔵 New Room in Clothes rows for a body under the clothes at all times (asked by the user), per garment like the rest, 100 about 3 cm: **Inner Thigh Depth** and **Outer Thigh Depth** (Room: Legs; the garment's thigh01/02 inner and outer bones, the lower ones at 70 %), **Pelvis Size** and **Pelvis Height** (Room: Hips and Butt; its pelvis bones, out or up), **Armpit Fix** and **Shoulder Fix** (Room: Arms and Shoulders; the armpit bones with the back of the shoulder at 40 %, and the shoulder's front, back and outer bones with the top by the neck at half).
- Checked outside the game: with the new rows at 0 every clothes bone goes exactly where 0.73.38 put it (1,443,000 cases); the mask test's checks pass, with footwear by category.

## 0.73.38 (installed 2026-12-24)
- 🔵 Room in Clothes > For: **Jacket** and **Footwear** (asked by the user). Jacket: a jacket, coat, blazer, cardigan, parka or zip hoodie she wears, even over a shirt; it gets values of its own and its own Keep Its Skin Mask. Until now a jacket over a shirt shared the shirt's values: a garment part took its own values only when it owned its layer or the mod had tied its item to its model. Now every garment part drawn takes its own garment's values when it has them.
- 🔵 Footwear: the shoes she wears, for Keep Its Skin Mask, so the test can leave a shoe's mask in place. Shoes have no garment bones and no name the mod can read, so a shoe goes by its definition's id (shown as shoes_<id>, saved as keepmask.shoes_<id>=1) and the game's category for shoes (D7C6BADD; socks are another). With Footwear picked, the sliders set All Other Clothes' values, as the Shoes: rows on Room: Legs always have.

## 0.73.37 (installed 2026-12-24)
- 🔵 Tools > Test Skin Masks reaches her as she is drawn now, not only once the game builds her again (found by the user: with Both and the bra kept, she changed only after going home through a scene). The log showed why: most of her copies the search found changed within the second it waits before a write, and those it wrote were soon written over. Read in the running game: every character has an object of one class (174 around her) that holds its joined masks, one per skin slot (hers: the upper body's, the legs', the second leg slot's), stays as it is, and is what the drawn copies are made from. The search now also looks for objects of that class in the game's main heap (the allocation that holds the garment list, about 1.2 GB), takes hers (one of its masks is one she wears, joined) and clears its masks too, keeping what a kept garment hides. Another character's object is never touched. Not seen in play yet: it is the test of whether that object is the one the game draws her from. The search takes a few seconds longer (the log says how long).

## 0.73.36 (installed 2026-12-24)
- 🔵 Room in Clothes: **Keep Its Skin Mask** (new, per garment, off until you set it; saved in garments.ini as keepmask.<garment>=1). For Tools > Test Skin Masks: the garment picked under For keeps its own masks while the test clears the rest, so the skin under it stays hidden. Made for the strapless bandeau, which sits on the skin's own bones (0.73.35): with the skin under it drawn, her nipple piece stood through it. Its masks are never cleared in the game's garment list, and her own copies, which hold the worn garments' masks joined, keep every area a kept garment she wears hides (only the rest is cleared). A worn piece is tied to its garment by the game's own 64-bit name hash of the model's name (MurmurHash3, checked on her skin, her nipple piece and the bandeau), read from what she wears before each look of the test. With nothing kept the test works exactly as before (checked outside the game).

## 0.73.35 (installed 2026-12-24)
- 🔵 Room in Clothes > Chest: **Chest Reach** (new, per garment, 0 to 200 %, starts at 0). An open jacket's, shirt's or hoodie's panel over the breast hangs mostly on one bone at the breast's front (GM_U01_C_Spine4_LF/RF: 62 % of the open hoodie's left panel), with the bones above (Spine5_LF), below (Spine3_LF), at the side (Spine3_L, the armpit) and the shoulder's front (Delt_F) carrying the rest. The breast rows fade from one point at the front, so those got a third to a half: Height moved only the front. With Chest Reach at 100 every bone over the breast takes the breast rows whole (Breast Height 100 %: the bone below 1.1 -> 2.7 cm, the side 0.5 -> 3.0, the armpit 0.5 -> 2.5, the shoulder's front 0.4 -> 2.4; the front 2.8 -> 3.0), the top of the upper arm's front (UpperArm01_*) half; the belly, the collar and the back stay where they are. Breast Upper and Bottom keep their split and reach their own outer edge (Upper Height: the top edge 1.7 -> 4.0 cm; Bottom Height: the underside 3.4 -> 5.9, its side 1.6 -> 6.0). At 0 every bone moves exactly as before (checked outside the game: 944,000 cases the same to the bit).
- 🔵 Room in Clothes > Legs: **Shoes: Feet Size, Length, Width, Height and Toes**, Body Shapes' Feet rows for the shoes alone (Ankle has no shoe bone of its own). A shoe has no garment bones, so it is never a garment under For: these are set with For: All other clothes, and every shoe takes them. They scale the shoe bones every character has and no skin or sock hangs on (mh_*_foot, _toe, _midtoe, _hitoe), the same way as the body's (about the ankle, lifted so the sole stays on the ground): an ankle boot's whole foot (100 % of its toe box, middle and heel), a court shoe's 66 %, a flat sneaker's toe box (96 %, the rest hangs on the skin's foot bone). At 0 the feet are exactly as before.
- Found, not changed: the strapless bandeau (brastrapless_fr1_002) hangs 96.5 % on the skin's own bones (sec_*_full_breast, sec_*_mid_breast, the pectorals, bm_cleavage), in the same shares as the skin under it and 0 to 3 mm out; its only bone of its own (GM_Bra_C_Spine4_C) is the strip between the cups. So no Room in Clothes row can reach the cups. The game's own nipple piece (bodynipplesgen_fr1_000) stands 1 to 7 mm out through it even with the mod off: the mask hid it.

## 0.73.34 (installed 2026-12-24)
- 🔴 Tools > Test Skin Masks left the hoodie masked (found by the user; other outfits came out bare on her, some only above or below). 4 of her 35 pieces hold an id with a flag in its upper half (1 or 4), and the game's garment table has them by the lower half, so they were never found: the hoodie (1_05A0B847), a leg piece (4_DC180DCE) and two more. They're looked up by the lower half now, checked by their pack or drawable.
- 🔵 Every record of a worn garment is cleared, whatever its pack: a garment's other packs can hold the same masks, and which one the game draws isn't sure.
- 🔵 Her own copies (read in the game): the upper body's drawing records held the hoodie's mask alone and the hoodie's joined with another garment's, so the game joins the masks of what she wears per slot. The search now tries each subset of what she wears (by each garment's own record), and all of it with one garment by another of its masks, and both leg slots joined.
- 🔵 The search looks only in the memory the GPU reads (366 MB): 0.73.33 also read 4 GB of private memory, which took 76 to 104 s and found nothing there worth clearing.

## 0.73.33 (installed 2026-12-24)
- 🔴 Tools > Test Skin Masks cleared the masks only on the wardrobe's copy of her (found by the user): leaving the wardrobe, she was still masked in the same clothes. She keeps copies of her own, made when the outfit goes on. Read in the running game, the sun dress's upper mask was also in a drawing record per model (7 groups in a block the GPU reads, one copied in private memory) and in a node of a GPU buffer (2, with 4 private copies of the buffer).
- 🔵 No search for the kit: the game keeps every garment definition in one table (game+0xAB566C8), and the id a worn piece holds leads to its records and their masks. What she wears is cleared at once, within half a second of putting it on.
- 🔵 Her own copies are then looked for (each skin mask of what she wears, and per slot all of them joined, in both forms), in the game's read-write memory that is in memory, by one search thread in bursts of about 1 ms with rests, and cleared. A copy is written only after it has read the same for a second (the per-frame copies, rewritten within half a second, are left alone), and only while its bytes are as the test left them; one the game writes again is cleared again, and counted.
- 🔵 What she takes off stays cleared until Off, so putting it on again builds her from a kit without its masks (the test of whether that's all it takes).
- 🔵 Results go to the game's log (each garment with its masks, what was cleared where, times); no more skin_masks.txt and no file written while playing. skinmask_data.inc (the kit's lists, 0.73.32) is no longer used.

## 0.73.32 (installed 2026-12-24)
- 🔵 Tools > Test Skin Masks now follows what she wears while the row is on: twice a second it reads her worn pieces, and a garment put on is looked for and cleared, one taken off is put back. A wardrobe preview still doesn't count; only what she really wears.
- 🔵 It clears only the kit's own record of each worn garment, not every copy of a mask (a single mask is often shared by many garments). Each record's whole list of slot masks (every slot it hides, in the kit's order) and its whole list of state masks are looked for as one run of bytes each; the table of these lists (655 records) is made by ModDev/skin-hiding/gen_skinmask.py and checked against Lucia's kit file. The game's drawing copies are never written: they follow the kit.
- 🔵 The first search reads everything in memory (up to a minute, in bursts of about 1 ms with 3 ms rests); later ones look near where the kit was found first, which takes a moment, and everywhere only if that misses. One search thread is made at the first pick and kept, instead of one per search.
- 🔵 No more stutter when clearing: a write no longer asks Windows about the page first (each pick took 110 to 120 ms in 0.73.31). A list is written only while every byte is as the test left it; if the game loads a record again it's cleared again, and a list whose memory the game reused is let go and looked for again.
- 🔵 Times for each step go to the log: the search's longest burst, its longest rest, its longest questions to Windows, how long the search thread took to make, and any update over 20 ms. skin_masks.txt lists her pieces, every list found and where, and the bytes around each record's head (to learn the record's layout in memory next).

## 0.73.31 (installed 2026-12-24)
- 🔴 Tools > Test Skin Masks hitched the game and left it slower, and cleared nothing she wore. It looked for every mask of both kits at once, flat out: 5.7 s over 2.2 GB while the game keeps every core busy. It also took plain game data for state masks (a small number, then a byte or two: some 500 places) and zeroed it; Off put those back. What it found were other characters' copies; it looked once, while she wore the sun dress, and never again after the hoodie went on.
- 🔵 Now it looks for the masks of what she wears when the row is picked: each worn piece's drawable and pack, read from the game, are looked up in the kit (a table by garment record, made by ModDev/skin-hiding/gen_skinmask.py), and each mask is looked for as its 32 bytes anywhere in memory, with the slots of all her pieces joined as well. It writes only where it is sure: a copy that sits after its slot's hash or its state's number as in the kit, or one with at least 12 bits set, on a page that is writable already (no protection is changed). Before every write the 16 bytes on each side must be as found. Thread stacks and the plugin's own memory are never searched. It runs in bursts of about 1 ms with 3 ms rests, so it takes longer (up to a minute) but should not hitch. Every pick from Off looks again; Off and the unload put everything back. skin_masks.txt lists her pieces, the masks looked for, and every copy found with the 64 bytes on each side.

## 0.73.30 (installed 2026-12-24)
- 🔵 Tools > Test Skin Masks (Off, Upper Body, Legs, Both; not saved): a test of how the game hides the skin under clothes. Each garment of the character's kit carries, for each slot it covers, a 256-bit mask of the areas the game doesn't draw there; the skin is in two of those slots (upper body B4D9D470, legs E0622B84 and 9583343F). The test finds those masks in the game's memory (pages already in memory only) by a table of every skin mask in Lucia's and Jason's kits (639, `skinmask_data.inc`, made by `ModDev/skin-hiding/gen_skinmask.py`), clears the ones asked for, and puts them back on Off and when the plugin unloads. What it found goes to `skin_masks.txt`. Nothing is written to the game's files.

## 0.73.29 (installed 2026-12-24)
- 🔴 The dress's chest stayed where the skin would be with every chest slider at 0, and the skin went through it (since 0.73.26), unless the values were set on the necklace. The game draws the sun dress's chest from the top's part, and with a necklace on, that part is named after the necklace, which also became the top's garment. Now jewellery (necklaces, earrings, bracelets, rings, watches, glasses, chokers, chains, pendants, anklets, piercings, hair ties) is never a layer's garment while a real one is worn with it: the dress owns its top again, as it does without the necklace (Room in Clothes, Clothes Fit, and Butt Follow for the top, which the necklace had turned off). Room in Clothes no longer lists jewellery, and never takes values from it: its parts take the garment's. Values saved on the necklace stay in rooms.ini, unused.

## 0.73.28 (installed 2026-12-23; from 0.73.26: 0.73.27 was taken back)
- 🔵 Clothes > Belly Shape in Cloth (new, 0 to 200 %, saved; starts at 0): 0.73.13, the one version whose hoodie followed the belly, wrote into the game's copies of the animation the mod's whole change of each bone, where it is and how it is turned; every version since wrote places alone ("0 turns" in the log), and 0.73.27's belly places came to a few millimetres, as the belly grows by its bones' turns and sizes. This writes 0.73.13's place and turn again, for the belly's area alone: the belly's own skin bones and the worn clothes' bones in front of and beside the belly and the waist (Spine0 to Spine2 at the front or the side, the pelvis's at the front). Never the back, the hips, the butt, the thighs or the chest (Spine3, the lower sternum, stays Lower Sternum's), so the robe stays as it is. At most 15 cm and 30 degrees; no sizes. Places and turns go in only where the copy's layout is confirmed, as for the other cloth sliders (by its own bones when those are at 0), and each buffer gets back the game's turns as well as its places (0.73.13 put turns back by the latest alone, which may be some of its stutter). At 0 nothing of it runs, as in 0.73.26. The log says which bones it lists, and 3 s after it changes how many places and turns it wrote.
- 🔵 Breast Upper and Bottom Size and Height reach further: on the skin about two and a half times as much per step, and the rows go further (Size up to 300 %, Height and each side's rows -200 to 200 %); in Room in Clothes 100 % is about 6 cm (was 3), over a taller and wider area, and these rows have up to 8 cm of their own on top of the 12 cm all the other rows share: on a dress whose chest already took the 12 cm they showed nothing. With them at 0 every garment is as before.
- 🔵 The log, whenever the breasts' upper and bottom rows change: what the mod asks of the upper and lower breast bones on each side (how much larger, how far moved), and 3 s later what the game had there in the last pose and what the mod wrote, so it shows whether the change is lost, written over or too small.

## 0.73.26 (installed 2026-12-23)

- 🔴 Room in Clothes: each garment's bones take that garment's own values. A layer's values came from the piece counted as its owner alone, so with a necklace (or a bag or gun strap) counted as the top, a dress's own chest rows never reached the dress, and the strap's values (Lower Sternum among them) moved the hoodie under it. Now a garment with values of its own always gets them, whatever else is worn with it; one without any has the layer's, as before.

## 0.73.25 (installed 2026-12-23)
- 🔵 Belly as a Shelf no longer leaves its thing behind. Insert (reloading the mods) freed the mod with the drink or snack still attached to her, for good: now, just before a reload, ViceHook's unload handler deletes it with the game's own calls. While it is out it is also tagged as the mod's and written in left_on.ini, and every start looks twice (at once and 5 s later) for one an earlier copy left: the tagged one, the one written down, and any of the shelf's own models attached to her or loose within 3 m without collision. The one floating beside Lucia now goes at the next start. Each one removed is named in the log ("shelf: start: ...").
- 🔵 Belly as a Shelf: a thing put away while it was still being made (getting up right after it was asked for) is deleted as soon as it is made, and no longer blocks every later one until the next start.
- 🔵 Crouching: the run key's combat stance (with a gun out) is never switched off while she is low any more. Switching it off on the first frame of a crouch stood her up (3 crouches of 3 begun with it on ended within 0.7 s). While she is crouched its 20 s wait stands still; once she is up it goes off 1.5 s later if it is due (gun away, or 20 s since the last run press); off foot at once. The log says when it goes off, and marks run presses made from a crouch ("run key: pressed while crouched"): the game itself stands her up to sprint from a crouch.

## 0.73.24 (installed 2026-12-23)
- 🔵 Clothes > Cloth Follows Belly is 0.73.22's again, as you asked: the same 8 bones at the belly's sides, the same skin measure, the same live swing. 0.73.23's additions are gone: the centre front, the bones up to the lower sternum, the chest's breath in the copies (the hem stood off the belly like a cape).
- 🔵 Room in Clothes > Belly and Waist > Lower Sternum is kept (per garment or general, -200 to 200, 100 is about 3 cm, starts at 0; Set All to 0, the defaults and Turn Everything Off clear it as before). It moves the worn top's bones over the lower sternum ahead in the skeleton. Its room is now worked out in the parent bone's own units (it was taken as metres there).
- 🔵 While Cloth Follows Belly is above 0, the lower-sternum bones at the front (GM_*_C_Spine3_CF, LF and RF) also take that room into the game's copies, so the simulated cloth there goes along: that room alone (no belly push, no swing, no breath), eased in, at most 10 cm. They are kept out of the copies' layout check, so the belly's and the butt's checks work as in 0.73.22. At 0 nothing of this runs.
- 🔵 ViceHook.log says which lower-sternum bones are in the copies; cloth_follow.txt shows their push.

## 0.73.23 (installed 2026-12-23, taken out: the hem stood off the belly)
- 🔵 Clothes > Cloth Follows Belly now takes the centre front. The hoodie's GM_*_C_Pelvis_CF, Spine0_CF and Spine1_CF were inside the region but left out: the rings' front column lies 8 cm off the middle, so every point was 8 cm or more away and the weights stayed under the threshold. A bone nearer the middle than that column now counts as right over it. Bones that were already picked are unchanged.
- 🔵 Cloth Follows Belly reaches up to the lower sternum: the centre front column and its neighbours (within 11 cm of the middle), from 6 cm over the waist's bones up to 17 cm (the zip hoodie's Spine1 and Spine3 rows). The rings don't reach that high, so the skin there is measured by the body's skin bones near it (BM_StomachUpper, BM_Stomach, BM_L_Spine1, BM_Spine3, BM_L_Spine3 at most), each carrying the bone's own place at rest. They take the belly front's live swing as the others do (forward at least all of it), Cloth Room From Belly, and the same caps and checks.
- 🔵 Breathing in the copies: a lower-chest garment bone (GM_*_Spine3_*) breathes with the rib cage in the skeleton (Chest Breathing). The copies never got that, so the simulated cloth stood still while the skinned part breathed out through it. Now it gets exactly what the skeleton gave it. The belly's breath was already in the live part (0.73.20), at full share.
- 🔵 Room in Clothes > Belly and Waist > Lower Sternum (new, per garment or general, -200 to 200, 100 is about 3 cm, starts at 0): the clothes over the lower sternum straight ahead, by hand. While Cloth Follows Belly is above 0 the same room goes into the game's copies through the follow's push, eased in, so the simulated cloth goes along.
- 🔵 cloth_follow.txt: per belly bone also where its skin is measured, the breath in the live part (belly and chest), the room (from belly and Lower Sternum) and the whole push. ViceHook.log says how many belly bones are in the middle, how many are above the rings, and how many have Lower Sternum room.

## 0.73.22 (installed 2026-12-23)
- 🔵 Clothes > Cloth Room From Belly (new, 0-5 cm in 1 mm steps, starts at 0, saved), under Cloth Follows Belly: a constant room between the belly and the simulated hem, on top of Cloth Follows Belly's push (rest shape, live swing and margin), out along the skin's way out. Only while Cloth Follows Belly is above 0; eased in and out (1 cm in a quarter of a second); the whole push stays at most 20 cm and within the per-place limit (push and 3 cm). About 1 cm is a good start.
- 🔵 Clothes > Cloth Room From Butt (new, the same, under Cloth Follows Body): the same room behind the butt for a robe's or a dress's simulated cloth; the whole push stays at most 15 cm.
- 🔵 The jumps: while she ran (5.8 m/s at 18 frames a second), whole copies of older pose frames failed the layout check (cloth_follow.txt: 860, 2508 and 336 places in three 5 s reports, buffers switching pushed/not up to 13 times) and went without the 7-10 cm push for that frame. A layout confirmed lately (the last 30 pose frames) with the very same map, length and owner now counts; each place is still checked by itself. kLayoutKeep turns it off.
- 🔵 The live swing no longer drops to 0 for a frame when a pose doesn't have it (the 0.73.20 review): the last one is held for 5 poses, then let go over about 0.1 s. It moves at most 3 cm a pose (1.5 m/s at a low frame rate), and the moving margin comes in by at most 5 mm a pose (0.15 m/s) instead of 2 cm at once.
- 🔵 cloth_follow.txt: per belly bone the poses held and the poses whose step was cut, the places written by a kept layout, and the room now.

## 0.73.21 (installed 2026-12-23)
- 🔵 Body Shapes > Chest (Lucia): four new sliders for the upper and the lower part of the breasts, both together: Breast Upper Size, Breast Upper Height (-100 to 200 and -100 to 100), Breast Bottom Size, Breast Bottom Height. They work on the breast's own top bone and bottom bone (bm_*_top_breast, bm_*_bot_breast, which the mod's breast shape already moves): Size makes that part's skin larger (up to 14 % wider at 100) and about 1 cm further ahead, the bottom one also 3 mm lower; Height moves that part 1.5 cm up per 100 (at most 3 cm), below 0 down. 0: nothing.
- 🔵 Body Shapes > Chest: Left and Right: Left and Right Upper Size, Upper Height, Bottom Size, Bottom Height (-100 to 100), on top of the both-sides ones, as the other side rows are.
- 🔵 Room in Clothes > Chest and > Chest: Left and Right: the same eight names, for the clothes alone (per garment or general, as the other rows): Size further ahead, Height up, over the upper or the lower part of the chest.
- 🔵 Chest Shape Under Tops, Breast Slider Strength and Clothes Follow Chest take the new rows as they take the other breast rows (the clothes over the breast follow the top and bottom bones' movement). Saved in the body file with the others; a default that doesn't name them has them at 0; Turn Everything Off takes them off with the rest.

## 0.73.20 (built 2026-12-23, installed within 0.73.21)
- 🔵 Clothes > Cloth Follows Belly: the hem now follows the belly's front, not its own bone. In 0.73.19 each belly garment bone took its own swing in the skeleton; those bones sit at the belly's sides and edges, so they moved at most about 19 mm while the belly swung 75 mm and more, and the belly still came through the hoodie on every step. Now each takes the belly's front (the springs at full share, upper and lower mixed as the skin near it is), at least that much forward as it swings out and up and down, and the skin near it to the sides and as it swings back in.
- 🔵 The live swing is no longer evened out (kLiveTau 0: it left a quarter of each frame's swing behind); the margin while moving fast is 2 cm (kLiveMargin, was 1 cm); a belly bone's whole push may be 20 cm (kBellyMost; the rest shape alone stays at most 15 cm).
- 🔵 Putting back (the 0.73.19 review): each buffer the follow writes into now keeps the push written there, place by place, and a seeding copy of it (and Turn Everything Off's scrub) takes that one back out, not only the latest. With the push changing up to 2 cm a frame, an older buffer could keep part of an older push.
- 🔵 cloth_follow.txt: per belly bone also the belly front's swing there (now and most in 5 s, real mm), the parent's size, and which springs it comes from.

## 0.73.19 (installed 2026-12-23)
- 🔵 Clothes > Cloth Follows Belly now follows the belly as it moves. In 0.73.18 the hem was pushed out by the belly's rest shape only (eased over 0.3 s), while the belly physics bobs the belly 75-150 mm with every step; the game's cloth never saw that swing, so the belly came through the hem on each step. Now each belly bone's push in the game's copies is the rest-shape push (as before) plus the belly's live swing at that bone, this very frame (forward, back, up and down, evened out over about one frame only), plus up to 1 cm more outward while the belly swings fast. A garment bone the belly physics already moves in the skeleton (the hoodie's GM_*_C_Spine0/Pelvis_LF/RF) takes exactly the swing it got there, so the skinned and the simulated parts of the hoodie move together; any other one takes the skin's swing near it. Up to 100 % the slider brings the swing in; above that only the rest-shape push grows. Everything together is at most 15 cm, and the per-slot limit (push plus 3 cm) includes the swing. The same checks as before (layout per group, put back, scrub, never into pose frames, starts at 0, Turn Everything Off).
- 🔵 A light spring of its own for the hem (it lags and sways) is in the code but off (kBellySpring): the game's cloth already sways once its anchors move, and a lag would let the belly through as it swings out.
- 🔵 cloth_follow.txt: every 5 s, per belly bone, the rest-shape push, the live swing now and its most in those 5 s, the moving margin, and where the swing comes from.

## 0.73.18 (installed 2026-12-23)
- 🟢 Clothes > Cloth Follows Belly (new, 0-200 %, starts at 0): a hoodie's or a jacket's hem in front of the belly is the game's simulated cloth, so it stayed where it hangs and the belly came through (Clothes Cover Belly can't move it). This pushes every worn garment's bone in front of the belly (where Cover Belly looks, whatever its name) out along the skin's way out in the game's copies of the animation, as far as the belly's skin under it has come out, times the slider. The same checks as Cloth Follows Body's butt: the push eased over 0.3 s, at most 15 cm, written only into the played body's pose copies whose layout is confirmed, each place within the push and 3 cm of the game's, put back when it comes round again, and taken out when off. cloth_follow.txt lists each belly bone and its push 3 s after it comes on or a slider moves.

## 0.73.17 (installed 2026-12-23)
- 🔵 Lines from play (stats, changes, milestones) all go to the game's tip box, one at a time, instead of the side toasts.
- 🔴 Cloth Follows Body: the snaps left in 0.73.16 (about one every 20 s). Now and then a whole copy of the cloth's buffers went without the push, because each bone had to be within 1 cm of where the newest pose had it, and while she moves an older frame's copy isn't. The check that the copy is laid out as expected is now made for the whole copy (at least 5 bones whose turn matches the game's, and 3/4 of them within 3 cm of the pose); then every bone of it gets the push, unless one is farther than the push plus 3 cm, not copied as it was, or already carries ours. cloth_follow.txt says how many places were refused and why, and how many were written that 0.73.16 would have refused.

## 0.73.16 (installed 2026-12-23)
- 🔴 Cloth Follows Body: the stutters that were left. The buffers the cloth reads now and then got a copy from somewhere that was neither the frame she was posed from nor one of ours, and that frame went without the push (cloth_follow.txt showed copies 13, pushed 9). A copy into a buffer it pushes now gets the push whatever it is copied from, under the same guards. And where the copy that starts the next frame finds our push worked on (not exactly as written), the push is taken out of it as well, so it can't reach the animation.
- 🔵 cloth_follow.txt: per buffer, its copies by kind and where the odd ones came from; and what the seeding copies found at our bones (exactly ours, ours worked on, not a number, other).

## 0.73.15 (installed 2026-12-23)
- 🔴 Cloth Follows Body: the endless stutter of 0.73.14 (the game and the mod pulling the butt's cloth back and forth). Only the push of the clothes' own bones behind the butt is written now: the butt's own skin bones and their size are no longer written into the game's copies (that is where the game's size and ours fought). The push changes slowly (evened out over 0.3 s, whatever the frame rate), and every copy of the frame she was posed from now gets it, frame after frame: the frames are known by the newest pose and by the last 32 seen (0.73.13's 8, which the game's 11 buffers went past), and a pose up to half a second old still counts. Any garment Butt Follow moves, not only the robe.
- 🔵 cloth_follow.txt in the mod's folder: each bone it writes and its push, and every 5 s each buffer her copies go into, with how often it got the push, how often not and why, and how many times it switched between the two.

## 0.73.14 (installed 2026-12-23)
- 🔵 Clothes > Cloth Follows Body is now for the butt alone, and much stronger there: 0.73.13 didn't stop the robe's butt clipping and made the cloth over the whole legs jumpy and wide. The slider is now how far the cloth is pushed out behind the butt: the clothes' bones Butt Follow moves (behind the butt and the tops of the backs of the thighs) are pushed straight back in the game's copies of the animation as far as the butt's skin under them has come out (100 %; 200 % twice that; at most 15 cm, eased over about half a second). The butt's own skin bones (BM_L/R_Butt, MH_L/R_Butt, BM_pelvisRear) get the mod's change of their place there too, and BM_L/R_Butt their size where the copies are seen to hold it, bone by bone (the log says for each). No thigh, knee, calf, hip, belly or chest bones, and no turns. Still starts at 0, until seen in the game.
- 🔵 The log says once, 3 s after it comes on, each bone written and how far it is pushed, and for BM_L/R_Butt whether their size was written.

## 0.73.13 (installed 2026-12-23)
- 🔵 Clothes > Cloth Follows Body (0 to 200 %, saved; it starts at 0, off, until it has been seen in the game: turn it up to try it): the game works its simulated cloth (a robe's or a dress's loose lower part, loose sleeves) out from its own copies of the animation, which never got the mod's shape. Now every change the mod makes to her body's shape bones (BM_ and MH_: butt, hips, thighs, belly, chest) and to the worn clothes' own bones (Butt Follow, Room in Clothes, Room Behind) goes into those copies too: the place, the turn, and the size once the game's copies are seen to hold sizes where the mod looks for them (the log says whether). 100 %: exactly the shape the skeleton has; more: further out, so the cloth clears the body. The slider eases in and out (100 % in half a second); off with the mod off and in scenes; Turn Everything Off stops it at once. Only her body (not other people, not hair, not the head); only copies of the frame she was posed from, and only where they hold the game's own value for that bone; any copy of a buffer it wrote into (the game's stored state going back in as the next frame's start) gets the game's values back, and when it is turned off what it wrote is taken out of the game's buffers at once and copies of them keep getting the game's values back until none can hold it, so walking, running and getting out of cars work from the game's own animation as before. 0.73.12's test showed the robe's lower back follow, very little: it wrote 16 bones' places alone.
- 🔵 Tools > Cloth Copy Test is gone (Cloth Follows Body does it, for every bone). Tools > Probe Cloth Copies now also writes, after samples 1 and 6, every bone Cloth Follows Body wrote: what the mod changed (place, turn, size), the bone's numbers in the copies' map, and per copy the channels written or put back.

## 0.73.12 (installed 2026-12-23)
- 🔵 Tools > Probe Cloth Copies: changes nothing. For the bones around the hips and thighs (the butt's, the pelvis's, the thighs', and the worn garment's at the back of the hips and thighs) it writes to cloth_probe.txt where the skeleton has each one after the mod and where the game's copies of the animation have it (those copies are what its cloth and hair are worked out from). Ten samples a second apart, standing for five and walking for five, then a look at what holds those copies and for the cloth's points near them.
- 🔵 Tools > Cloth Copy Test (experimental, never saved, off after every start): also writes the mod's change of the butt (Butt Follow's clothes bones and the butt's own skin bones) into those copies, as is done for the arms, to see whether the robe's simulated lower back then follows. Off: nothing is written, and the copies are the game's own again the next frame. Turn Everything Off and switching off turn it off too.

## 0.73.11 (installed 2026-12-23)
- 🔵 Tools > Test Butt Bones now pushes the clothes' other bones below the waist (the backs and sides of the thighs, the knees, the middle ones), 10 cm straight back, each alone for 3 seconds: Butt Follow's 14 robe bones (0.73.10) moved only the top of the butt.

## 0.73.10 (installed 2026-12-23)
- 🔵 Tools > Test Butt Bones: pushes the clothes' bones that follow the butt 10 cm out, all together and then each alone, named, to see which part of a garment each one moves. For the robe, whose lower butt doesn't move with any slider.

## 0.73.9 (installed 2026-12-23)
- 🔴 Butt Follow works from where the game puts the cloth, so the Room in Clothes rows that push the butt back add on top of it instead of being swallowed by it.
- 🔴 Cloth pushed past 19 cm is held at 19 cm instead of snapping back to where the game has it.
- 🔵 Butt Tip shows 100 % for a long top (which follows at 100 % unless given its own value), and stays right when the shape is reused.
- 🔵 Room in Clothes > Set All to 0 says when Butt Tip still follows the skin.

## 0.73.8 (built 2026-12-23, never loaded in the game)
- 🔴 The robe at the butt, a different way: no fixed push reached, because she has grown much further back than any of them, and they moved the top of the butt more than its tip. Now the cloth follows the skin, the way Clothes Cover Belly does at the front: Butt Follow. Each garment bone behind the butt and the tops of the backs of the thighs (picked by where it rests, most at the butt's furthest point back and in an arc round it) is kept out as far as the skin under it has come out, along the skin's own way out (mostly back), and 4 mm more. Eased in over a few frames, never in one jump, and kept when the body is bound again. The skin is never moved in.
- 🔵 Room in Clothes > Hips and Butt > Butt Tip is now Butt Follow's strength for the garment picked under For (0 to 200 %): 100 % as far out as the skin and 4 mm, 200 % another 3 cm, 0 off. Dresses, skirts, robes, towels and long tops (a top with bones down over the backs of the thighs) follow at 100 % until given a value (or at the general value, if All Other Clothes has one); trousers and short tops only with a value of their own, so tight clothes don't balloon. A Butt Tip of 0 is now kept in rooms.ini. The fixed 5 cm push Butt Tip gave in 0.73.7 is gone: on top of the follow it would only stand the cloth off. Clothes Room Behind stays as it was, for every garment.
- 🔵 The log says once per outfit how many bones follow (top and bottoms, and their strength) and, 3 s later, how far out the skin under them is and how far the cloth was taken ("butt follow: ..."). Tools > List What Is Drawn writes each following bone's strength and the skin points it goes by into drawn.txt.
- 🔵 Tools > Experimental > Free Look in Scenes (off): while the game plays a scene with the character, the look controls are let free every frame, to see whether the camera can be turned in the shower at home. No camera is made or changed. Each scene, the log says which camera shows and whether the look controls moved ("free look: ...").

## 0.73.7 (installed 2026-12-23)
- 🔴 The robe at the butt, again: Room Behind still moved mostly the top of the butt. Its centre goes down to the butt's furthest point back, fading in an arc round it, and the bones at the backs of the thighs take it too.
- 🔵 Room in Clothes > Hips and Butt > Butt Tip: the same, for one garment (pick it under For): its cloth straight back at the butt's tip and in an arc round it, 100 % = 5 cm there. The per-garment rows on Clothes Now Worn (0.73.4) are gone.
- 🔵 Tools > List What Is Drawn also writes every garment part's bones and where they rest to drawn.txt, to see which bones a garment has at the butt.

## 0.73.6 (installed 2026-12-23)
- 🔴 Gestures with something in the hand: a second long gun carried at the side, two bags of spoils and the phone don't count as armed for the game, and a gesture took the arm and put what it held through the body. Now an arm whose fingers the game closes round something (the knuckles bent past 40 degrees on average) is never taken, and one already taken lets go in 0.15 s.
- 🔴 Gestures and the phone: no gesture starts while the phone, a weapon or a thing in the hand is out, and one going stops at once (looked at four times a second) and lets the arms go fast, so the phone comes up when asked.
- 🔵 Tools > Cycle Through Tips: every tip in turn, one each 10 s, none marked as seen; press again to stop.

## 0.73.5 (installed 2026-12-23)
- 🔴 Crouch: they kept standing up out of a crouch. Run in Walk-Only Places set the game's ped flag 535 ("use the default gait", which also means no crouch) on a run press, and Insert unloads the mod without letting it take the flag off, so after a hot-swap it stayed on for good. Run in Walk-Only Places is removed (the run fix made it unneeded), and the first start takes off a flag 535 or a combat stance an earlier copy left on (left_on.ini), Effects on or off.
- 🔵 The mod's lines from play (a seam rips, soaked through, a craving, a meal, a food coma and the rest) show in the game's own notices at the side, as toasts, instead of Kerosene's box. The rare ones worth reading (a new stage, a new tier, a goal reached, the day's summary) show as a tip box for 8 s. Never the big box at the bottom. At most two toasts up at once, 3 s apart, the same line not twice in a minute. Answers to menu presses and errors stay in Kerosene's box. If this ViceHook has no hudNotice, or the game refuses one, the line goes to Kerosene's box as before.
- 🔵 On-screen tips: 15 short tips, each shown once ever, the first time something happens (the first ripped seam, soaked through, wedged into a car, a craving, a food coma...): what helps, and where its setting is. They wait for calm: not in a scene, the wardrobe, a fast car, a fight, with a wanted level, with Kerosene's menu open or its clean recording on, and at least 90 s into play. Remembered in tips.ini.
- 🔵 New rows on On the Screen, under "Notices and Tips": On-Screen Tips (on), Minutes Between Tips (4), Notices in the Game's Feed (on), Notice Seconds (5), Name in Colour (on, "Living Large" in yellow). Tools: Reset Tips, Show a Tip Now.
- 🔵 Softer words for four lines: "out of puff" (was a racing heart), "running on empty" (was a crash diet), "feels sluggish lately" (was the heavy days adding up), "too hot to hurry" (was heat strain), and the night's "sluggish and achy". The help and the status tiles of Health Over Time, Crash Diet and Heat Strain say it the same way. The rows keep their names, so their values stay.

## 0.73.4 (installed 2026-12-23)
- 🔵 Clothes Room Behind follows the butt's furthest point: it took only the garment bones named for the pelvis and the thigh-butt, and a robe or long top has only the pelvis ones, so only the top of the butt moved. Now every garment bone behind the body takes it by where it lies: most at the butt's furthest point back, fading in an arc around it (half for tops and trousers, as before). Those bones also swing with the butt.
- 🔵 Room Behind for each garment: Clothes Now Worn has "Room Behind for Top" and "Room Behind for Bottoms" (0-15 cm). They show the general value until changed; Back to Defaults forgets them. Saved in garments.ini as behind.<garment>.
- 🔵 Sore Feet and Back: walking no longer builds it up. Jogging and running do as before, and standing long still does through Tired of Standing.

## 0.73.3 (installed 2026-12-23)
- 🔵 The robe still clipped at the butt. 0.73.2 gave robes the dress default "hips 15 %", but that row makes the garment itself smaller at the hips, so it pulled the robe in. Robes now take 0 there.
- 🔵 Clothes Room Behind (the room between the butt and a dress, skirt or robe over it) goes to 15 cm (was 5), for the biggest stages.

## 0.73.2 (installed 2026-12-23)
- 🔵 Robes and towels fit like dresses: the bathrobe (jacketrobe_fr1_001) was read as a jacket by its name, so the butt's skin never went in under it, and being made like a jacket it has no bones of its own at the butt for Room in Clothes to move. Now any garment with "robe" in its kind, and towels, takes the butt's skin in by 35 % and the hips by 15 % by default (dresses 10 % and 15 %), and swings as a loose garment. The Clothes page's Butt row for a garment now goes to 80 % (was 50, as the others), for the biggest stages.

## 0.73.1 (installed 2026-12-23)
From your play of 0.73.0: ✅ Belly Type works as meant; ✅ the game's own subtitles show (Tools > Test Game Subtitles), but the ~y~ colour code does nothing.
- 🔵 Soaked moodlet: a status icon of its own (two drops) from 30 % soaked: Damp clothes, Sweaty clothes, Soaked through, Drenched, and Soaked and thirsty after a long soak without a drink.
- 🔵 Lines as Game Subtitles (Mood and Strangers, on by default): what strangers say goes in the game's own subtitles, "Stranger: ..."; a laugh-along while it is up joins the same line ("... Passer-by: ..."). If the game takes none, or the ViceHook is older, the line is drawn over the speaker as before. All white for now.
- 🔵 Sticky Seats, reworded and made noticeable: it was read as being wedged in. Now it is plainly sweaty skin clinging: "sweaty skin peels off the seat", or with soaked clothes "sweaty clothes peel off the seat with a sound", every time (at most every 2 minutes; was a 35 % chance). It sets in after 12 s on a seat when hot (6 s soaked through; was 20), pulls 1.6 times as far, the pad shakes longer, the first steps after are up to 25 % slower for 1.5 s, and the seat icon says "Sweaty skin on the seat" while it holds.
- 🔵 Wedged into a tight car seat, made noticeable: the heaves in and out push and rock the car harder, and the pad shakes longer with each; notices from a snug fit on (25 %, was 40 %), at most every 1.5 minutes (was 4): "a snug fit in here", "a squeeze to get in. Wedged against the wheel", "wedged in behind the wheel. Barely fits", "out, with a heave", "heaved out at last. Free". Somebody nearby may say something ("Need a shoehorn?"), at most every 2 minutes. The seat icon says "Wedged in" while heaving.
- 🔵 Mending a ripped outfit: an outfit is mended once it is taken off (a change at a wardrobe or in a clothes shop): a torn seam sewn and a lost button back on. Worn again it is whole, and as tight as ever. The rip notice says "Change clothes to mend it", and so do the shirt icon ("Burst seam: change clothes") and This Outfit. It still mends by itself if it fits again.
- 🔵 Tools > Test Game Notices: the game's own tip, toast and hint boxes (ViceHook's hudNotice and hudHint), and colour codes found in the game (its own speaker form ~HC_0x…~Name:~s~, ~COLOR_YELLOW~, ~COLOR_ORANGE~, a font tag, ~strike~ and ~n~) on subtitles, a hint and a toast. 13 numbered or lettered steps over about 50 s, each in the log.
- 🔵 Mood rebalanced (it sat at 1-36 in play). The causes and what changed:
  - A crash diet read while gaining: the calorie deficit only went down with what the mood code saw eaten. Now food in the stomach pays it back (twice as fast as it builds), and only an empty stomach runs it up. A saved deficit pays back at the next meal.
  - Where the mood settles: 60 (was 55); a tight outfit -7 at most (was -10), strain and a crash diet softer, a day's luck ±7 (was ±12). Below it, it comes back up twice as fast as it goes down.
  - Less wear: winded -0.04 a second (was -0.10), stuffed only past the stomach's limit (was from 97 %, which Fullness per Bite reached often) and never for one who loves gaining, soaked and sore feet softer, a craving -3 (was -5), comfort food takes back half its lift later (was all of it).
  - People: a joke -4 (was -5), a stare -1 (was -1.5), a laugh-along -1, a step-aside -0.6; jokes hurt less and kind words lift more for every attitude. A seam, a button and a broken chair hurt less.
  - More that lifts it: a meal +3.5 (was +2), sitting comfortably and being at home more, a calm stroll in the daytime, running before winded, Pleasantly Full twice as much, full and loving it (Loves Gaining), a cold drink when soaked or thirsty (+3), rinsed off by a swim or the rain when soaked (+4), and changing out of a tight outfit into a roomier one (+5).

## 0.73.0 (installed 2026-12-23)
Four new features, each with its own row (0 = off), a count in the log of what each feature did, and a test for the game's own subtitles.
- 🔵 Activity in the log: every 10 minutes of play one line, "activity (10 min): Landing Squash 4, Stumbles 2, Bounce 312 s, ...", with what each feature did since the last line, by the label of its menu row: features that happen count their events, features that go on count the seconds they were doing something. The session's totals every hour and when the plugin is switched off (Kerosene's shutdown; on Insert the log is already gone). Nothing in play changes.
- 🔵 Belly Type (Body in Motion, one per character, -100 to 100 %, 0 by default): above 0 firm and round, a shorter and quicker swing that stops sooner, less hanging when bent over, a hand sinks in less and springs back at once; below 0 soft and hanging, a slow wide swing that rolls on, more hanging, a hand sinks deep and the flesh rises round it. At rest the lower belly sits a little higher and rounder (firm) or lower (soft), through Belly Under's bones, so clothes go along; when the dial moves the body is bound again in five steps over 2.5 s, the swing eases over half a second. A stuffed belly still goes taut. The player and the other character only, never people in the street. Plan: ModDev\belly-type\PLAN.md.
- 🔵 Pleasantly Full (Food, 0 to 200 %, 100 by default): about a third to three quarters full lifts the mood slowly and brings breath back up to 8 % faster; it comes and goes over about 20 s. Nearly empty (under 10 %) or stuffed (over 90 %): nothing. Now and then "pleasantly full" as a notice, at most every 20 minutes. Needs Calories and Weight.
- 🔵 Getting Used to It (Mood, 0 to 300 %, 100 by default) and Usual Size (info): each character remembers the size they are used to; it follows the real one over about three game days and is kept with the save. A whole stage or more away from it, they notice once ("when did that happen?"), in lines by Feelings About Gaining, with a small change of mood (Loves +4 for a gain, Self-Conscious -6; a loss the other way round). While a gain is new, jokes sting a self-conscious one up to 40 % more. A night's sleep counts too.
- 🔵 Loud Sneaking (Rest and Aches, after Skin Sounds, 0 to 200 %, 100 by default): crouched and moving, heavy steps and breath give them away, more with every stage and the less breath is left: louder skin claps (needs Skin Sounds), a breath now and then from half the breath used (needs Panting Sound), and every 8 s at most somebody near who only stands about turns to look. The game has no function that makes the player louder to its guards (none in Kerosene 0.14.5's natives), so nobody is alerted by it; never mission people, nobody in a fight, never when wanted.
- 🔵 Tools > Test Game Subtitles (a button, not saved): four short lines through ViceHook's own subtitle function (hudSubtitle, looked up at run time; a notice if this ViceHook has none): a plain line, two straight after each other, one with a ~y~ colour code and accents, and one cleared after a second. Each step goes to the log as "subtitles: ..." with its handle and the subtitle count before and after. Speech lines still use the mod's own text for now.
- Help lines of Belly Softness, Belly Settling and Soft Touch say that Belly Type goes on top of them.

## 0.72.1 (built 2026-12-23, folded into 0.73.0)
- 🔵 What strangers say, gone over by the team's script writer (ModDev\npc-reactions\CATALOG.md): the health and breathing lines replaced, "shirt" now "outfit" (she may wear a dress), near-repeats swapped, "the sun just went out" not at night.
- 🔵 55 new lines. New moments and places, each tried first in this order, then the usual lists: an admirer (a kind word, in a good mood or a new outfit), stuffed (over 85 % full), a new outfit, rain outdoors, night (21-4), morning (5-10), indoors away from home, a parked car within 3 m, a big stage (75 % of Max on) or an early one (20-40 %). More rip reactions, laugh-alongs and step-asides.
- 🔵 Phone messages by the hour and a new outfit; the clinic and "out of breath" messages are gone.

## 0.72.0 (installed 2026-12-23)
Tight clothes in play, and sweat that soaks in. New rows on Around Town under a heading of their own, Tight Clothes; each 0 = off.
- 🔵 Seam Strain (0 to 300 %): a tight outfit strains with what pulls at it: sitting down, getting up with a heave, setting off at a sprint, landing, and while sprinting, climbing, crouching, sitting, stuffed or soaked. Standing, walking and rest ease it. At 75 % a notice that the seams are straining; past 60 % a button may go at one of those moments (once an outfit, and it gives some room back); at 100 % a seam rips: a rip, a jolt of the pad, the outfit stands open, a bystander reacts, and the mood takes it by how they feel about gaining. The outfit stays burst until it fits again; other clothes start fresh. 0: the old way, a button now and then after a stumble.
- 🔵 Tight Fit Holds Back: in a tight outfit, climbing, vaulting, jumping, a ladder, crouching and the first 1.5 s of a sprint are up to 12 % slower. Never stopped; a burst outfit lets go of it.
- 🔵 Tight Clothes in the Heat: at midday more sweat and up to 50 % more heat strain (half that when burst).
- 🔵 Tight Clothes on Seats: getting in and out of a car up to 15 % slower, a seat eases sore feet up to 40 % less, and sitting strains the seams.
- 🔵 This Outfit (info): how tight, the seams' strain, a button gone or a seam open, how soaked. The Shirt status icon says "Seams straining" and "Burst seam".
- 🔵 Remarks: strangers talk about a tight outfit, a burst one, or being soaked about half the time those are true, mean or kind as before; bystanders react to a rip; the character's own notices by Feelings About Gaining. 116 lines by the team's script writer (ModDev\tight-clothes\lines.md); the five it called borderline were swapped or dropped.
- 🔵 Soaked Through (Movement and Strength, after Sweat Buildup, 0 to 200 %): long sweat soaks the clothes, about a minute and a half of hard effort. It stays wet to see after the effort, makes thighs chafe and seats stick as if hot, seams strain a fifth sooner, wears the mood down (Self-Conscious more), and draws remarks. Soaked for 3 minutes without a drink: breath comes back up to 12 % slower. It dries in about 7 minutes outdoors, 3 indoors or in a car; a swim rinses it at once, rain outdoors fast (the game's rain level, logged the first time it reads rain). A drink (water, juice, soda, coffee, a shake...) takes a quarter of the soak, ends the thirst, halves the heat strain and cools some sweat.

## 0.71.15 (built 2026-12-22, not installed yet)
- Housekeeping, nothing changes in play: built against Kerosene 0.14.5's addon header (API 1.3; it still asks for 1.1, so it loads on older Kerosene too). The run-key line in the log stops after 60 presses (was 400): running is confirmed fixed.
- Docs: IDEAS W1 and W9 marked built, G3 partly; the research document brought up to 0.71.14 (measurements and mirror built, the mission pause cancelled).

## 0.71.14 (installed 2026-12-22, swapped in with Insert)
- ✅ Each bite fills more: new row Fullness per Bite (Weight and Measurements, 50 to 400 %, 200 by default). How much room food takes in the stomach, its calories apart: at 200 they are full on half as many items, with half the calories (filling up took many items in a row, and all their calories). Needs Calories and Weight on.
- Hunger Speed (0.71.13) is out again: it emptied the stomach sooner, the opposite of what was asked. Digesting is back to 12 hours of the game's clock for a full stomach.
- 🔵 Tall Walls Out of Reach (Movement and Strength, after Climbing and Falls, on by default): the climbs past 3 m (1.8 m at Max) given up from High 1 now have a switch of their own. Off: every climb the game allows, with the rest of Climbing and Falls kept.

## 0.71.13 (installed 2026-12-22)
- 🔵 Hunger comes sooner: new row Hunger Speed (Weight and Measurements, 50 to 300 %, 150 by default). At 100 a full stomach empties in 12 hours of the game's clock as before; at 150 in 8, at 200 in 6. What is eaten counts the same, it is only digested sooner. Needs Calories and Weight on.
- 🔵 The top-speed fix made safer (from the code review of 0.71.11):
  - The one-time repair remembers the last 8 characters, not the first 4. From a 5th character handle (save loads, deaths) it ran every frame: a log line a frame, and a slowdown let go the frame after it was set. It also never undoes the mod's own limit now, and logs at most 20 times a run.
  - While a slowdown holds, a limit the game writes over ours (its own 1.25), or our mark gone, for more than about a second puts ours back. Before, that 1.25 stayed until the spell ended: no running for up to 2 minutes after a food coma or a limp.
  - A limit a game script already holds when a slowdown starts is kept, and given back as ours ends, instead of being cleared. The "let go" lines now show the limit as it was before.
  - If the mod faults and switches itself off for the session, it lets go of what the effects hold first (a slowdown stayed until Insert). Unloading lets go of the top speed first, in a guard of its own.
- 🔵 Health can't stop refilling: Health's slower refill now has a floor of a tenth (at Max with Strength 200, or Hardcore, it reached 0). At This Stage no longer shows a run slowdown past the real 75 %.
- 🔵 Menus (from the menu review; base kept in ModDev\menu-review\REVIEW.md):
  - Tools in 9 headings, none over 7 rows; Movement and Strength in 5 (Run in Walk-Only Places sat under Stronger by accident, Companion moves to Each Character). No saved value moves or is renamed.
  - The Try buttons that only work with Effects on and Mod Profile Full now say so instead of doing nothing. Gain and Lose One Stage say when already at Max or the lightest stage; Empty and Unstretch the Stomach when Calories and Weight is off.
  - Clearer help on about 35 rows (what each one does, what it needs, what 0 does); "Weight and Calories" in 17 texts is now the switch's real name, Calories and Weight; Big Meal's notice points to the Food page.
  - Preview reads Off again after Kerosene's Turn Everything Off.
  - Tools > Find the Jacket's Edges is gone: its question was answered in 0.59.1.
- The run probe is retired (about 1,100 calls into the game on each run press, for the cause found in 0.71.11). The melee probe and the run-key line stay.
- The performance report: every 10 s for the first 30, every minute up to an hour, then every 5 minutes (was every minute for good).

## 0.71.12 (installed 2026-12-22)
- Dead code out, nothing changes in the game (about 70 lines): six functions nothing called, the value Hand Distance still sent (always 0 since its row went in 0.67.0), bodycheck.force (read from effects.ini, unused since 0.67.0; the line in effects.ini is now skipped), a test clock nothing set, and values that were written but never read.

## 0.71.11 (installed 2026-12-22)
- ✅ Running is no longer lost for good (you confirmed it in play, 0.71.14). In GTA VI the game's top-speed limit call (SET_PED_MAX_MOVE_BLEND_RATIO) holds the limit and marks it held until a separate clear call (PED::_0x213B0A1D34B279B2) lets go; while it is marked, the game stops putting the limit back to full speed each frame. The mod "let go" by setting 3.0, which kept the mark, so a short 1.25 limit from one of the game's own features stayed on Lucia (a brisk walk, no run) with the mod off too, until the game closed. Now the mod sets its limit once as a slowdown starts (winded, getting breath back, food coma, limping) or changes, and lets go with the clear call as it ends, at a scene, when switched off, and for the run key's "still walking" fix.
- 🔵 A mark left by an older version is taken off once when the mod starts, so this works without closing the game.
- The log: "top speed:" lines when ours is held and let go, and the game's limit and mark in each run probe and run-key press.

## 0.71.10 (installed 2026-12-22)
- 🔵 Crouching is left alone. The run key's helpers stood her up out of a crouch: the combat stance (put on for a run press with a gun out; she stood 0.2-0.6 s after it) and the walk-only gait flag (held 20 s after a press; the crouches it was on for ended after about 1.1 s). Now neither is set while crouched (ours is cleared), nor for a press while standing still; nor the pace lift; and no gestures start while crouched. Each time she stands up, the log says which of these was on.
- 🔵 Clothes Cover Belly does something now (0 to 300 %). In 0.71.9 it only made up what the garment fell short of the skin, which the log measured as 1.5-3 mm, so the slider changed little. Now it says how far out they sit against how far the skin has come out there: 150 % is half as far again. The log gives both.

## 0.71.9 (installed 2026-12-22)
- 🟢 Clothes Cover Belly (Clothes Fit, 0 to 200 %, 100 by default): the clothes below and over the front of the belly (a trouser waist, the pockets either side of the fly, a top's hem) are kept outside its skin at every stage. The mod measures how far the skin has come out there (as for Hip Round) and takes each of those garment bones out by however much it falls short, plus 4 mm. With high-waisted cargo trousers the belly came through either side of the fly while standing; Room in Clothes at 200 hid it, but moved the whole front out and down. 0: off.

## 0.71.8 (installed 2026-12-22)
- 🔵 The belly's swing shows against the clothes again. Since 0.71.7 they went with it all the way, which looked like less swing (the swing itself was unchanged). Now they go all the way only as it swings out, into them, where it came through; as it swings back in they lag behind as before 0.71.7.

## 0.71.7 (installed 2026-12-22)
- 🔵 Clothes follow the belly's swing as far as the skin below them does. A high waistband lies over the lowest part of the belly, which swings most: the skin there took all of the swing, the waistband 70 % in front and 50 % beside, so with the belly swinging up to 10-14 cm at a run it came through. Now about 100 % from the waist down, a little more in front.
- 🟢 Clothes Follow Belly Swing (Clothes Fit, 0 to 150 %, 100 by default): raise it if the belly still comes through as she walks or runs, lower it if the clothes stand off.

## 0.71.6 (installed 2026-12-22)
- 🟢 Belly Under (Body Shapes > Belly and Waist, -50 to 200 %): the lower belly fuller and hanging lower, its underside further ahead, more with every stage. Clothes over it go along, and Room in Clothes has it too.
- 🟢 Belly Under Round (0 to 200 %): as Hip Round does for the hips, smooths the edge along the bottom of the belly and its lower sides, over the groin and the top of the thighs. Room in Clothes has it too.
- 🔵 Breath and the game's stamina are one meter again (undoes the 0.69.3 change): breath pushes the game's stamina down with it. Switching the mod off still fills the game's stamina.

## 0.71.5 (installed 2026-12-22)
- 🔵 Running with the controller (the mod's own cause). With the mod on, pressing L3 outside mostly kept walking; with Enabled off they ran freely, and the keyboard's run worked. The game decides at the press whether a run starts, and the likeliest cause is the mod's slower pace (the game's move rate at 0.42-0.56 from about stage 9; it got slower as the weight went up, which fits "it worked a couple of days ago"): heavy gait and stamina were ruled out by the log (gait 0 %, the game's stamina full). Not proven yet. Now a press of the run key lifts the pace to the game's own over 0.2 s; once they run, or 1.5 s on, it goes back over 0.6 s, so running stays heavy. The log says "run key: the pace lifted for the start".
- 🟢 No gestures with a weapon in the hands, aimed or not: no belly pat, back or hip rub, tug or stretch; one under way ends.
- 🔵 Running in the game's walk-only places. The run probe in a gunfight: the stick read fully pushed (1.00) and the mod allowed sprinting, but the game itself asked only for a walk; inside a building 19 of 21 presses walked. The game has walk-only places (inside buildings, shops, apartments, restricted zones such as a hotel's pool deck, some of them outdoors), where it takes a walking gait unless ped config flag 535 is set; Kerosene 0.14's Sprint Indoors sets it. Now the run key sets it too, until 20 s after the last press (Effects > Run in Walk-Only Places, on; a flag the game or another mod set is left alone). Without Kerosene's indoor speed tables, so running indoors is at the game's own pace there.

## 0.71.4 (installed 2026-12-22)
- 🔵 Bones: the body is bound to the skeleton again every 45 s just in case, and that took 12-14 ms in one frame (a stutter). Now that look is skipped when the same skeletons wear the same clothes; changes (clothes, stage, a new character, the settling after one) are bound as before. A slower binding (over 4 ms) is logged with its steps ("bones: bound in"), to find what is slow.
- 🔵 Scenes are looked for with less: outside one only the camera every frame (it tells the cut), the fade, the switch and the animated scene four times a second; in one, all every frame as before.
- 🔵 "In a scenario" is asked once a frame instead of up to nine times.
- 🟢 Enabled off is everything off: besides the body, the effects, the people and the prices, now also the lifestyle (weight, hunger, digestion, calories, the game's calorie balance, notices) and the shops rest; its clocks start again from the moment it is back on, so no time is made up at once. Only the read-only run and melee probes go on looking, to compare on and off.
- 🟢 Catching breath: pushing the stick gets up with the game's quick way out (it was the normal one, about 2 s); held by it, cut after 1 s as with a fight.
- 🟢 The game's own weight off (Weight and Calories > Game's Own Weight Off, on): the game's calorie balance is kept between 60 and 90, so the game's fitness notices (going to gain, going to lose, gained, lost) don't come and the game doesn't change the body at night; only the mod's weight counts. Every meal is still read.

## 0.71.3 (installed 2026-12-22)
- 🟢 The same food again, by the bites: with one in each hand the game shows one item and nothing changes between them (not the item, not the thing in the hand), so 0.71.2 still counted one. Now each food's share of the game's hunger points is known (learned while eating, kept in food-points.ini; apple 5 and candy bar 20 from the logs): once the points since one was counted reach that, the next bite is another one, counted in full. Drinks too: their sips are points as well. A hand going empty while the other still holds one marks another one as well, if the game tells.

## 0.71.2 (installed 2026-12-22)
- 🟢 The same food again, without waiting: 0.71.1 couldn't read the inventory (it took the game's inventory numbers below 0 for none; Kerosene's carry code shows they are real), so only a pause between bites told the items apart. Now the inventory count is read as it should be, and the thing in the hand (a new one for each taken out) tells where the count can't; that works for drinks and items without bites too. The pause is only used when neither can be read.

## 0.71.1 (installed 2026-12-22)
- 🟢 Eating the same food twice in a row counts both, calories and hunger: the game keeps the item in the hands between them, so only the first was counted (two apples or two candy bars made one). The mod now reads how many of the item the inventory holds; one fewer means another one is taken, and its first bite counts in full. Where the count can't be read, a pause of over 3.5 s between bites does. The log says "food: … in the inventory".

## 0.71.0 (installed 2026-12-22)
- 🔵 Quiet in scenes, the wardrobe and salons: while the game plays a scene (a cutscene, a fade, a character switch, its own camera as in the wardrobe or a salon) or shows a double of the character (the wardrobe's preview), the mod's pose changes rest: the arms' angles and turn-out, arm and leg poses, the lean, waddle and posture, the hiccup and the pose easing, and none of them goes into the copies the hair and loose cloth are worked from. The doubles never had them, which made the hair and the animation hitch. The physics (flesh springs, breathing, touch), the shape and everything else go on. It switches at the camera's cut; the log says "quiet:".
- 🔵 The moodles, the status bar and the Mirror Check box aren't drawn from the moment the pause button goes down (Options, Start or Esc), so the pause menu comes up without them.

## 0.70.0 (installed 2026-12-22)
- 🔵 A performance report in the log: every 10 s for the first 5 minutes, then every minute. The tick's time and its calls into the game per frame (average and most), split by part; calls made outside the tick; the two hooks in the game's animation workers (how often, how long); and the natives called most. Every call is counted where it enters ViceHook; nothing about the calls changes.

## 0.69.5 (installed 2026-12-22)
- 🔵 The run probe also logs how far the stick is pushed as the game reads it (and on the pad, where it can be read) and whether the game's sprint control saw the press; it keeps logging for 250 presses, and the run-key log for 400.

## 0.69.4 (installed 2026-12-22)
- 🔵 Catching breath never starts with a weapon in the hands, and one under way ends at once (the quick way out) when a weapon comes out. Before, drawing a gun while exhausted let the rest begin: the game put the gun away and the character stood up for it.

## 0.69.3 (installed 2026-12-22)
- 🔵 Breath no longer drains the game's own stamina. With it low the game itself refused to run (9 of 75 at a press that walked), and it stayed low with the mod switched off. Being out of breath is the mod's own effect now (the short walk, then no sprint), and switching the mod off fills the game's stamina again.
- 🔵 A read-only melee probe: Square with someone within 3 m logs whether a hit came of it, with the distance, weapon, stance, stamina and whether they were catching breath.

## 0.69.2 (installed 2026-12-22)
- 🔵 A read-only run probe, working with the mod on or off: each run press on foot records the game's ped flags and active tasks, and a press that doesn't run lists what differs from the last one that did. It changes nothing in the game.

## 0.69.1 (installed 2026-12-22)
- 🔵 Running with a gun out. The log of 40 presses: with a gun out and not in the combat stance, the game only walks, whether the mod is on or off. Pressing run now puts the combat stance on, so they run; it goes off again once the gun is away or 20 s after the last press. Aiming still walks.

## 0.69.0 (installed 2026-12-22)
- 🔵 Food fills by what it is, not only by its calories. Meat, bread and fish fill most, then fruit and juice, then fried and salty food; sweets fill less, fizzy drinks and alcohol less again, coffee and tea little, water a bit. A sandwich and a soda now fill about 45% at Chubby 4 (was 26%).
- 🔵 The built-in calorie numbers count three quarters (a sandwich 360, a soda 170). foods.ini is written again with the new numbers if it holds none of your own; your own numbers stay as they are.
- 🔵 The stomach keeps its calories apart from the room they take, and gives them up as it empties.

## 0.68.0 (installed 2026-12-22)
- 🔵 Sleep quality, 0 to 100 each night. It comes from the hours (7 to 10 is best), snoring (likelier the heavier they are), a heavy meal or hunger at bedtime, the mood and strain then, sore feet, and whether it's their own bed. A good night: breath comes back faster and lasts longer, a little more from training, a better mood. A bad night: slower (most before noon), short of breath, more cravings and stumbles, jokes sting more. Both fade by evening. The notice says why; the status icon shows the quality.
- 🔵 Mood as a hub. Every change is booked by where it came from (food, people, the body, rest and sleep, activity, looks and size). New inputs: too full, sweaty for long, being at home, a goal reached, the scale each night. New effects: faster when happy, how long breath lasts, stumbles, training, the night's sleep.
- 🔵 Feelings About Gaining, for each character (Loves It, Mixed, Self-Conscious). It sets what size, a gain or a loss on the scale, tight clothes, a popped button, jokes, kind words, messages and the mirror do to the mood.
- 🔵 Status icons are round: circles with a coloured ring, filling from the bottom, the picture a little smaller inside.
- 🔵 New rows on the Mood page: Settles Toward (where the mood drifts and why), What Moves It, Mood Effects Now, Last Night, and Feelings About Gaining for each character.

## 0.67.0 (installed 2026-12-22)
- 🔵 Feet: Toes and Ankle now find their bones by name in the skeleton (every left bone named toe, ankle or heel, mirrored for the right). Before, fixed names found one toe bone and no ankle, so both sliders did nothing. The log's "feet:" line names the bones used. List What Is Drawn also writes every body bone's name.
- 🔵 Removed: Hand Distance, Void Test, Shower Body Piece, Snapshot the Look, Bigger Person Nearby (Test), and the code only they used.
- 🔵 Food Prices: 400% by default, up to 1000%. Prices were capped at 600% inside, so above 500% the slider did nothing.
- 🔵 Body Check: a shove from some of your running speed (4 m/s at most, bodycheck.shove in effects.ini), only for someone touching and ahead. It was a 30 m/s push, which sent people flying.
- 🔵 Mirror Check: a box in the top left corner for 16 seconds, smaller text, wrapped lines, no length limit (the game's notices cut it off).
- 🔵 Weight by Day, Waist by Day, Show Chart, Mirror Check and the Journal keep each character's days across loads. The save slot is often not known (-1) and the day count starts again, which hid every earlier day.
- 🔵 With Weight and Calories on, the game's nightly step is held and also taken back, so the Fitness app should give no gain or loss notice of its own. The mod's nightly notice reads "Fitness: … gaining / losing / holding steady" instead.

## 0.66.0 (installed 2026-12-22)
- 🔵 Renamed to Living Large: the menu (Addons > Living Large and every page), notices, the log, the file (LivingLarge.asi, built from living_large.cpp) and the data folder (addons\living-large).
- 🔵 On its first start with an empty folder of its own, it copies everything from addons\heavy-weight (left as it was, for going back) and writes the saved menu values again under the new page names, so every setting and all progress carry over.

## 0.65.0 (installed 2026-12-21)
- 🔵 Physics by Stage (Body in Motion, under Bounce; 100 by default, 0 to 200): the swing and step ripples no longer grow in a straight line from Chubby 1 to Max. At 100 Chubby 4 swings about as far as High 2 did before (63 % of Max's instead of 40 %); Max is unchanged. 0 is the old straight line. The log's clothes line shows "by stage" next to belly physics.

## 0.64.0 (installed 2026-12-21, reverted the same day: it acted, but the gap stayed)
- ❌ Crop Top Hem (Clothes page, 25 mm, 0 to 70): on a crop top the lower rows of the top are taken back towards the body as the chest grows, so the skin the game leaves out under the hem doesn't show in the gap.

## 0.63.4 (installed 2026-12-21)
- 🔵 Tools > Snapshot the Look: raw memory around every worn piece and skeleton part to look_NN.txt (read only), to find where the game keeps which skin a top leaves out. The Crop Top Hem workaround was built and dropped (user wants the game to draw the skin).

## 0.63.3 (installed 2026-12-21)
- Shower Body Piece: Lucia's own body pieces have no key in their records, so the key is built with the game's BuildItemKey (default pack), as Kerosene does for story characters; the record bytes go to the log.

## 0.63.2 (installed 2026-12-21)
- 🔵 Tools > Shower Body Piece: puts the one body piece that differs in the shower (category 0458B227: 9DF06B83 dressed, 7998A2D4 shower) on while dressed, by the game's own one-piece command; keys read from her records into bodypiece.ini. List What Is Drawn also logs the skin pieces' record bytes.
- Found: the skin (bodyuppers 492EEE75, bodylowers 07D27AF3) is the same with every outfit and in the shower; Void Test changed nothing visually.

## 0.63.1 (installed 2026-12-21)
- 🔵 Tools > Void Test: holes in the skin at a top's edge. Leaves one group of the mod's changes out on the played body, nothing saved: garment sizes and skin pulled in, the swing, room/stretch/jacket edges, the mod's own shapes, everything past the game's Max, or the first four together.
- 🔵 Tools > List What Is Drawn: writes every model on the body's skeleton and every MetaPed piece worn (with category names) to the log.
- Found: the "basetops crew / sports / tights" pieces are clothes (Base Layer Tops), not cut versions of the body.

## 0.63.0 (installed 2026-12-21)
- 🔵 Tools > Preview Past Max (+50, +100, +150%): the played body at Max and past it, nothing saved; Past Max Now says how many sliders hit the 300% limit. Fat goes on along the body at Max and Where Weight Goes; shapes at half the rate; placement, muscle and the "smaller" half of each pair stay; face up to +30%, swing up to +25%.
- 🔵 Fitness App Details (On the Screen): the Fitness app's body line gets weight, how full, conditioning, mood and today's calories under Body Fat (and Holding this size / the preview).
- 🔵 Feet (Body Shapes > Legs): Feet Size, Length, Width, Height, Toes, Ankle, -50 to 100%. Plain scaling, the same at every stage from Chubby 1; taller feet are lifted so they stay on the ground. The log names the toe and ankle bones found.

## 0.62.0 (installed 2026-12-21)
- 🔵 Hold This Size (main page): the body stays at the size it is now, with any profile; meals still fill the stomach, every effect goes on, the game's nightly change is held.
- 🔵 Workouts (Goals and Journal): 5 minutes of effort with no break over a minute: conditioning, mood, a sixth more burned over half an hour; hungry sooner for that half hour. Streaks of days; from 3, conditioning +15%.
- 🔵 A fitter body uses more at rest (up to +10% at conditioning 100). Calories Today: in, used at rest and by effort, and what it does to the scale.
- 🔵 Journal: weight, calories in and used, mood and workouts per day (journal.csv, old lines still read); a notice at midnight with the day in numbers.
- 🔵 Mirror Check (Weight and Measurements): stage, weight and its change in a week, waist, hands where the mood puts them, and a line, pleased, unsure or doubtful. By itself at home once a game day (switch).
- 📄 Studies: research/PHONE-HUB-STUDY.md, research/MORBIDLY-OBESE-STUDY.md.

## 0.61.0 (installed 2026-12-21)
- 🔵 Shops (Food page): Regulars (5, 10, 15% off), Appetite Tax, Dear Districts, Special of the Day, Healthy Costs More; each with its slider, 0 = off.
- ❌ Opening Hours by a door lock of the mod's own: built, then taken out (not wanted). The game's own closing after a crime is still to be found.
- 🔵 Falls with Gravity no longer acts while walking or running: a sprint's lean (40 degrees) pulled belly and breasts ahead and down, which felt heavy.
- 🔵 Bounce (Body in Motion): how far belly, breasts and butt swing, 0 to 300%, 100 = as the stage has it.
- 🔵 Perks (Food page, own section and switch): On the House, Big Eater, Comfort Food, Sugar Rush, Hearty Meal, Light Eater, Known Around Here, each with a good and a bad side and its state shown (how to get it, how long, why it went). Rules: research/city-and-food/SHOPS-AND-PERKS.md. Kept per character in perks.ini.

## 0.60.0 (installed 2026-12-21)
- 🔵 Food Prices (50 to 500%, 200 by default) for 464 food prices. Not known yet: whether shops show and charge it.
- 🔵 Calories by Item: 425 foods and drinks, yours to change in foods.ini.
- 🔵 Cravings by taste and time of day; the right food ends them, others only take the edge off.
- 🔵 Menus sorted anew (MENUS.md); saved values move along.
- 🔵 Weight and Measurements: chest (estimated), waist, belly, hips in cm, change in a week, the last days, Show Chart; one line a day in measures.csv.
- 🔵 Falls with Gravity: belly and breasts go where down is when bent over, on the side, on the back or after a tumble, and rest on the ground.

## 0.59.1 (installed 2026-12-21)
- 🔵 Jacket Edges Follow Chest turned around (seen in game: the edges moved, but inwards), and it now goes from -200 to 200%; below 0 is the other way.

## 0.59.0 (installed 2026-12-21)
- 🔵 Jacket Edges Follow Chest (0 to 200%, starts at 100): a jacket is simulated cloth and hangs on the body's own bones, so nothing done to the clothes' bones ever reached the edges of its opening. The bones between the breasts now go out as far as the middle of the tops does. Only with another top below.
- 🔵 Tools > Find the Jacket's Edges: moves five parts of the chest in turn, 3 seconds each, to see which one takes the edges along.

## 0.58.0 (installed 2026-12-21)
- 🔵 Clothes Move Together (0 to 100%, starts at 80) and Clothes Region Size (15 to 50 cm, starts at 30): where a slider moves one part of a jacket or top, the rest around it goes along, less and less, so no single panel stands off. 0: as before.
- 🔵 Cloth Stretch (on/off), Cloth Stretch Between (0 to 150%, starts at 80) and Cloth Stretch Below (0 to 100%, starts at 50): a top spans from one breast to the other and hangs towards the belly instead of lying close in between. Not for bras and swimwear.

## 0.57.0 (installed 2026-12-21)
- 🔵 Jackets Hide What Is Under (Heavy Weight page, on): a jacket's hidden shell (GM_CULL bones) goes with the mod's shape, swing, breathing and Room in Clothes, as the jacket does. Against the shirt and skin coming through at the chest. Off: as before.

## 0.56.0 (installed 2026-12-21)
- 🔵 Breast Slider Strength (Heavy Weight page, 100 to 300%, starts at 200): the breast sliders do more, most of all at the early stages; Left and Right Roundness take away less of that side's Fat and Size; the largest sizes run out slowly instead of stopping at once. 100 is exactly the shape from before.

## 0.55.1 (installed 2026-12-21)
- 🔵 Hair hitching when the idle changes: the game's own fade (about 0.2 s) had the mod's lean in it already, so it counted twice and was gone in one frame at the end. It is taken out now. The log says "lean: N fades of the game's had it in them already".

## 0.55.0 (installed 2026-12-21)
- 🔵 Arms Against the Chest (new slider, on): upper arms, forearms and hands of both sides press breasts aside and a little flatter instead of going through them, standing or seated, also in our own gestures. Before, only the upper arm of the same side did, standing with the arms idle. The arms themselves are not moved.

## 0.54.3 (installed 2026-12-21)
- 🔵 City: nobody new gets a body while you are in a vehicle (your rule). Those already changed keep theirs; it goes on when you get out.
- Running (open): the log's "run key:" line is now written for every press by itself, with what the game wanted at the press and at most after it, who saw the button, the interior, the last scene and whether they were getting into a vehicle. Changes nothing in how they move.

## 0.54.2 (installed 2026-12-21)
- 🔵 City, lighter: who is close is looked up a few people at a time instead of all at once four times a second (5 to 10 ms before); at most 20 people a second get their body, not a whole street at once; less work to start somebody's physics.
- 🔵 Under 12 frames a second nobody new is changed and the people's physics rests, until it is back over 14 for two seconds. The log says "the people rest".

## 0.54.1 (installed 2026-12-21)
- 🔵 City page, Who: Everyone, Men Only or Women Only get a weight of their own; the others have their own body back. Body physics goes by weight alone, for everyone.
- 🔵 Starting the physics on somebody took about 5 ms in one update (0.54.0, from the log): bone names are read at once and the work is spread over two updates. The same reading makes binding Lucia's body cheaper.

## 0.54.0 (installed 2026-12-21; has all of 0.53.1 and 0.53.2)
- 🔵 City page, People (0-100 %, off to begin with): that share of the adults around get a weight and a figure of their own, by five parts of the body, on top of the body the game gave them. Heaviest (10-100 % of the body at Max; 60). The same person stays the same while they exist; story characters always. 0 gives everybody their own body back, as does unloading.
- 🔵 City page, Body Physics for People (on) and Physics Zone (5 m, 1-10): belly, chest, butt and thighs of heavier people that close swing, by how heavy they are; the 12 nearest at most, faded in and out. A fault there never touches Lucia's and Jason's.
- 🔵 Every adult body type counts now (2,428 models): young adults, dancers, bodybuilders, larger models, story and mission people. The game's child and infant bodies never.

## 0.53.2 (never installed, part of 0.54.0)
- 🔵 Bigger Person Nearby: young adults are on the list too (1,026 models: 579 men, 447 women). The game's child and infant bodies are left out by body type; dancers, story and mission people as before.

## 0.53.1 (never installed, part of 0.54.0)
- 🔵 Bigger Person Nearby: 84 more ordinary adults on the list (974 now); it says when somebody closer was left alone, or when nobody near is on the list. Left out on purpose: the game's "young" models (in since 0.53.2), dancers, story and mission people. The log names the right version again.

## 0.53.0 (installed 2026-12-21)
- 🔵 Tired of Standing, now its own slider: starts after 45 seconds at Max to two and a half minutes at the first stages (one to four before) and is at its strongest after about another minute (three before). The lean from leg to leg is about 2.5 times as far, they sink forward 4 degrees, breathe harder, put hands to the back more often, sigh, the feet get sore, and a notice says a seat would help. Never in a fight; walking or sitting ends it.
- 🔵 Sweat Buildup: how fast sweat comes. 100 as before, 10 about half a minute, 0 no new sweat.
- ✅ (men; women not seen yet) Bigger Person Nearby (Test), in Tools: the nearest adult on foot within 12 m gets a bigger body; a second press undoes it. Only to find out whether it works.

## 0.52.1 (installed 2026-12-21)
- 🔵 At home seats make no sound either: no creak on sitting down or shifting, no peeling off a sticky seat, nobody laughs. Indoors with no home known: the same. The message of Try It at home is clear now.

## 0.52.0 (installed 2026-12-21)
- 🔵 Chest against counters, tables and walls (slider Chest on the Belly): seated or standing, the surface near the chest is looked for in five directions; each breast lies on it or stays back off it, a little flatter; up to 10 cm, and the torso keeps back up to 6 degrees for more. Seated, the belly is pressed by the same edge.
- 🔵 Belly as a Shelf only leaning back (Shelf: Least Lean Back, 12 degrees); sitting up, the hand takes the thing away. Show Lean Angle puts the angle on screen; the log notes it for each seat.
- 🔵 Furniture: only chairs, stools and benches break (160 models by name; list Seats That Break), never within 25 m of a home. Homes: learnt when they sleep indoors, or This Is Home. No home known: nothing breaks indoors. A seat fixed to the ground sinks down instead of being kicked away.
- 🔵 Stomach stretches: stuffed is 20 over full; stuffed 3 times (Stretches After) and full is 10 more, up to +100 (Most Stretch). Counts again once below 70 % of full. Full Belly's most grows with it. Kept per save.
- 🔵 Burps: one after eating to 85 % of full, with the mouth; again only after falling under 60 %. Switch Burps; Burp Now to try it.
- 🔵 Still in Photo Mode: while the game's timer stands (photo mode, pause) the body's clock and all effects stand. If the photo mode leaves the timer going, this can't see it; the log says "still:" when it does.

## 0.51.1 (installed 2026-12-21)
- Hands on the lower back: placed as in 0.50.8 again. The place of 0.51.0 looked completely wrong in game.

## 0.51.0 (installed 2026-12-21; has all of 0.50.9)
- Belly Reaches Walls (Effects, Walls; on): walking slowly up to something, the body's radius is asked smaller (17 to 30 cm, by how far the belly reaches and Belly Against Things) with the game's own SET_PED_CAPSULE. It writes a wish beside the game's radius; 0 is no wish, so the vanilla size is never changed and comes back by itself (off, vehicles, cover, melee, scenes, unloading). The user saw the belly press against a wall. Log: "walls:".
- Hands on the lower back: nearer the spine and lower, wrists 5 to 15 degrees instead of 30 to 55 (offline).
- Torso jumps: mostly the doorway turn; now at most 75 degrees a second. The log's count also took turns of the animation for ours; corrected.
- Doorways: hips turn too (up to about 37 degrees at 200 %), fully turned from 0.6 m before the frame to 0.6 m behind it.
- Chest on the Belly: eases into its most (40 mm) instead of stopping dead at 35.
- New: Landing Squash, Soft Upper Arms (sliders, 0: off), Double Chin Looking Down (switch, on; about 0.1 ms an update offline).

## 0.50.9 (never installed by itself; part of 0.51.0)
- Dancing and Shifting: shifting is read from where the hips are between the feet, so it shows with both feet planted: hips, back and buttocks go with it and the belly comes after. New: tired of standing. After one to four minutes on the spot (sooner when heavier) she goes from one leg to the other by herself, more over three minutes; sitting or leaning ends it, never in a fight. Log lines start with "shifting:".

## 0.50.8 (installed 2026-12-21)
- Momentum: the lean follows how far the weight is behind the legs. Offline, stopping from a run: at its most after 0.9 s (was 0.55), over 3 degrees for 1.5 s at 100 % (was 0.6) and 2.5 s at 300 % (was 1.4), half as much movement per frame. A hard stop from a run is caught with a second, smaller lurch of the torso and a jolt (the feet take no extra step). The slow start is at most 25 % (was 45 %).

## 0.50.7 (installed 2026-12-21)
- Doorways: only the sideways turn (and the soft body's shiver) is left. No creak, rumble, "tight squeeze" message, breath cost, popped button or slower walk in a door frame, from Doorways or from Narrow Gaps. Narrow gaps between walls and tight cars are unchanged.
- Running in combat (open): the log now has a "run key:" line for each press of L3, with whether they ran, enemies, weapon, aiming, action mode and our own limit. Changes nothing in how they move.

## 0.50.6 (installed 2026-12-21)
- Crash fix: pressing Insert while a Belly Shelf item was out faulted in the clean-up (Kerosene's API is let go first), the rest of the clean-up was skipped and the game crashed about a minute later inside the unloaded plugin. The shelf no longer calls Kerosene then, and the effects' clean-up has its own guard. The crash is in the version being unloaded, so install this one with the game closed.
- Fitness app names: where the game's text lookup was found is kept in state.ini (and filled in for 1.0.2.1) and checked byte for byte, so Insert no longer freezes the game for over 4 s searching for it.
- Includes 0.50.5's Heavy Steps and cover fixes.

## 0.50.5 (installed 2026-12-21, crashed on the way out of 0.50.4, reverted)
- Heavy Steps: a knock only when a foot is really lifted and lands again while they are going somewhere (over 0.6 m/s), never in cover. Before, any time the feet changed places counted, so feet sliding on the spot (cover, turning, shifting weight) rippled the body.
- Cover: the first seat check happens as soon as they crouch (before the crouch could count as sitting down and shake the body), and cover is held for a second, so rising to peek and ducking back stays cover.

## 0.50.4
- 🔵 Stage Names In Fitness App works under LarpCity: the emulator hooks the start of the game's text function, which the check no longer needs; searched again despite the old "missing" note

## 0.50.3
- 🔵 Hands traced over the skin: place and turn eased (90 ms, 35 ms for pats), measured from the body, so the skin reading no longer snaps them
- 🔵 Cover, found by the mod itself (the game's cover checks never answer in this build): low on foot with no seat under them is a crouch, so no furniture creaks, sticky seat or shelf
- 🔵 A hiccup moves the face: the head jerks up about 4 degrees and settles, the jaw drops about 6 degrees and shuts. Mood and People: Hiccup Now to try it

## Fixes (0.50.2)
- 🔵 Hiccups sampled: four of a woman's for Lucia, four of a man's for Jason (hiccup_mN.wav); button pops sampled (three snaps)
- 🔵 Hands at the hips or back: the elbow well out to the side, at least as far out as back

## Fixes (0.50.1)
- 🔵 Cover is not a seat: crouched behind cover, Furniture Complains, Sticky Seats and the belly as a shelf stay off.
- 🔵 A button pops or a seam rips once per outfit (remembered in mood.ini), until the outfit fits again after losing weight.
- 🔵 A hand on the sore back or a stretch: the elbow stays out to the side, never folded in behind the back.

## Mod Profile (0.50.0)
- 🔵 Under Enabled: Full (everything), Visual Only (body follows the weight, Effects page off), Static Body (always the body at Max, Effects off, no fullness swell)

## Movement and stamina
- 🔵 Walking, running and getting into vehicles slower by stage
- ✅ Jumps, climbs and ladders slower but never lost
- 🔵 Own breath meter, breath bar, midday heat, heat strain, dizziness, aim sway
- 🔵 Slower swimming, less breath underwater
- 🔵 Damage resistance (replaced the health bonus, which the game kept resetting)
- 🔵 Steady Footing, Heavy Hits, Second Wind, Body Check
- 🔵 Bicycles, motorcycles and small cars slower under weight
- ✅ Catch Breath idles you can walk out of; wall leaning and sitting, at random
- ✅ Limp after hard landings; food coma
- 🔵 Momentum, stairs and slopes, getting up with effort, hiccups, full belly weight
- 🔵 Sore feet and back, chafing (slower to heal since 0.38.0)
- 🔵 Stumbles (a missed step, never a fall)
- 🔵 Conditioning, goals, journal, mobility scooter in Tools

## Body and physics
- ✅ Chest, belly and butt physics; thigh and arm jiggle
- ✅ Belly breathing, waddle, heavy posture, impact ripple
- 🔵 Chest breathing (last changed in 0.31.2)
- ✅ Vehicle dip when getting in and out
- ✅ Hair follows the body's lean
- ✅ Weight in kilograms, calories, fullness; belly grows after meals
- 🔵 Where Weight Goes, Gradual Change
- 🔵 Soft Sitting: hips and thighs spread on a seat
- ✅ Skin claps, one for each step (from your video)

## Shapes and clothes
- 🔵 Butt size sliders (upper, side, bottom, back), butt height sliders, hip round
- 🔵 Breast size and roundness; left and right chest separately
- 🔵 Room in Clothes, also for each garment
- 🔵 Double in scenes copies her body; scene and wardrobe jolts reduced
- 🟡 Tight clothes, popped buttons (no visible tear)
- ❌ Tops riding up, waistband slipping (you dropped it)

## Hands and gestures
- ✅ Hands follow the belly, thighs, hips and butt by themselves
- 🔵 Easier wrists, rubbing the side of the belly
- 🔵 Pat, tug, stretch, hand on the sore back, arm carriage, gaze
- 🔵 Hands press into the belly and drag the skin (made stronger in 0.47.0)

## Collisions
- 🔵 Belly on the lap, arms at the sides, chest on the belly, thighs together
- ✅ Belly against walls: you saw it work in 0.51.0 (tables and counters not confirmed)
- 🔵 Seats and walls behind, lying down, steering wheel, people, belly folds (the log shows them pressing)

## Physics and world ideas (your last picks)
- ❌ 1. Wind and speed tremble (not picked)
- 🔵 2. Water: floating, drifting, bigger splash
- 🔵 3. Laugh, cough and fright wobble (coughs seen in the log; no voice)
- 🔵 4. Doorways: turning sideways (the log shows doorways being found)
- 🟡 5. Furniture complains: a flimsy chair was recognised in the log, but sitting on it was lost again after a second or two (fixed in 0.49.3); a chair breaking by itself is unproven
- 🔵 6. Pushing through crowds (one push in the log)
- 🔵 7. Sticky seats
- 🟡 8. Belly as a shelf: the log shows the item staying within 1 mm in 0.49.1; every belly size since 0.49.2; chairs failed until 0.49.3 (sitting was not recognised), not confirmed yet

## The good side (first list)
- 🔵 1. Body language · 🔵 2. After a meal · 🔵 3. Sitting down
- 🟡 4. Confidence: posture and gaze, no face expressions
- ❌ 5. Glow: no way found to change skin colour
- ⬜ 6. Mirror and photo poses
- 🔵 7. Favourite foods · 🔵 8. Strength of size · 🔵 9. Weight in every movement
- 🟡 10. Comfort spots: the beach does nothing special yet
- 🔵 11. Heat, stairs, tight seats · 🔵 12. Figure
- 🟡 15. Clothes by size: they don't visibly change

## The struggles (second list)
- 🔵 B1. Jokes · 🔵 B2. Stares and snickers · 🔵 B3. Growling stomach · 🔵 B4. Overeating
- 🟡 B5. Sweat, but no red face
- 🔵 B6. Effort · 🔵 B7. Sore feet and back · 🔵 B8. Chafing
- 🟡 B9. Low confidence: no face expressions
- 🔵 B10. Comfort eating
- 🟡 B11. Wardrobe accidents: no torn cloth
- 🟡 B12. Stumbles: no falls
- 🔵 B13. Tight squeezes
- 🔵 B14. Things suffer: vehicles, seats, chairs that can break
- 🔵 B15. Bad sleep · 🔵 B16. Crash diets · 🔵 B17. Health over time · 🔵 B18. Phone messages (as notices)
- ⬜ B19. Friends and crew tease, worry or say the wrong thing
- 🔵 B20. Ups and downs

## Extras
- ✅ Status icons
- 🔵 Text over people's heads, favourite food found by itself, in-game Guide
- 🔵 N1. Gradual Change · 🔵 N3. Outgrown clothes
- 🔵 N2. Soft Shove: covered by Pushing Through Crowds
- ⬜ N4. Stretch and Settle after a long sit
- ❌ Downloaded hiccup and sigh voices (you had them removed)

## Still open
- ❌ Pausing the penalties during missions: cancelled for now, kept in the list (your decision, 2026-12-21)
- ⬜ Friends and crew comments (B19) with Jason's teasing (W11): on hold (your decision, 2026-12-21)
- 🟡 Picked 2026-12-21, in this order: food that matters, menu cleanup, measurements page (W1), belly and breasts falling with gravity, also in a ragdoll (G3)
- ⬜ Mirror and photo poses (6), friends and crew (B19), Stretch and Settle (N4), the beach (10)
- ✅ Running with L3: fixed in 0.71.11 (the held top-speed mark), confirmed in play

## Suggested but not picked
Admirers, Jason and Lucia's reactions, dates, a partner who remembers, more big people in the city, Jason's own journey, milestones, stairs costing breath, slower crouch-walking.

## From the Weight Gaming forum (2026-12-19)
- ⬜ 20 ideas (W1 to W20), none picked yet: see the end of IDEAS.md
- ⬜ 6 looks and physics ideas (G1 to G6), none picked yet; more polygons not possible now: see IDEAS.md
