# Living Large: test checklist

Every feature row the mod saves (204, as of 0.73.56), page by page, with its help text as what to look for. Ticked [x]: confirmed in play, by you or by the log. Since 2026-12-27 the test sheet (Menu features) is where you mark them, with Partly and Fails and your notes; the ticks here follow its Done (126 of 209 on 2026-12-27; 0.73.56 took out 5 rows the sheet marked Fails: Jackets Hide What Is Under and the Breath Bar's four).

**How to prove one from the log (from 0.73.0):** every 10 minutes ViceHook.log gets a line `activity (10 min): Landing Squash 4, Bounce 312 s, ...` with each row that acted, by its name here, and session totals every hour. A row that never shows there after you tried it is the one to look at.

Rows that are only settings for another feature (a timing, a size, a strength) are listed too; tick them with the feature they belong to.

## Main page

- [x] **Enabled**: Off: the game's own body.
- [x] **Mod Profile**: Full: everything on. Visual Only: the body still gains and loses with the weight, but none of the gameplay changes (the Effects page is off). Static Body: the body at Max (Body Shapes) is always shown, whatever the weight, and no gameplay changes either.
- [x] **Hold This Size**: The body stays at the size it is now, with every profile: no weight gained or lost, and the game's nightly change is held. Meals still fill the stomach and show on the belly, and every effect goes on. Tools > Gain One Stage and Lose One Stage still work.

## Body in Motion

*Swing and Breathing*

- [x] **Body Physics**: The belly, breasts and butt swing as the body moves, and the clothes over them too: nothing at the game's own sizes, more with every stage (how much: Body Shapes). Needs Clothes Fit on.
- [x] **Bounce**: Percent. How far belly, breasts and butt swing and bounce, on top of what the stage gives: a lighter stage has less of it. 150: about what High 2 has, at Chubby 4. Needs Body Physics.
- [x] **Physics by Stage**: Percent. How the swing and the step ripples grow from Chubby 1 to Max. 0: in a straight line, so the Chubby stages have little of it. 100: Chubby 4 swings about as far as High 2 did before. 200: more still. Max stays as it is. Needs Body Physics.
- [x] **Lucia: Belly Type**: Percent. Above 0, firm and round: a shorter, quicker swing that stops sooner, less hanging when bent over, a hand sinks in less, and at rest the lower belly sits a little higher and rounder. Below 0, soft and hanging: a slow, wide swing that rolls on, more hanging, a hand sinks deep, and at rest the lower belly sits a little lower. Stuffed, it still goes taut. 0: off. On top of the belly sliders in Body Shapes (Belly Under there stays the same). Needs Body Physics.
- [x] **Jason: Belly Type**: Percent. Above 0, firm and round: a shorter, quicker swing that stops sooner, less hanging when bent over, a hand sinks in less, and at rest the lower belly sits a little higher and rounder. Below 0, soft and hanging: a slow, wide swing that rolls on, more hanging, a hand sinks deep, and at rest the lower belly sits a little lower. Stuffed, it still goes taut. 0: off. On top of the belly sliders in Body Shapes (Belly Under there stays the same). Needs Body Physics.
- [ ] **Falls with Gravity**: Percent. Bent far over, lying down or tumbling after a fall, belly and breasts go where down is: ahead when bent over, to the side on the side, flat and apart on the back, and they come to rest on the ground. 0: off.
- [x] **Impact Ripple**: Percent. Hits, landings and body checks shake the soft body the way they push it. 0: off.
- [x] **Landing Squash**: Percent. Coming down from a jump or a drop, belly, chest and hips are pressed down and wide, then bounce back. 0: off.
- [x] **Soft Upper Arms**: Percent. With an arm raised or held out, its soft underside hangs a little. Needs Body Physics. 0: off.
- [x] **Belly Breathing**: Percent. From Chubby 1 the belly moves with each breath: slow at rest, heaving when out of breath. 0: off.
- [x] **Chest Breathing**: Percent. From Chubby 1 the rib cage rises and widens with each breath, and the clothes over it. 0: off.
- [x] **Waddle**: Percent. The body leans over the leg that carries, in step with the feet; more with every stage, less while running. 0: off.
- [x] **Heavy Posture**: Percent. From High 1 on, leaning back to carry the belly; from Chubby 1, sinking forward when out of breath. 0: off.
- [ ] **Dancing and Shifting**: Percent. Dancing, or going from one leg to the other on the spot: hips, back and belly go with it. Needs Waddle above 0. 0: off.
- [x] **Hair Follows Lean**: The waddle, posture and limp also go into what the game works hair and loose cloth out from. Off: as in 0.31.0.
- [ ] **Double Chin Looking Down**: Looking down pushes up a double chin, more with every stage. Off: the chin only goes by the stage.
- [ ] **Constant Hurt Look**: Percent, from High 1 on. Above 0 the character looks hurt all the time while standing and walking, more with weight. It has nothing to do with the limp. 0: off. Needs Heavy Gait on.
- [ ] **Still in Photo Mode**: While the game's time stands (photo mode, pause) breathing, jiggle and every other movement of this mod stand still too. Off: they go on.

*What Touches What*

- [ ] **Soft Touch**: Percent. Belly, hips and butt give way under a hand that lies on them, swell around it and spring back. Softer with every stage. Needs Hands Follow the Body. Belly Type (Body in Motion) goes on top of this. 0: off.
- [ ] **Arms at the Sides**: Percent. An arm that lies against the waist or the side of the belly presses in, and its own soft part flattens. 0: off.
- [ ] **Arms Against the Chest**: Percent. Upper arms, forearms and hands press breasts aside and a little flatter instead of going through them: arms crossed, on the phone, holding something, at the wheel. 0: off.
- [ ] **Chest on the Belly**: Percent. Breasts rest on a belly that reaches up to them instead of sinking into it. They also stay out of counters, tables and walls: leaning over one they lie on it. 0: off.
- [ ] **Belly Folds**: Percent. A crease over the belly, with a roll above and below it, when they sit or bend. 0: off.
- [x] **Thighs Together**: Percent. Thick thighs press each other out as they pass with every step. 0: off.
- [x] **Arms Avoid Hips**: Each arm is pushed softly off its own hip, butt and thigh when they come too close. How close they may come: Body Shapes. Needs Clothes Fit on.
- [ ] **Belly Against Things**: Percent. Close in front of a wall, a counter or a table the belly is pressed flat and wide instead of going through. Not with a weapon or phone in the hand. 0: off.
- [x] **Belly Reaches Walls**: Walking slowly up to a wall, a counter or a table, the body may get as near as the belly allows, so that it really touches. Off: the game's own distance. How deep: Belly Against Things.
- [ ] **Brushing Past People**: Percent. The belly and sides give way where somebody stands against them. 0: off.

*Sitting and Lying*

- [x] **Soft Sitting**: Percent. On a seat hips, butt and thighs are pressed flat and wide; they wobble until they settle, and again with every bump, bend and brake in a vehicle. 0: off.
- [ ] **Belly on the Lap**: Percent. Sitting, the belly rests on the thighs instead of sinking into them: lifted, flattened from below, pushed ahead and wide. The larger it is the more. Needs Body Physics for the belly. 0: off.
- [ ] **Seats and Walls Behind**: Percent. Back, hips and butt are pressed flat by a seat's back, armrests, and walls they lean on or stand against. 0: off.
- [x] **Lying Down**: Percent. On the ground or a bed the side they lie on flattens, and belly and hips settle to the sides. 0: off.
- [ ] **Belly on the Wheel**: Percent. At the wheel of a car a belly that reaches it is pressed in by its lower edge. 0: off.

*Hands and Gaze*

- [ ] **Gestures**: Standing still with empty hands: a hand on the belly, a pat after a meal, tugging the top down, a stretch. 100: about every half minute. 0: off.
- [ ] **Arm Carriage**: Walking with wide hips: elbows a little bent, wrists lifted, the backs of the hands to the front. 0: the game's own arms.
- [ ] **Gaze**: They look down when low, away from mean people, and at kind ones. 0: off.
- [x] **Hands Follow the Body**: Hands find the belly, hips, butt and back as they are now, whatever the size: palm, fingers and arm are laid on them.
- [ ] **Belly as a Shelf**: Sitting for a while on a bench, a chair or in a car, with empty hands: a drink, a snack or the phone comes to stand on the belly, with a sip now and then. It falls if they get up with it or crash. 100: about every two minutes. 0: off.
- [x] **On the Belly**: What Belly as a Shelf puts there.
- [x] **Shelf: Least Lean Back**: Belly as a Shelf only happens leaning back at least this far; sitting up, the hand takes it away. Turn on Show Lean Angle to find the number for a seat.

## Clothes

- [x] **Clothes Fit**: Clothes fitted per garment (Clothes page), shoulders and arms further out as the stage grows (how much: Body Shapes). From Chubby 1 on.

*Chest and Hips*

- [x] **Chest Shape Under Tops**: How much of the mod's own chest shape (Breast Size, Roundness, Upper and Bottom, Left and Right) shows while a top or dress is worn. Lower: the clothes fit closer. Higher: fuller, but tops clip or stand off.
- [x] **Breast Slider Strength**: How much the breast sliders in Body Shapes do (Fat, Size, Roundness, Height, Spacing, Upper and Bottom, Left and Right), most of all at the early stages. 100: as before 0.56.
- [x] **Clothes Follow Chest**: How far clothes go out with the mod's chest shape. Lower it when they float off the skin, raise it when skin shows through.
- [x] **Clothes Follow Hips**: The same for the hips and the butt.
- [x] **Clothes Cover Belly**: Clothes below and over the front of the belly (trousers' waist, a top's hem) are kept outside its skin at every stage: how far out they sit there, against how far the skin has come out. 100: as far, and a little more. Raise it when the belly still comes through, lower it when they stand off. 0: off.
- [x] **Clothes Follow Belly Swing**: How far the clothes over the belly go with its swing, as the skin below them goes. Raise it when the belly comes through a waistband or a hem as she walks or runs; lower it when they stand off. 0: they don't swing.
- [x] **Clothes Room Behind**: Centimetres of room between the butt and the clothes over it, at Max; half at the first stages. All of it for dresses, skirts and robes, less for tops and trousers. More if skin comes through, less if clothes stand off. Needs Body Physics.

*Cloth and Jackets*

- [x] **Cloth Follows Body**: How far simulated cloth (a robe's or a dress's loose lower part) is pushed out behind the butt. The game works that cloth out from its own copies of the animation, which never got the mod's shape, so the butt came through. This pushes the clothes' bones behind the butt straight back in those copies, and gives them the butt's own bones as the mod has them. 100: as far as the butt's skin has come out. 200: twice that. The butt only; the legs' cloth is left as the game has it. 0: off, and the game's own copies come back the next frame.
- [x] **Cloth Room From Butt**: Room between the butt and simulated cloth behind it (a robe's or a dress's loose lower part), on top of Cloth Follows Body: the cloth is held this much further out, so the two don't touch and the butt comes through less. Works only while Cloth Follows Body is above 0; the whole push stays at most 15 cm. About 1 cm is a good start; more if skin still shows through, less if the cloth stands off. 0: off.
- [x] **Cloth Follows Belly**: How far simulated cloth in front of the belly (a hoodie's or a jacket's hem) is pushed out over it. The game works that cloth out from its own copies of the animation, which never got the mod's shape, so the belly came through. This pushes the worn clothes' bones in front of the belly out in those copies, along the skin's way out. 100: as far as the belly's skin has come out. 200: twice that. 0: off.
- [x] **Cloth Room From Belly**: Room between the belly and simulated cloth over it (a hoodie's or a jacket's hem), on top of Cloth Follows Belly: the hem is held this much further out along the skin's way out, as she stands and as the belly swings, so the two don't touch and the belly clips through less. Works only while Cloth Follows Belly is above 0; the whole push stays at most 20 cm. About 1 cm is a good start; up to 2 cm if the belly still shows through as she moves, less if the hem stands off. 0: off.
- [x] **Belly Shape in Cloth**: Lets simulated cloth in front of the belly (a hoodie's or a jacket's hem) follow the belly's shape and swing. The game works that cloth out from its own copies of the animation; this writes into them what the mod does to the belly's own bones and to the clothes' bones in front of the belly and the waist: where each is and how it is turned, as 0.73.13 did, but for the belly alone (never the legs, the butt or the chest). 100: all of it. 200: twice as far. If the cloth stutters, lower it. 0: off.
- [x] **Top Shape in Cloth**: Lets the simulated cloth of a jacket, a hoodie or a top (an open front, the hood, the shoulders, the sleeves) follow its own bones as the mod moves them: Room in Clothes rows and the clothes following her shape. Those bones carry solid parts too; without this the solid part moves and the cloth hung beside it stays where the game has it, a sharp step between the two. This writes into the game's copies of the animation what the mod does to the clothes' own bones above the waist (the chest, the upper back, the shoulders, the neck, the armpits, the arms): where each is and how it is turned. Never the waist, the hips or the legs (Belly Shape in Cloth and Cloth Follows Body have those). 100: all of it. 200: twice as far. If the cloth stutters or flaps, lower it. 0: off.
- [x] **Clothes Move Together**: How much the rest of a jacket or top goes along where a slider moves one part of it: chest, sides, shoulders, belly. 0: only that part, as it was.
- [x] **Clothes Region Size**: How far around that part they go along, less and less.
- [ ] **Cloth Stretch**: A top spans from one breast to the other and hangs below them, as cloth does, instead of lying close in between. Tops, dresses and jackets; not bras and swimwear.
- [ ] **Cloth Stretch Between**: 0: as it was. 100: straight across. Above: a little further out than that.
- [ ] **Cloth Stretch Below**: How much the cloth hangs from the breasts to the belly. 0: close to the body, as it was. 100: straight down to it.
- [x] **Jacket Edges Follow Chest**: The edges of an open jacket and what lies between the breasts go out with the chest. Only over another top. Below 0: the other way. 0: as before 0.59.

## Scale

- [x] **Calories and Weight**: On: what they eat and do changes their weight and size as the day goes on. Off: one stage a night at most, by the game's rule, as before 0.32.

*Measurements*

- [ ] **Mirror Check at Home**: Once a game day, at home and standing still for a while, from Chubby 1: a look in the mirror by itself.

*How Fast*

- [x] **Gain Speed**: Percent. 100: 300 kcal more than the day uses are 1 kg. 0: no gain.
- [x] **Loss Speed**: Percent. 100: 1000 kcal fewer than the day uses are 1 kg. 0: no loss. A meal first pays back what the day was short, at this rate.
- [x] **Fullness per Bite**: Percent. How much each bite fills the stomach; its calories stay the same. 100: as before 0.71.14 (filling up took many items, and all their calories). 200: full on half as many, with half the calories. Needs Calories and Weight on.
- [x] **Meal Size**: Percent. How many calories food and drink have (how much they fill: Fullness per Bite).
- [x] **Full Belly**: Percent. From Chubby 1 a full stomach adds to Belly Fat and Belly Roundness (100: 35 and 45 at 100, more past it) and it goes back as it empties. 0: off.
- [x] **Stretches After**: How often they have to be stuffed until the stomach holds 10 more. 0: it never stretches.
- [x] **Most Stretch**: How far over 100 it may go. The most Full Belly adds to Belly Fat and Belly Roundness grows with it.
- [x] **Count Every Meal**: The game's calorie balance stops at 125 and shows no more meals then. On: it is kept a little lower (104, still an excess for the game), so every meal counts. Off: the balance is left alone.

*Where the Weight Goes*

- [x] **Figure Strength**: How much of it. 0: off.
- [ ] **Gradual Change**: From Chubby 1 on the body grows and shrinks with the scale a little at a time, also between two sizes. Off: in steps, one size to the next. Needs Calories and Weight.
- [x] **Game's Own Weight Off**: On: only the mod's weight counts. The game's calorie balance is kept in the middle (40 to 60 of its 100, back to 50), so the game never warns of a gain or a loss, nor changes the body at night; every meal is still counted. Off: the game's balance is left to it (with Count Every Meal as set).

## Food

*Prices and Calories*

- [x] **Food Prices**: All food and drink, in shops, at counters, machines and tables. 100%: the game's own prices, untouched.
- [x] **Calories by Item**: Every food and drink has its own calories (foods.ini in the mod's folder: change them there). Off: by the game's own points, as before. Needs Calories and Weight.

*Shops*

- [x] **Regulars**: Five visits to one place or chain: 5% off there. Fifteen: 10%. Thirty: 15%. A week of game days without a visit loses a step. One visit counts in three hours. 0: off.
- [ ] **Appetite Tax**: The first four things bought in a day are free of it; from then on each makes all food 5% dearer, up to 50%, until midnight. Water never counts. 0: off.
- [ ] **Dear Districts**: Ocean Beach and Capri 30% dearer, the airport 40%, the better parts of the city 15%; small towns 10% cheaper, the country 20%. 0: the same everywhere.
- [ ] **Special of the Day**: One taste is this much cheaper each day, told in the morning. 0: off.
- [ ] **Healthy Costs More**: Fresh food and juice 30% dearer, fried, sweet and fizzy 10% cheaper. 0: off.

*Perks*

- [ ] **Perks**: Good and bad sides earned by how they eat and live; each says how to get it and how it goes. Off: none of them.

*What It Does*

- [x] **Cravings**: How often they want something; sooner when low or dieting hard. Giving in lifts the mood. Needs Calories and Weight. 0: off.
- [ ] **Crash Diet**: Far too little food for a day or more: running on empty, grumpy, slower and hungrier; weight comes off slower and comes back faster. Needs Calories and Weight. 0: off.
- [x] **Food Coma**: After a big meal (eating seen, or Tools > Big Meal): sway, slower, no sprinting for a while; longer the heavier.
- [x] **Food Coma Stagger**: Percent. Low: a light sway; high: reeling like a drunk. The game's walk changes in steps (tipsy, slightly drunk, drunk, smashed), so small changes may not show. Use Tools > Big Meal and change it while it lasts.
- [ ] **Full Belly Weight**: Percent. From half full on, a full belly is carried: leaning back, a wider and slower walk, shorter breaths, and the belly itself is firmer until it is digested. Needs Calories and Weight. 0: off.
- [x] **Hiccups**: Percent. After eating until quite full: hiccups for a minute, and slower steps. Needs Calories and Weight. 0: off.
- [x] **Burps**: One after eating a lot; the next only after the stomach has emptied a good part and they eat a lot again. How loud: Body Sounds. Needs Calories and Weight.
- [x] **Pleasantly Full**: Comfortably full (about a third to three quarters): the mood lifts slowly and breath comes back a little faster (8 % at 100). It comes and goes over half a minute or so. Nearly empty or stuffed: nothing. Needs Calories and Weight. 0: off.

## Effects

- [x] **Effects**: Off: none of this page, and none of the moving body the weight brings elsewhere either: belly and chest breathing, waddle and posture, gestures and gaze, skin sounds, catching breath, mood and strangers, furniture, crowds and vehicle dips, the belly as a shelf. The body's size and the clothes fit stay. Only with Mod Profile Full.
- [x] **Strength**: Percent, for both characters, of the slowdowns and buffs effects.ini gives. Each character's Difficulty and Strength below are multiplied with it. Not for Small Cars and Motorcycles Under Weight, which have their own.

*Each Character*

- [x] **Lucia: Difficulty**: All of this character's effects at once: Casual half, Realistic as effects.ini gives them, Hardcore 1.6 times (difficulty.* in effects.ini).
- [x] **Jason: Difficulty**: All of this character's effects at once: Casual half, Realistic as effects.ini gives them, Hardcore 1.6 times (difficulty.* in effects.ini).
- [x] **Lucia: Strength**: This character's effects, percent, on top of Strength and Difficulty.
- [x] **Jason: Strength**: This character's effects, percent, on top of Strength and Difficulty.
- [ ] **Conditioning Eases Debuffs**: The fitter (Goals and Journal > Conditioning, 0-100), the smaller the debuffs and the larger the buffs: at 100, debuffs -40 % and buffs +25 %.
- [x] **Companion**: The other character, when around, walks and runs slower at their own stage.

*Slower on Foot*

- [x] **Movement**: Walking, running and getting into vehicles slower.
- [ ] **Momentum**: Percent. The weight comes after: the torso hangs back as they set off, goes on as they stop, swings out of turns and settles slowly; a hard stop from a run is caught with a second lurch. A slightly slower start. 0: off.
- [ ] **Stairs and Slopes**: Percent. Up: slow, short of breath, bent into it, heaved over each step, hands on the thighs. Down: careful, leaning back, dropping onto each step. 0: off.
- [ ] **Climbing and Falls**: Jumps, climbs, vaults and ladders slower, down to a crawl at Max, and they cost breath; tall walls out of reach from High 1 (fences and ledges still work); hard landings hurt from lower and leave you limping.
- [ ] **Tall Walls Out of Reach**: From High 1, climbs higher than 3 m (1.8 m at Max) are given up; fences and ledges still work. Needs Climbing and Falls. Off: every climb the game allows.
- [ ] **Getting Up**: Percent. Getting up from a seat or the ground, and after a climb: a heave, a slow first step, a few heavy breaths. 0: off.
- [x] **Stumbles**: Running on with hardly any breath left, they may miss a step. They never fall. 0: off.

*Breath and Heat*

- [x] **Stamina and Breath**: Stamina drains faster and refills slower; out of breath sooner, then no sprinting for a while (a walk first from High 1).
- [x] **Midday Heat**: Breath and stamina go faster in the middle of the day.
- [ ] **Shade Cools**: In the shade or indoors the midday heat doesn't count. Needs Midday Heat on.
- [x] **Heat Strain**: From High 1, running long in the midday heat makes them too hot to hurry: a few seconds of walking only, to cool off. Needs Midday Heat on.
- [x] **Sweat**: Visible sweat after effort and in the midday heat.
- [x] **Sweat Buildup**: Percent. How fast sweat comes with effort and heat; how much there can be stays the same. 100: all of it in about 3 seconds. 10: about half a minute of steady effort. 0: no new sweat. Needs Sweat on.
- [x] **Soaked Through**: Long sweat soaks the clothes: it stays after the effort, chafes and strains seams sooner, wears the mood, draws remarks, and long soaked without a drink, breath comes back slower. Dries indoors or in a car fastest; a swim or rain rinses it, a drink cools. Needs Sweat. 0: off.
- [x] **Camera Effects**: A gentle camera sway while running or walking out of breath (from Chubby 3), aim sway after running, dizzy when winded.

*Water and Wheels*

- [ ] **Swimming**: Slower in the water, and a shorter breath underwater.
- [ ] **Bicycles**: Bicycles slower (which: bike.models in effects.ini).
- [ ] **Motorcycles Under Weight**: Motorcycles and scooters reach less speed under a heavy rider: 15 % less at Max. Needs Bicycles on. 0: off.
- [ ] **Small Cars Under Weight**: Small cars lose some speed under a heavy driver, more uphill. Needs Movement on. 0: off.

*Stronger*

- [ ] **Health**: Two sides in one switch. Harder: health refills slower, half as fast at Max (never under a tenth). Stronger: part of each hit taken back, 30 % at Max. Off: neither.
- [ ] **Steady Footing**: Not knocked down by bumps (Chubby 1), objects (High 1) and punches (High 3).
- [ ] **Heavy Hits**: Punches and melee hits do more damage.
- [ ] **Second Wind**: After about 30 s of sprinting (or swimming), breath comes back to 40 % used and the debuffs are halved for a minute; the next one 5 minutes after that at the earliest. Off: never.
- [x] **Body Check**: From High 1, sprinting into people knocks them over.

## Rest and Aches

*Steps and Sounds*

- [x] **Heavy Steps**: Percent. Every foot that comes down sends a ripple through the body: small walking, larger running. Needs Impact Ripple above 0. 0: off.
- [x] **Skin Sounds**: Percent. How loud the skin claps, once for each foot that lands: soft when walking, clear when running, louder with every stage, duller under clothes, louder with sweat. 0: off.
- [ ] **Loud Sneaking**: Percent. Crouched and moving, heavy steps and breath give them away: louder skin claps, more panting when winded, and somebody standing near turns to look. More with every stage and the less breath is left. The game has no way to make them louder to its guards, so nobody is alerted by it. 0: off.
- [x] **Step Timing**: Milliseconds. How long before the foot lands the clap is asked for, as Windows needs a moment to start it. Claps late: higher. Claps early: lower.
- [x] **Step Rumble**: Percent. The controller feels the steps while running and on stairs. 0: off.
- [ ] **Heavy Gait**: A limp after a hard landing (Limp Strength) and, if you want it, a hurt look all the time from High 1 (Constant Hurt Look).
- [ ] **Panting Sound**: A breath sound while out of breath: the game's voice lines have no known names, so pick one by ear (each value plays when chosen). 0: none.
- [ ] **Effort Sound**: A sound as they heave themselves up. Pick it by ear (each value plays when chosen). 0: none.
- [x] **Body Sounds**: How loud: a growling stomach, hiccups, a burp, a sigh after a good meal, a button. 0: none.
- [ ] **Laughs and Coughs**: The belly shakes with a laugh, a cough or a fright (a car just missing them), and a little as they speak. 0: off.

*Resting*

- [x] **Catch Breath**: From Chubby 1, out of breath and standing still: a resting idle, a different one each time, until breath is back, which counts as rest. Walk off at any moment.
- [x] **Ground Rests**: Catch Breath now and then sits or (High 4 on) lies down on the ground, never in a fight, when there is a long rest ahead. Off: standing only.
- [ ] **Rest Spots**: Sitting on a bench or chair brings breath back three times faster and dries the sweat.
- [ ] **Comfort Spots**: Sitting down on foot (benches, sofas, chairs) eases sore feet faster and lifts the mood. 0: off.
- [x] **Tired of Standing**: Percent. After a minute or two on the spot (sooner the heavier) they shift from leg to leg further and further, sink forward, breathe harder, put hands to the back and sigh, and the feet get sore, until they sit or lean. The movement needs Waddle above 0. 0: off.
- [x] **Wall Leaning**: Out of breath near a flat wall, they lean on it instead of the other idles. Walk off at any time. Needs Catch Breath. Try it: Tools > Lean on Wall.
- [ ] **Lean When Idle**: Seconds of standing still beside a wall after which they lean on it though not out of breath. 0: never.
- [x] **Wall Distance**: Metres from the wall to the middle of the body. Less if they lean on air, more if they sink into it.

*Aches*

- [x] **Sore Feet and Back**: Percent. Jogging, running and standing long make feet and back sore (walking doesn't): a slow hobble, bent, a hand on the back. A seat eases it over some minutes, but only sleep takes all of it. More also builds it up faster. 0: off.
- [x] **Chafing**: Percent. Walking rubs the thighs, about three times as fast when hot or sweaty: legs apart, a slow waddle. Rest eases it slowly, a swim quickly, sleep all of it. More also builds it up faster. 0: off.
- [ ] **Limp Strength**: Percent. How strong the limp after a hard landing is: the lean and the uneven steps. 0: none (a few seconds of walking only stay). Needs Heavy Gait on.

## Mood

- [ ] **Lucia: Feelings About Gaining**: Loves It: a gain on the scale and a bigger size lift the mood, jokes sting less, kind words more, tight clothes bother less, the mirror is kinder. Self-Conscious: the other way round. Mixed: a gain feels good on a good day, bad on a bad one.
- [ ] **Jason: Feelings About Gaining**: Loves It: a gain on the scale and a bigger size lift the mood, jokes sting less, kind words more, tight clothes bother less, the mirror is kinder. Self-Conscious: the other way round. Mixed: a gain feels good on a good day, bad on a bad one.
- [ ] **Mood Shows**: Low: slumped, a little slower, breath comes back slower. High: upright, breath comes back faster. 0: off.
- [x] **Health Over Time**: Being out of shape (the heart icon; the Mood page says how much) makes breath run out sooner and, after hard effort, brings a short puffed-out spell. 0: off.
- [x] **Bad Nights**: How much sleep matters: each night gets a quality (see Last Night). A good one helps the next day, a bad one drags it; both fade by evening. 0: off.
- [x] **Getting Used to It**: They remember the size they are used to, and it slowly follows the real one: about three game days (sooner above 100). A whole size or more away from it, they notice once and feel about it as Feelings About Gaining say; while a gain is new, jokes sting a self-conscious one a little more. 0: off.

*Strangers*

- [ ] **How Often**: 100: about once a minute or two in a busy street. 0: never.
- [ ] **Jokes**: Strangers make fun of their size; also when out of breath, eating or sitting. 0: none.
- [ ] **Kind Words**: Strangers say something nice; more in a new outfit and a good mood. 0: none.
- [ ] **Stares**: People who stand about turn to look. 0: none.
- [ ] **Step Aside**: People who stand in the way make a show of stepping aside. 0: none.
- [ ] **Messages**: A message now and then, mean or kind, as a notice. 0: none.
- [x] **Lines as Game Subtitles**: What strangers say shows in the game's own subtitles, the speaker first (Stranger, Passer-by). Off: drawn over the speaker's head, as before. Also off when this ViceHook has no subtitle function.

## Around Town

*Furniture*

- [ ] **Furniture Complains**: Seats creak as they sit down, more often the heavier they are, and again as they get up; a loose chair is pushed back and scrapes over the floor. A seat about to give way groans first, for about five seconds, with a line on the screen: get up in time and it holds. Flimsy ones give way most, benches least. At home seats make no sound and never break. 0: off.
- [ ] **Seats That Break**: Which seats Furniture Complains may break, outside the home. Never anything else.
- [ ] **Sticky Seats**: Hot or sweaty, after a while on a seat (sooner when soaked through): sweaty skin clings to it as they get up and peels off with a sound, and the first steps are a little slower. Not about fitting: see Tight Seats. 0: off.

*Vehicles*

- [ ] **Tight Seats**: Small, low cars pinch: a slower way in and out with a few heaves, creaking seats, hardly any rest while sitting in one. They get used to a model after some rides. Never in a fight or a chase. 0: off.
- [x] **Vehicle Dip**: Percent. Cars and bikes dip once at your seat as you get in, and a little as you get out; nothing while driving. 0: off.
- [x] **Dip Timing**: Seconds from reaching the vehicle, getting in, to the dip. If they sit down sooner, it comes then.

*Tight Places*

- [x] **Narrow Gaps**: Between two walls closer than the body is wide they squeeze through slowly; they never get stuck. 0: off.
- [x] **Doorways**: Wide hips and a narrow frame: they turn sideways before it, hips and all, belly and hips brush along it, and turn back behind it. Hardly slower, never in a fight or a chase. 0: off.
- [x] **Pushing Through Crowds**: Whoever stands or walks in the way is pushed aside, and says so; a little slower for a moment. Never in a fight. 0: off.
- [ ] **Floating in Water**: Belly, chest and hips rise and drift slowly in the water, and jumping in makes a bigger splash. 0: off.

*Tight Clothes*

- [x] **Tight Clothes**: Each outfit remembers the weight it was new at. Outgrown: less breath and a lower mood; the rows below make it felt in play. Needs Calories and Weight. 0: off (and all of those).
- [x] **Seam Strain**: A tight outfit strains with what pulls at it: sitting down, getting up, sprinting, climbing, crouching, landing, a full stomach, soaked cloth. Rest and walking ease it. Past 60 % a button may go, at 100 % a seam rips and the outfit stays open until it fits again. Other clothes start fresh. 0: a button now and then after a stumble, as before.
- [x] **Tight Fit Holds Back**: In a tight outfit, climbing, vaulting, jumping, crouching and the first steps of a sprint are a little slower (12 % at most at 100). Never stopped. A burst outfit lets go. 0: off.
- [ ] **Tight Clothes in the Heat**: At midday a tight outfit brings more sweat and heat strain. A burst one half as much. Needs Midday Heat. 0: off.
- [ ] **Tight Clothes on Seats**: In a tight outfit, getting in and out of a car is slower, a seat eases sore feet less, and sitting strains the seams. 0: off.

## City

- [x] **People**: Percent. How many of the adults around get a weight and a figure of their own, on top of the body the game gave them. The rest stay as they are. 0: off, and everybody has their own body back.
- [x] **Who**: Whose weight changes. The others have their own body back. Body Physics below goes by weight alone, for everyone.
- [x] **Heaviest**: Percent of the body at Max. How heavy the heaviest of them can be. Most are well below it, a few come close. Over 100: past the body at Max, 200 twice as far from their own body (0.73.51).

*Physics*

- [x] **Body Physics for People**: Belly, chest, butt and thighs of heavier people close to you swing as they move, by how heavy they are. Off: no work at all for it.
- [x] **Physics Zone**: Metres. Only people this close to you, and never more than the 12 nearest of them.

## Lifestyle

- [ ] **Workouts**: Off: effort only burns; no workouts, afterburn, hunger or streaks.
- [ ] **Build Conditioning**: Off: conditioning stays where it is.
- [ ] **Metabolism**: Only with Calories and Weight off. Off: the day's burn changes nothing.

*Goal*

- [x] **Goal**: One goal at a time; a notice when it is reached. Distance and sprint goals start again each day.
- [x] **Goal Stage**: For Reach a Stage.
- [x] **Goal Distance**: For Distance Today: on foot.
- [x] **Goal Sprint**: For Sprint Today.
- [x] **Goal Conditioning**: For Conditioning.

## Status Icons

- [x] **Stage Names In Fitness App**: The Fitness app's Body Fat line and the pause menu's show the stage (e.g. Chubby 2) instead of the game's level.
- [ ] **Fitness App Details**: Under Body Fat in the Fitness app: weight, how full, conditioning, mood and today's calories. Needs Stage Names In Fitness App.
- [x] **Tier Notices**: A short notice when the effects move up or down a tier (Chubby, High, Max).

*Notices and Tips*

- [x] **On-Screen Tips**: Short tips, once each, the first time something happens: what helps and where its setting is. Off: none.
- [x] **Minutes Between Tips**: The least time between two tips.
- [x] **Notices in the Game's Feed**: The mod's lines show in the game's notices at the side. Off: in Kerosene's box. Menu answers always use Kerosene.
- [x] **Notice Seconds**: How long a notice stays up. Tips stay 9 s.
- [x] **Name in Colour**: "Living Large" in yellow at the start of each notice. Off: plain.

*Status Icons*

- [x] **Show**: Main ones: weight, food and mood. The others come up when they matter: yellow, orange, then red.
- [x] **Names**: The words beside the pictures. On a change: for some seconds.
- [x] **Numbers**: Kilograms and percent beside the pictures.
- [x] **Across**: Where they start, from the left edge (share of the screen). Right of the middle the words go to the left.
- [x] **Down**: How far down the first one is (share of the screen).
- [x] **Size**: How large.

## Tools

- [ ] **Playthrough**: Which playthrough is played. Each save carries the number of the one it was made in (the saves from before 0.73.55: 1), and loading a save makes its number the one played. After a new game with no save loaded it says so.
- [ ] **Start a New Playthrough**: For a new game: both at the game's own level with no stages added, day 1, an empty stomach, a fresh mood, no perks, restaurant visits, outfits, rides or foods yet. Settings stay. Nothing is deleted: loading a save of the earlier playthrough brings it back. Press twice within 10 seconds.

*Experimental*

- [ ] **Free Look in Scenes**: Experimental. While the game plays a scene with the character (the shower at home locks the camera), the look controls are let free every frame, so the mouse or right stick may turn the view. No camera is made or changed; if the scene has a camera of its own, nothing happens. Each scene says in the log which camera it shows. Off: as the game has it.

## Room in Clothes

- [x] **Body Under Clothes**: Each garment tells the game which areas of the skin not to draw under it. With this on, the game draws her body under what she wears, for the upper body, the legs or both: those masks are cleared for what the played character wears, from the start and whenever her clothes change, and her look is built again so it shows at once (Tools > Build Her Again). A garment with Keep Its Skin Mask on (below) keeps the skin under it hidden. Off: hidden, as the game has it. Rests while Enabled is off. Saved.
