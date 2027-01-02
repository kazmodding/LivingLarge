# Living Large: release notes

What each release brings, in a few lines. Every change in detail, for the curious: [CHANGES.md](CHANGES.md).

## 0.73.98 (early access)

**Plays on CNF 2.0 too.** Living Large now also runs under CNF 2.0 (`cnf.exe`), not only under larp. Played there with Kerosene 0.15.0
and ViceHook 0.40.1.

- **Save slots are recognised on CNF.** Each save keeps its own stages, weight and progress there, as under larp. CNF names and lays
  out its save folders differently, so before this version the mod couldn't tell one CNF save from another.
- **What CNF needs:** Kerosene with **ViceHook 0.40.1 or newer**, the first ViceHook that finds the game under CNF. The mods go in
  `%LOCALAPPDATA%\cnf\mods`. How: [INSTALL.md](INSTALL.md#on-cnf-20).
- **Saves brought over with CNF's Import:** Living Large's records go by slot number. A save imported into a slot with another
  number starts with that slot's record, so it begins from zero if the slot was empty.
- Nothing changes under larp.

**No more short freeze when her clothes change.** Putting on or taking off a vest, a bag strap or a necklace, or a car door swapping
one for another, held the game for 41 to 69 ms each time. That wait is gone; nothing looks or moves differently.

## 0.73.96 (early access)

**Gaining weight works as Gain Speed says.** Food reaches the body only as the stomach empties, and a full stomach took 12 hours of
the game's clock. With everyday meals, that let through about as many calories as she uses at rest or fewer: eating all she
could held the weight at best, while a day without food took off about 1 kg, so losing beat gaining whatever the speeds were set to.

- A full stomach now digests in **5 hours** of the game's clock (was 12). A bigger stomach still takes longer.
- New row **Weight and Measurements > Digestion Time** (1 to 24 hours). 12 is the old pace.
- She gets hungry again sooner, and the full belly and the food coma pass sooner.
- The log notes any stretch of the game's clock the scale doesn't count, and why (for a fix to come).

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

Faster than you like? Lower Gain Speed and keep the digestion. Slower food, more often full: raise Digestion Time.

## 0.73.95 (early access)

The first public release. Living Large started from Heavy Weight 0.27.3 and has grown into a life with a bigger body: most of what
is below is new since then.

**The body**
- Fourteen stages from Low to Max, blending in over time; apple, pear and hourglass bodies; a body editor for every area, the face
  and double chin included.
- Belly, chest, butt, thighs and arms that swing, settle and press against each other and against walls, counters and seats.
- A belly that fills with each meal and a stomach that grows with the weight.

**Clothes**
- Room in Clothes: every garment worn gets its own fit, page by page (tops, bottoms, bra, jacket, vest, footwear and the rest).
- Clothes and the cloth of jackets, hoodies and robes follow the body and its swing; tight clothes strain and can pop a button.
- Body Under Clothes: the body can be drawn under what she wears, garment by garment.

**Living with it**
- Calories, hunger, food prices and favourite foods; weight that comes and goes with what is eaten and done.
- A heavier walk, catching breath, leaning on walls, sore feet, chafing, hiccups, a food coma after a feast, the midday heat.
- Mood with good and bad days, perks for a bigger body, workouts and conditioning, a journal and a mirror at home.
- Strangers who notice, people of the city with their own sizes, seats that creak, cars that sit lower.
- The game's Fitness app shows the stage; the mod's notices come in a box like the game's own.

**Early access**
- Played on one PC so far. Back up your saves.
- Rows whose description starts with "Experimental." are still being worked on.
- Known issues and how to report a problem: [README](../README.md#known-issues).
