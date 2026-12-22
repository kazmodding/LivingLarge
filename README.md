# Heavy Weight

An addon for [Kerosene](https://kerosene.gg): GTA VI, Xbox Series build 1.0.2.1, story mode, offline only.

<p>
  <img src="screenshots/lucia-on-the-couch.jpg" height="300" alt="Lucia on the couch">
  <img src="screenshots/jason.jpg" height="300" alt="Jason in an open shirt">
  <img src="screenshots/lucia-at-the-store.jpg" height="300" alt="Lucia eating a snack at the store">
</p>

The game has four body fat levels. This adds ten more on top for Lucia and Jason: Chubby 1-4, High 1-5 and Max.
Eat too much and sleep, and they go on gaining; train and eat less, and they lose it again, one stage a night.

## What it does

- Body, face and clothes follow the stage, for the one you play, the companion, the wardrobe and the pause menu.
- A body editor in the menu, with ready-made bodies: Apple, Hourglass and Pear for Lucia, one for Jason.
- Belly physics, arms that rest against the hips instead of going through them, and fit settings for each garment.
- Muscle shows on top of the fat, as the game has it for your level.
- The Fitness app and the pause menu show the stage's name; the pause menu shows a weight to match.
- Stages are kept per save slot.
- **Effects** (0.28.0, reworked in 0.28.1 and 0.28.2): the weight changes how they move. Debuffs and buffs grow from Chubby 1 to Max; see below.
- **Lifestyle** (0.29.0): conditioning built by training, the day's activity burn against weight gain, goals and a journal; see below.

## You need

- Kerosene 0.10.0 or newer with its ViceHook: https://kerosene.gg
- Game build 1.0.2.1. Made and tested under Vodka. Other layers (larp and its forks, VIctory, darner..) are untested;
  where the layer differs, faces keep the game's own shape.

## Install

1. Close the game. Back up your saves.
2. Download the zip from Releases and copy what is in its "mods" folder into your own "mods" folder, the one that has Kerosene.asi in it.

   ![Copy the Kerosene folder and HeavyWeight.asi from the zip into your mods folder](screenshots/install.png)

3. Start the game, open Kerosene's menu: Addons > Heavy Weight.
   Belly Physics, Arms Avoid Hips, Clothes Fit and the stage names can be switched off there.

Don't use Kerosene's own Wardrobe > Body Shape for Jason and Lucia at the same time: both want to shape the same body.

### Updating from 0.25

Lucia and Jason keep the bodies from the old lucia_fat_max.ini and jason_fat_max.ini as long as those files are there. For the new ones, use
Body Shapes > Load a Default, or delete the old files. lucia_fat_medium.ini is no longer used.

## Mod Profile

Main page, under Enabled. **Full**: everything on. **Visual Only**: the body still gains and loses with the weight (shape, face, fullness, clothes fit, body
physics), but none of the gameplay changes: the whole Effects page is off (speed, breath, climbing, damage, idles, moods, squeezes...). **Static Body**: the
body at Max (Body Shapes) is always shown, whatever the weight, without the fullness swell, and no gameplay changes either. The weight is still counted
underneath, so going back to Full or Visual Only shows the real stage again.

## Effects

Addons > Heavy Weight > Effects. The game's own four levels change nothing; from Chubby 1 on every stage adds a tenth of each
effect, up to the whole of it at Max. Conditioning (Lifestyle) makes the debuffs smaller and the buffs larger. Each group has its own
switch, Strength scales them all, each character has a Difficulty (Casual, Realistic, Hardcore) and a Strength of their own under
Profiles, and Test Stage tries another stage's effects without changing the body. The numbers are in `effects.ini` (made on first start).

| Group | What it does |
|---|---|
| Movement | Walking (-10% at Max), running (-30%) and getting into vehicles (-65%) slower |
| Stamina and Breath | One meter with the game's stamina, which drains up to 2.2x faster and refills slower. 60 s of sprinting at Chubby 1, 12 s at Max; empty, no sprinting until it's back under 40%, and from High 1 a 2-5 s walk first |
| Climbing and Falls | Jumps (-40% at Max), climbs, vaults and ladders (-60 to -65%) slower, never stuck: a move that gains no height for 1.5 s finishes at full speed; they cost breath; from High 1 tall walls are out of reach (3 m, down to 1.8 m at Max), fences and ledges always work; a landing hurts from 5 m at Chubby 1, from 1.5 m at Max, and leaves you limping |
| Swimming | Slower in the water, a shorter breath underwater |
| Health | Health refills slower; **buff:** damage resistance, 30% of each hit taken back at Max |
| Camera Effects | A gentle sway while running or walking out of breath (from Chubby 3), aim sway after running, dizzy when winded |
| Sweat | Shows after effort and in the midday heat |
| Bicycles | Up to 25% slower (`bike.models`) |
| Midday Heat | 11:00-17:00: breath and stamina go up to 50% faster |
| **Steady Footing** | Not knocked down by bumps (Chubby 1), objects (High 1), punches (High 3) |
| **Heavy Hits** | Melee up to 40% harder |
| **Second Wind** | After 30 s of effort, the debuffs are halved for a minute (then not for 5 minutes) |
| **Body Check** | From High 1, sprinting into people knocks them over |
| Heat Strain | From High 1, 20 s of running in the midday heat brings a 4 s dizzy spell (walk only) |
| Rest Spots | Sitting on a bench or chair, or in a vehicle (not pedalling a bicycle): breath back 3x faster, sweat dries faster |
| Breath Bar | A small bar on screen while breath is used, below the game's stamina bar (Breath Bar rows to move it) |
| Catch Breath | From Chubby 1, out of breath and standing still: a resting idle until breath is back (it counts as rest), a different one each time: exhausted or ill; then it plays to its end; walk off at any moment |
| Ground Rests | Catch Breath sits or (High 4 on) lies down on the ground now and then, when there is a long rest ahead; never in a fight |
| Belly Breathing, Chest Breathing | Belly and rib cage move with each breath: slow at rest, heaving when out of breath |
| Waddle | The body leans over the leg that carries, in step with the feet; more with every stage |
| Heavy Posture | From High 1, leaning back to carry the belly; from Chubby 1, sinking forward when out of breath |
| Impact Ripple | Hits, landings and body checks shake belly, chest, butt, thighs and arms the way they push |
| Vehicle Dip | Cars and bikes dip once as you get in (Dip Timing), and a little as you get out |
| Hair Follows Lean | Hair and loose cloth are worked out from the leaning body |
| Heavy Gait (experimental) | A limp after a hard landing (Limp Strength), and from High 1 a hurt look all the time if Constant Hurt Look is above 0. The limp: uneven steps and a slight steady lean over the hurt leg, from the first steps after getting up |
| Food Coma | After a big meal (the game's eating animations, or Tools > Big Meal): a light sway (Food Coma Stagger; high values reel like a drunk), 30% slower, no sprinting; longer the heavier |
| Panting Sound | A breath sound while out of breath, picked by ear on the page (0: none) |
| Companion (off) | The other character walks and runs slower at their own stage |
| Tier Notices | A notice when the effects move to Chubby, High or Max |

Limits: the game has no control for jump height or for how much noise you make, so those aren't there. Several stamina
controls are known only by unverified names; the Breath meter is the addon's own, so being out of breath, sweat and the camera work
either way. Kerosene's Run Speed and Unlimited Stamina set the same things: use one or the other.

Body Shapes also has Swing, Softness and Settling for the chest and the butt (0.30.0), as for the belly: nothing at the game's own sizes,
more with every stage, on top of the game's own motion. Body Physics switches all three. Clothes Room Behind keeps cloth off the butt as it swings (centimetres at Max). The chest also has Momentum (the body setting off, stopping, turning, jumping, landing and climbing throws it) Gravity (it hangs towards the ground as the torso leans) and Side Sway (the torso's own twisting and leaning throws it sideways); all 100% unless changed, and both need Chest Swing above 0.

### Weight in every movement (0.36.0)
Each has its own slider on the Effects page; 0 turns it off. Together they never slow the walk by more than 40 %, and running always stays.

| Slider | What it does |
|---|---|
| Momentum | The body stays behind as they set off, goes on as they stop, sways out of turns |
| Heavy Steps, Step Rumble | Every step sends a small ripple through the body; the controller feels it while running and on stairs |
| Dancing and Shifting | The waddle also while the feet move on the spot |
| Stairs and Slopes | Up: slower, more breath, leaning into it. Down: careful |
| Soft Sitting | The body settles with a small bounce and spreads a little while seated |
| Getting Up, Effort Sound | A heave, a slow first step and a few heavy breaths after a seat, the ground or a climb |
| Sore Feet and Back | Builds up over a long day on foot; sitting or a night's sleep takes it away |
| Chafing | From High 1, long hot or sweaty walks: a wider, slower walk until they stand still, sit or swim |
| Hiccups | For about a minute after eating until quite full |
| Full Belly Weight | A full belly is carried: leaning back, a wider walk, shorter breaths, a firmer belly |

Tools > Tire Feet and Thighs shows the sore and chafed walk at once.

### Mood and people (0.37.0)

Its own page, Mood and People. Every slider: 0 switches it off. None of it happens in scenes, and strangers stay out of fights and while the police are after you.

- **Mood** (0-100): kind words, new outfits, favourite food, training and rest lift it; jokes, stares, hunger, sore feet, tight clothes and bad nights wear it down. Low: slumped, slower, breath comes back slower. High: upright, and jokes hardly hurt. Kept per save slot.
- **Strangers** who face the character now and then say something mean or kind (as text over their head), or turn to look. Only people who stand about with nothing to do turn.
- **Food**: a favourite food, cravings, comfort eating that wears off after some minutes, a growling stomach, a sigh after a good meal, crash diets (weak, low, weight comes back faster).
- **Health and sleep**: heavy days add strain, effort takes it away; bad nights; a stumble when running on without breath (never a fall); shade stops the midday heat.
- **Tight Clothes**: each outfit remembers the weight it was new at. Outgrown, it costs breath and mood, and a button may pop.
- **Where Weight Goes**: belly, hips and thighs, chest, or arms and back get most of what is gained from then on.
- **Gradual Change**: from Chubby 1 on the body follows the scale a little at a time, also between two sizes.
- **Motorcycles Under Weight**: up to 15 % less top speed at Max.

Favourite foods and weights of outfits are in `mood.ini`; the sounds are made by the mod (`sound_*.wav`).

### Arms, squeezes and icons (0.38.0)
- **Guide: Where Is What** is the first link of the mod's menu: every feature with a link to its page (also in GUIDE.md).
- **Status Icons**: small tiles for weight, food and mood, and for sore feet, chafing, tight clothes, a tight seat, a craving, heat, a bad night, the heart and the food coma when they matter. Place, size, names and numbers can be set.
- **Tight Seats**: the vehicle's own size says how cramped it is. Slower in and out, a few heaves, the car rocks, seats creak, hardly any rest while sitting in it. After about eight rides in a model they manage almost half better. The way out is never blocked, and nothing of it happens in a fight, a chase, fire or water.
- **Narrow Gaps**: slower between two walls closer than the body is wide. **Small Cars Under Weight**: less top speed, more so uphill.
- **Gestures**: a hand on the belly, a pat after a meal, tugging the top down, a stretch, with the game's own arms when they hang free. **Gaze**: down when low, away from mean people, at kind ones.
- **People** laugh along with a joke, and step aside. **Popped buttons** leave the garment a little open at the belly until other clothes are put on. Seats creak.
- **Room in Clothes** for each garment (For), kept in `rooms.ini`. The **favourite food** is found by itself after the same thing three times.
- **Momentum, Stairs and Slopes** are much stronger: the torso hangs back, lurches and rocks on a spring, the first second is slow, each stair is a heave with the hands on the thighs.
- **Soft Sitting**: hips, butt and thighs spread flat on the seat like a soft weight on springs; bumps, bends and brakes move them (`seat.inc`).
- **Sore Feet and Back, Chafing** build up over about a kilometre (less at higher settings) and last: a seat takes ten minutes and leaves a third, sleep takes all. They show as a hobble with a hand on the back, and legs held apart.
- Panting Sound and Effort Sound offer only the eight that make a sound.

### Skin sounds (0.39.0)
- **Effects > Weight in Every Movement > Skin Sounds**: thighs, butt and chest slap and plop with the steps; soft walking, clear running, louder with every stage and with sweat, duller under clothes; also on hard landings. 0 = off. Made by the mod as small files in `sounds\`, never over another body sound.

### Calmer movement (0.40.0)
- The gestures move the whole arm: the hand travels to its place, the shoulder goes along, elbow and wrist stay within what a person can do. A hand on the sore back rests on the hip's back edge.
- The hand stays where it is while the torso leans. Sore feet no longer stop the pace within a frame at each step. The sore and chafed waddle is smaller, and smaller still with a hand on the back.

### Movement after footage (0.41.0)
Worked out from videos of heavy people and pregnant women walking, standing and reaching for a sore back.
- The waddle is mostly in the hips now: they tilt with every step, the back leans half as far as before.
- A hand on the sore back lands low on the hip, slides up to the waist and rubs a little, the elbow straight back; left or right. While walking, the other hand sometimes carries the belly, and the chest is lifted.
- The back stretch (one hand or both) starts once the hand is there: back and over to that side, then a little ahead. A hand on the belly strokes it slowly.

### Hands, carried arms, heavier chest and butt, recordings (0.42.0)
- Fingers are posed in every gesture: round the belly, fanned out; pinching the hem; loose on the way. The hand on the belly sweeps over it, and at times both hands hold it, one from below.
- **Arm Carriage** (0-200 %, 0: off): walking arms with soft elbows, lifted wrists, the backs of the hands to the front. Only with empty hands.
- Chest and butt: slower and sooner at rest the heavier she is, further down than up, hardly into the body; breasts push each other; each buttock firms as its leg carries.
- Sounds: `recorded\\NAME1.wav` to `NAME9.wav` (44100 Hz, mono, 16 bit) are used when there: clap, growl, hiccup, sigh, button, creak, rip. Otherwise the mod makes them.

### One clap for each step (0.42.1)
- Skin Sounds: one clap as each foot lands (steps.inc, from the feet in the pose), also for seats and landings; nothing in between. Recordings: `recorded/clap1.wav` to `clap9.wav`, cut from "Clapping - Sound Effect" by Eccentric Sounds (youtube.com/watch?v=jHzA8IXtoWs, free to use by its description).
- **Step Timing** (0-200 ms, 60): how long before the landing the sound is asked for.

### Hands on the body as it is (0.43.0)
- **Hands Follow the Body** (on): belly, sides, hips, butt and lower back are worked out every frame from the skin's bones with their sizes of now (touch.inc). Palm, fingers, wrist and elbow are laid on that surface; breath and swing carry the hand along. Hand Distance only counts with it off.
- Below the navel the surface is measured; the two rings above it are estimated. The log says how far out it found it ("hands: laid on the body").

### The side of the belly, easier wrists (0.44.0)
- Hands lie on the side of the belly instead of the front; a resting hand rubs it in a slow oval (touch.inc, onBody).
- For every laid gesture the fingers' way and the elbow's side are searched for together (poseArms, strain): the wrist nearly straight, the forearm clear of the body. Offline: 34 deg of bend at most, was 57.

### The wristwatch (0.49.5)
Watch_Root (case, strap, buckle) hangs on SKEL_ROOT; the game puts it on Watch_L_Wrist / Watch_R_Wrist before the body is posed here, so our arm left it in the air. watch.inc takes how it lies on the wrist before anything is moved and puts it back there after. Bracelets (MH_*_Bracelet) hang on the wrist. Log: "watch: on the left wrist, taken along by up to N mm".

### The arms in the frame's copies (0.49.4)
Meant for the floating watch, which it did not fix (the copies did get the arm, the watch is not made from them). Kept for loose sleeves. armshare.inc puts the arm (and fingers) into those copies; the pose then shows the same. Log: "worn on the arms: ...".

### Sitting on chairs (0.49.3)
Seated was told by both thighs being up, which fails with one leg down or slouched ("Item Sit Chair, hands on thighs"): the shelf, creaking furniture, rest and soft sitting stopped a second after sitting down. Now also by the game's own idle (seats.inc, 259 of them) together with how low the hips are. Log: "seat: the game's idle ...".

### The shelf for every belly (0.49.2)
No limit on how steep the belly is: from about 54 degrees on the hand stays on the thing. The steering wheel only moves its place back. The tries for the attach point are repeated if the body moved.

### The shelf's place and its messages (0.49.1)
- hold.inc finds the point and the axes the game attaches to by four tries out of sight, then corrects what is left while the body stands still. If that makes no sense the thing is put in place every update instead (it falls when the car sets off).
- It is only put down while the car stands still, for a passenger too. **Try It > Something on the Belly** gives the real reason when nothing comes, and tries again after the mod had switched the shelf off.

### Water, wobble, furniture, crowds, sticky seats (0.49.0)
All in world.inc, each with a slider under Mood and People (0: off); log lines begin with water:, wobble:, furniture:, crowd:, sticky:.
- **Floating in Water**: the springs get slower and more damped, belly and chest rise 3 to 4 cm and drift; jumping in: a knock from below and a splash effect, if the game has one by the names tried.
- **Laughs and Coughs**: a row of small knocks that reaches the belly first; the shoulders go with it. A laugh after a line heard in a good mood, a cough when short of breath, a fright when a car misses them by a metre or two; a little with the game's own speech.
- **Furniture Complains**: creaks while seated; plastic, folding and camping chairs, stools and loungers may give way (at most once in four minutes): down to the ground rest, any step gets them up.
- **Pushing Through Crowds**: somebody in reach steps or is pushed aside and says so.
- **Sticky Seats**: hot, 20 s on a seat: butt and thighs stay behind for a moment, then come off with a sound.
- Fixed: **Belly as a Shelf** never put anything down in 0.48.0 (a seated arm was taken for a busy one).

### Doorways and the belly as a shelf (0.48.0)
- **Doorways**: a frame is seen a step ahead; the torso turns up to 38 degrees to one side (the head keeps looking ahead), belly and hips tuck and shiver, and it turns back behind it. Never in a fight or a chase. Log: "doorway: ...".
- **Belly as a Shelf** (shelf.inc): seated with empty hands, a drink, snack or the phone is put on the belly with the right hand, rises with each breath, and goes to the mouth for a sip. Gone after five, or it falls when they get up with it or crash. Needs a belly that is flat enough on top. **Try It > Something on the Belly**. Log: "shelf: ...". Spawned by Kerosene (counts as its spawn); if the game won't keep it in place it switches itself off.

### Seats, ground, wheel, people (0.47.0)
- **Seats and Walls Behind**, **Lying Down**, **Belly on the Wheel**, **Brushing Past People**, **Belly Folds**: each its own slider, looks only.
- Fixed: breasts were lifted up to 7 cm by a guessed depth, now only by what is more than usual; an arm too deep in the side moves further out itself; a wall flattens the belly visibly; hands press about twice as deep, narrower, with a swell round them, and take the flesh along.
- Everything is bound again every 45 s instead of 15 s when nothing changes (each time 4 to 8 ms).
- A vehicle's seat back and the ground are taken to be where a slim body's back lies; the wheel comes from the two hands on it. Log: lines that start with "press:".

### More contacts (0.46.0)
- **Arms at the Sides**: an arm along the waist or belly presses in, its own soft part flattens. Not while seated or while a gesture holds the arm.
- **Chest on the Belly**: breasts rest on a belly that reaches them, and give way to the arms.
- **Thighs Together**: thick thighs press each other out as they pass.
- **Belly Against Things**: the belly is pressed flat and wide in front of a wall, counter or table (map and props; not with a weapon or phone in hand). Three rays at most, 15 times a second.
- Looks only: nothing here moves the character or stops them. Log: "press: an arm ... mm into the side, ...".

### Soft parts press on each other (0.45.0)
- **Belly on the Lap**: sitting, the belly's points are held against each thigh (hip to knee, as thick as its skin says); what would sink in lifts, flattens and pushes the belly ahead and wide, on a spring. The thighs go a little to the sides.
- **Soft Touch**: belly, hips and butt give way under a laid hand, swell around it, are dragged a little by a rub, and spring back.
- Both are one field (press.inc). The skin's bones ask it at the place their skin lies; clothes go as far as the four nearest points of the skin below them. Only the played character. Not for the top of the thighs, breasts or arms yet.

## Lifestyle

Addons > Heavy Weight > Lifestyle.

- **Conditioning**, 0-100 per character and save slot: sprinting, running, swimming, climbing and cycling build it, up to 6 points a
  day; a day played with almost no effort takes 3 off. At 100 the debuffs are 40% smaller and the buffs 25% larger. It starts where
  the game's muscle level puts it.
- **Walls** (0.33.0): out of breath near a flat wall they may lean on it, standing or on the ground (try it: Tools > Lean on Wall).
- **Weight and Calories** (0.32.0): meals are read from the game's calorie balance. They fill the stomach (the belly comes out with it), are digested
  over about 12 hours of the game's clock, and what is over or short changes the weight in kilograms, which picks one of the 14 sizes, with a margin.
  With it on, the game's nightly step is held and Metabolism rests.
- **Metabolism**: the day's activity burn (heavier stages burn more). 100 cancels the game's weight gain that night; 250 takes off
  one added stage at midnight. The mod can't see eating: the game decides the gains, the burn offsets them.
- **Goals**: reach a stage, a distance or sprint time today, or a conditioning; a notice when it's reached.
- **Journal**: one line per in-game day (stage, distance, sprint, burn, conditioning) on the Journal page and in `journal.csv`.
- **Tools > Mobility Scooter** puts you on the game's mobility scooter (Kerosene 0.12 or later).

The numbers are in `effects.ini` (`conditioning.*`, `metabolism.*`).

## Body Shapes

Addons > Heavy Weight > Body Shapes sets the body at Max for the character you play: chest, belly, hips, butt, legs, arms, back, neck and face,
how the arms hang, how the belly swings, and the weight the pause menu shows. The stages below grow evenly towards it.

- While you are on the page, the character has that body, so you see every change at once. Going back saves it.
- Load a Default starts from a ready-made body. Undo Changes takes back everything since you opened the page.

Since 0.34.0 some sizes are the mod's own, made with bones on top of the game's controls. They need Clothes Fit on, and clothes go along:

- Butt Upper, Side, Bottom and Back Size bring out that part of it.
- Hip Round spreads the edge large hips get over the waist and the thigh, until it is a curve.
- Breast Size is a fuller shape. Breast Roundness (since 0.36.0) presses it into a ball: drawn in at the front, fuller above, below and to the sides, and it hangs less. Bodies saved before look a little different.
- Chest: Left and Right (Lucia only) has fat, size, roundness, height and spacing for each side, on top of the sliders for both.

Since 0.34.5 there are also **Butt Upper Height** (the upper half reaches higher) and **Butt Bottom Height** (the lower half hangs lower); below 0 they go the other way. Clothes go along with these shapes, but a top has only a few bones for the whole chest, so there are sliders for the fit: **Chest Shape Under Tops** (how much of the mod's own chest shape shows while a top or dress is worn), **Clothes Follow Chest** and **Clothes Follow Hips** (lower when clothes float, higher when skin shows through).

**Room in Clothes** (since 0.35.0) has the same sliders once more, for the clothes alone: from -200 to 200, 0 to begin with, 100 is about 3 cm. Use them where skin shows through or clothes stand off. They never move the skin, work at the stage the character has now, are kept for each character and go for all clothes. The face and the physics have none. Some tight clothes hang on the body's own bones and can't be moved by them.

## Remove

Delete HeavyWeight.asi and the folder `mods\Kerosene\addons\heavy-weight`. The game's own level is never set above
what it was, so your saves go on working without the addon.

## Make it yours

The files in `mods\Kerosene\addons\heavy-weight` can be edited while the game runs; then Tools > Reload Settings Files.
- `presets`: your own bodies at Max, written by Body Shapes. Delete one to go back to the default body.
- `defaults`: the ready-made bodies. Lucia starts as lucia_apple.ini, Jason as jason_default.ini. A file of your own here, such as lucia_very_round.ini,
  shows up under Load a Default as "Very Round".
  body.* percent, face.* percent, fit.arms_out degrees, fit.arm_gap and fit.arm_gap_no_muscle cm, fit.shoulder_w cm, physics.belly* percent, stats.weight pounds.
- garments.ini: clothes, made on the addon's Clothes page.
- effects.ini: the strength of each effect at Max, with a line on each.

## How it works

Nothing in the game's files is changed. The addon works in memory, with a handful of hooks, and takes them out again when it unloads.

### More stages than the game has

The game knows four fat levels: Low, Medium, High and Max. Once a night its fitness script works out whether a character gains or loses one.
The addon listens in on that:

- Below High nothing changes: the game moves its own levels.
- At **High**, a night that would go to Max is put back to High, and one of our stages is added instead. So the game stays at High while the stages go on
  above it: Chubby 1-4, High 1-5, Max.
- A night of losing takes our stages off first, one at a time. When none are left, the game's own loss happens.

The body itself is a set of named controls (belly fat, hip width, calf muscle..), each a number. Whenever the game writes its own body, the addon puts the
stage's numbers in their place. The game's own Max is the start and the body from Body Shapes (or the default one) is the end; the stages between are blended evenly. Fat and shape are replaced, muscle is added to what the game has for your muscle level. The wardrobe's and the pause menu's copies of a
character are found and shaped the same way.

### The face

The body controls don't reach the face, so it has shapes of its own. A face in the game is a list of small offsets on a shared head mesh. Three soft shapes were
modelled on Lucia's and Jason's heads, for each level of detail: fuller **cheeks**, **jowls** along the jaw, and a **double chin** that also hangs a little. They keep
away from the mouth, so speech still looks right. A stage adds so much percent of each to the offsets in memory. `faces.bin` holds only those three shapes;
the original faces are read from your own game and put back when the addon is switched off.

### Belly physics

The game has springs for breasts and butt, none for the belly. The addon adds two per character, for the upper and the lower belly: a weight on a damped spring that
follows the place the animation gives the belly, so it lags behind, overshoots and settles. The belly's skin bones take a share of that swing each, and the front of the
clothes takes the same, fading out towards the chest, sides and thighs. It grows with the stage, and the swing is limited softly to 6 cm.

### Arms and hips

The addon knows where the skin of the hips, butt and thighs is: 72 points on each side, in rings from just above the hip to mid-thigh, each carried by the same bones
as the skin. So they follow both the body's shape and its movement. In every frame, and for each arm by itself, it works out the angle at which the forearm and hand would
just touch that surface. If the arm hangs closer than that, it is turned out to there; a hip that swings away lets it come back. `fit.arm_gap` leaves more room, or less. The angle is evened out over about a tenth of a second, so it looks like a soft push.
The more the elbow is bent, or the arm reaches forward or back, the less it does: a hand on the hip stays there. `fit.arms_out` sets a least angle besides.

## Problems

Send mods\ViceHook.log and say which layer (emulator) and Kerosene version you use.

## Build

Windows, Visual Studio 2022 with "Desktop development with C++". Clone Kerosene beside this folder, then run `build.bat`:

```
git clone https://github.com/ACDevkit/Kerosene ..\Kerosene
build.bat
```

`settings\` goes into `mods\Kerosene\addons\heavy-weight\`, `build\HeavyWeight.asi` into `mods\`.

## Credits

Built on the work of **KLVS and Z-ROX** (the body controls) and of **Modmee** (the Modmee Character Editor), by way of Kerosene's Body Shape, and on that of
the Kerosene contributors, NaVAWU, letilav0 and 0x000NULL. The full list is in [CREDITS.txt](CREDITS.txt).

## License

GPL-3.0-or-later, see [LICENSE](LICENSE), as the work the body shaping goes back to. Reused code keeps its own licences: [LICENCES.txt](LICENCES.txt).

A fan project, not affiliated with Rockstar Games or Take-Two. No game files are included.
