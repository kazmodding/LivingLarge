# Living Large: menus (written as Heavy Weight; page titles now begin "Living Large")

Built in 0.60.0 (2026-12-21) in heavy-weight/menu.inc (0.61.0 adds Shops and Perks to Food, and Bounce to Body in Motion): the list `kSpots` says which row stands where. Saved values are copied to their new page; the file as it was stays next to it as "values before 0.60.ini".

```
Living Large
  Enabled, Mod Profile, Hold This Size, Held At, Character, Fat, Other Character
  The Body        Body Shapes, Body in Motion, Clothes (with Room in Clothes)
  Living Big      Weight and Measurements, Food, Movement and Strength, Steps Rest and Aches, Mood and Strangers,
                  Seats Cars and Gaps, People of the City, Goals and Journal
  The Mod         On the Screen, Tools (everything to test or read)
```
Since 0.73.50 the Mood page's Long Run is **Out of Shape** and **Out of Shape Now** (back at the top of the page, under Mood, in 0.73.52); the proposal below is kept as it was written.

Limits of Kerosene: 32 pages (all used) and 128 rows a page. The Guide page is gone; GUIDE.md has the text.

# The proposal of 2026-12-20

## Now
| Page | Rows | Problem |
|---|---|---|
| Heavy Weight (main) | ~30 | Status, debug numbers, clothes sliders and links all mixed |
| Effects | ~95 | One long list: debuffs, buffs, breath bar, body physics, 23 movement sliders, walls, "Riskier", a test row |
| Mood and People | ~60 | Mood, food, strangers, city, hands, the Figure (where weight goes) and 11 test buttons |
| Weight and Calories | 16 | Three test buttons |
| Lifestyle, Status Icons, Body Shapes, Clothes, Tools, Guide | fine | Tools has no groups |

Debug and test rows found outside Tools: Levels, Game Record, Save, Clothes Fit Now (main); Test Stage (Effects); Gain 1 kg, Lose 1 kg,
Empty Stomach (Weight); Good News, Bad News, Hear the Sounds, Somebody Speaks Now, Hand on the Belly, Something on the Belly, Laugh,
The Chair Gives Way, Crave Now, Pop a Button, Stumble Now (Mood and People).

## Proposed tree (› = a page)
```
Heavy Weight
  Enabled
  Mod Profile                      Full / Visual Only / Static Body
  Character · Fat · Other Character   (3 status lines)
  — Body —
  Body Shapes ›                    (as now)
  Figure and Physics ›             Where the weight goes, Figure Strength, Gradual Change, Body Physics,
                                   Belly/Chest Breathing, Impact Ripple, Vehicle Dip, Dip Timing, Hair Follows Lean
  Hands and Gaze ›                 Gestures, Arm Carriage, Gaze, Hands Follow the Body, Hand Distance, Belly as a Shelf, On the Belly
  Clothes ›                        Clothes Fit, Chest Under Tops, Follow Chest, Follow Hips, Room Behind, Arms Avoid Hips,
                                   Clothes Now Worn ›, Room in Clothes ›
  — Living Big —
  Effects ›                        On/off, Strength, Conditioning Eases, Profiles, then:
      Movement and Breath ›        Movement, Stamina and Breath, Climbing, Swimming, Bicycles, Heat, Heat Strain, Camera, Sweat,
                                   Companion, Waddle, Heavy Posture
      Buffs ›                      Health, Steady Footing, Heavy Hits, Second Wind, Body Check, Rest Spots
      Resting ›                    Catch Breath, Ground Rests, Wall Leaning, Lean When Idle, Wall Distance, Panting Sound
      Steps and Sounds ›           Momentum, Heavy Steps, Skin Sounds, Step Timing, Step Rumble, Effort Sound, Stairs, Dancing
      Sitting and Lying ›          Soft Sitting, Belly on the Lap, Seats and Walls Behind, Lying Down, Getting Up, Belly on the Wheel
      Body Contact ›               Soft Touch, Arms at the Sides, Chest on the Belly, Thighs Together, Belly Against Things,
                                   Brushing Past People, Belly Folds, Full Belly Weight
      Aches and Strain ›           Sore Feet and Back, Chafing, Hiccups, Heavy Gait, Limp, Hurt Look, Food Coma, Coma Stagger
  Weight and Calories ›            (test buttons go to Tools)
  Lifestyle ›                      (as now)
  Mood and People ›
      Mood ›                       Mood, Long Run, Mood Shows, Shade Cools, Bad Nights, Health Over Time, Crash Diet, Comfort Spots
      Food ›                       Favourite, Craving, Last Food, Cravings, Last Food Is the Favourite
      Strangers ›                  How Often, Jokes, Kind Words, Stares, Step Aside, Messages
      Around the City ›            Tight Seats, Small Cars, Motorcycles, This Vehicle, Narrow Gaps, Doorways, Crowds, Water,
                                   Furniture, Sticky Seats, Tight Clothes, Stumbles, Body Sounds, Laughs and Coughs
  — Screen —
  Status Icons ›                   (as now)
  (Breath Bar: gone in 0.73.56, the game's stamina shows the breath)
  Stage Names in Fitness App, Tier Notices
  Guide ›   Tools ›

Tools
  — Playthrough —  Playthrough, Start a New Playthrough (0.73.55)
  — Stage —      Gain One Stage, Lose One Stage, Back to the Game's Level, Preview, Preview Stage, Effects Test Stage
  — Weight —     Gain 1 kg, Lose 1 kg, Empty Stomach, Big Meal
  — Try It —     Good News, Bad News, Crave Now, Somebody Speaks, Hand on the Belly, Something on the Belly, Laugh,
                 Chair Gives Way, Pop a Button, Stumble, Lean on Wall, Hear the Sounds, Tire / Rest Feet and Thighs
  — Mobility —   Mobility Scooter, Put Away Scooter
  — Readings —   Levels, Game Record, Save Slot, Clothes Fit Now, Game's Balance
  — Files —      Reload Settings Files
```

## To keep it informative
- Each link shows its state on the right (Kerosene badges): Effects "On, 100 %", Clothes "Fit on", Breath Bar "Off".
- Rows that can't work are hidden: Breath Bar position while the bar is off; under Visual Only / Static Body the gameplay links say "off by profile".
- Every page starts with one line saying what it is for.

## Safety
Kerosene saves values by page and label ("Heavy Weight Effects/Sweat=1"): moved rows would lose them. On first start the new version renames
the old keys in values.ini (after a backup copy), so every setting stays as it was.
