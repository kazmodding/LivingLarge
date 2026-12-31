# Using Living Large

A short tour: how the weight works, what to set first, and where to look. Every row in the menu also has its own description
in Kerosene's menu; where each one lives is in [GUIDE.md](GUIDE.md).

## The menu

Kerosene's menu (**F4** under larp, **RB + d-pad left** on a pad) > **Addons > Living Large**. The main page has:

- **Enabled**: off gives the game's own body back at once, nothing else changes.
- **Mod Profile**: **Full** (everything), **Visual Only** (the body gains and loses with the weight, with no gameplay effects) or
  **Static Body** (always the body at Max, no gameplay effects).
- **Hold This Size**: the body stays as it is now, with no weight gained or lost, while meals, moods and effects go on.
- **Character**, **Fat** (the stage now) and **Other Character**, then links to every page.

Nearly every feature has its own slider or switch. **0 turns it off.** If something isn't for you, turn that one thing down
rather than the whole mod.

## How the weight works

The game has four fat levels. Living Large has fourteen stages on top of them:

| Stages | |
|---|---|
| Low, Medium 1-3 | the game's own four levels |
| Chubby 1-4 | the first stages of the mod; most effects start at Chubby 1 |
| High 1-5 | heavier; climbing tall walls and some effects start at High 1 |
| Max | the body you shape in Body Shapes |

With **Weight and Measurements > Calories and Weight** on (the default), the weight is a number on a scale:

- **Eating** counts each food's calories (prices and calories per food: Food).
- **Living** uses calories: being alive, walking, running, swimming, training. A heavier body uses more.
- **More eaten than used** puts weight on; **less** takes it off. The body follows the scale a little at a time, also between two
  stages, so it never jumps.
- **How fast** is up to you: Weight and Measurements > Gain Speed and Loss Speed.
- **Digestion** takes time: food counts once it is digested, as the stomach empties (Weight and Measurements > Digestion
  Time, 5 game hours for a full stomach). Shorter: hungry again sooner, more eaten in a day, more to gain.
- **A full stomach** also shows on the belly for a while, and a stomach that is often stuffed slowly learns to hold more.

Turn Calories and Weight off and the mod follows the game's own rule instead: one stage a night at most.

Each save remembers its own stages and weight. A **new game** gets a fresh start: Tools > **Start a New Playthrough** (press twice)
sets both characters at the game's own level. Loading an older save brings its playthrough back.

## Your first ten minutes

1. **Pick a body.** Body Shapes > **Load a Default**: apple, pear or hourglass for Lucia, and one for Jason. Then change any slider
   you like. This is the body at Max; every stage below grows evenly towards it.
2. **See the stages.** Tools > **Preview Stage** shows any stage without changing anything (Preview off again to go back).
   Tools > **Gain One Stage** and **Lose One Stage** really change it.
3. **Pick the gameplay.** Movement and Strength > **Difficulty** for each character: Casual, Realistic or Hardcore. Or Mod Profile
   **Visual Only** for the body without the effects.
4. **Fit the clothes.** If skin comes through a garment, see "Clothes" below.
5. **Try things at once.** Tools has a button for most effects: a pat on the belly, a laugh, a stumble, a chair giving way,
   leaning on a wall, a big meal.

## Clothes

Clothes follow the body by themselves. When one garment still clips or stands off:

1. Put it on, then open **Clothes > Room in Clothes**.
2. Set **For** to the garment's kind: Top or Dress, Bottoms, Bra, Jacket, Vest, Footwear...
3. Move the sliders for the part that clips (chest, belly, hips, butt, legs...). That garment keeps these values and uses them
   whenever it is worn. **All Other Clothes** is the setting for every garment without its own.
4. **Copy** and **Paste** carry one garment's values to another.

**Body Under Clothes** (Off, Upper Body, Legs, Both) lets the game draw her body under what she wears, so a garment can be given
room where skin showed through. One that should keep the skin under it hidden gets **Keep Its Skin Mask**.

Don't use Kerosene's own **Wardrobe > Body Shape** together with this mod: both shape the same body.

## Day to day

- **Breath:** the game's stamina bar is the breath. Out of breath at Chubby 1 or more, standing still, they stop to catch it, or
  lean on a nearby wall. Walk off at any time.
- **Rest:** benches and chairs bring breath back faster and ease sore feet. Sleep clears the aches.
- **Food:** prices change by district and by how much has been bought today; regulars get a discount; there is a special of the
  day and a craving now and then. Too much at once brings hiccups, burps and a food coma.
- **Mood:** good and bad days, bad nights, kind words and jokes from strangers, how they feel about their size (Mood and
  Strangers). A low mood slows them a little; a good one helps.
- **The city:** people react, chairs creak, cars sit lower, doorways are taken sideways, crowds are pushed through. People of the
  City gives the adults around their own weights and figures.

## Keeping track

- **Status icons** on the screen: weight, food and mood, and the others (sore feet, chafing, tight clothes...) when they matter.
  On the Screen > Status Icons; **What They Mean** explains each.
- **The phone's Fitness app** shows the stage, and under it the weight, how full, conditioning, mood and today's calories.
- **Weight and Measurements**: the scale, measurements in centimetres, the day's calories.
- **Goals and Journal**: one goal at a time, conditioning, and a line for each in-game day, with a chart.
- **The mirror at home**: once a day, standing still at home, a look in the mirror.

## When something seems off

- **A feature is too much:** lower its slider; 0 turns it off.
- **Something should happen and doesn't:** the row's description says what it needs (a stage, Mod Profile Full, another switch).
- **Something went wrong:** turn on Tools > **Detailed Log**, do it again, and send `mods\ViceHook.log`. How: [Reporting a
  problem](../README.md#reporting-a-problem).
- **Back to the start:** Tools > **Back to the Game's Level** takes off every stage the mod added for the played character.

Installing: [INSTALL.md](INSTALL.md). Taking it out: [UNINSTALL.md](UNINSTALL.md).
