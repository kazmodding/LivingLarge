# Installing Living Large

Living Large is a Kerosene addon for GTA VI story mode. It goes into the same `mods` folder as Kerosene, and takes a minute to put in.

## What you need first

| | |
|---|---|
| The game | GTA VI, Xbox Series build **1.0.2.1**, story mode, offline |
| The layer | **larp 1.4.0** or newer (the one it was made on), or **CNF 2.0** (from 0.73.98 on, see [On CNF 2.0](#on-cnf-20)). Other layers are untested |
| Kerosene | **0.14.5 or newer**, with the ViceHook it comes with (played on Kerosene 0.15.0, ViceHook 0.33.0). Under CNF: **ViceHook 0.40.1 or newer** |

Kerosene has its own installer: see [kerosene.gg](https://kerosene.gg). Start the game once with Kerosene alone and open its menu
(**F4** under larp, **RB + d-pad left** on a pad) to be sure it works before adding Living Large.

On any other game build the mod turns itself off and says so in the log, so it cannot break a game it wasn't made for.

## Install

1. **Close the game.**
2. **Back up your saves.** The mod doesn't write into them, but it is early access: a copy costs nothing.
3. **Take out any other body mod.** Heavy Weight (`HeavyWeight.asi`), forks of it such as Vice Physique, or anything else that
   shapes Lucia's or Jason's body. Two of them at once fight over the same body every frame. (Coming from Heavy Weight? See below.)
4. **Open the zip** you downloaded. Inside is a `mods` folder.
5. **Copy what is inside the zip's `mods` folder into your own `mods` folder**: the one that already has `Kerosene.asi` in it,
   in your larp folder. When Windows asks, let it merge the `Kerosene` folder. Afterwards you have:

   ```
   mods\
     Kerosene.asi                          (already there)
     LivingLarge.asi                       (new)
     Kerosene\
       addons\
         living-large\                     (new)
           faces.bin
           defaults\  (four ready-made bodies)
   ```
6. **Start the game** and load a save.
7. **Open Kerosene's menu** (F4) and go to **Addons > Living Large**.

On its first start the mod makes the rest of its files in `living-large` itself: settings, foods, sounds, icons and its record of
each save. Nothing else needs to be copied.

## On CNF 2.0

CNF 2.0 (`cnf.exe`) has no mod loader of its own, so Kerosene's ViceHook loads the mods there, the same as under larp.

1. **Use ViceHook 0.40.1 or newer.** It's the first ViceHook that finds the game under CNF; older ones don't load any mods there.
   Set up Kerosene and ViceHook for CNF as their own instructions say: ViceHook's loader (`xinput1_4.dll`) goes in
   `%LOCALAPPDATA%\cnf\bin`, beside `cnf.exe`.
2. **The `mods` folder is `%LOCALAPPDATA%\cnf\mods`.** That's where `Kerosene.asi` goes, and Living Large with it, as in step 5 above.
3. **Kerosene's menu is F4**, as under larp. CNF keeps F9 to F11 for its own menus.
4. **Your saves:** each CNF save slot keeps its own stages, weight and progress. Bringing saves over from larp with CNF's own
   **Import saves** (F11) puts them into empty slots. Living Large's records go by slot number, so a save that lands in a slot with
   another number starts with that slot's record: from zero if the slot was empty.
5. **The log** is `%LOCALAPPDATA%\cnf\mods\ViceHook.log`.

Played on CNF 2.0 with Kerosene 0.15.0 and ViceHook 0.40.1. If something behaves differently than under larp, please report it,
with that log.

## Coming from Heavy Weight

1. Close the game and take `HeavyWeight.asi` out of `mods` (move it somewhere else, or delete it).
2. Install Living Large as above.
3. On its first start Living Large copies your settings and progress from `Kerosene\addons\heavy-weight` into its own folder. The old
   folder is left as it was, so you can go back to Heavy Weight later.

## Updating to a newer version

1. Close the game.
2. Copy the new zip's `mods` folder over yours, replacing `LivingLarge.asi` when Windows asks.
3. Your settings and progress in `living-large` are kept: the zip carries no settings files, only the ready-made bodies and the face
   data, which are safe to replace.

## Checking that it works

- The main page shows **Enabled**, **Mod Profile** and **Character**, with links to the other pages.
- Tools > **Levels** shows the game's own fat level and the stages the mod added (none at first).
- The phone's **Fitness app** names the stage (Medium 2, Chubby 1...) instead of the game's four levels.

If nothing shows under Addons, see [Reporting a problem](../README.md#reporting-a-problem):
`mods\ViceHook.log` says what happened.

Next: [how to use it](USAGE.md). To take it out again: [uninstalling](UNINSTALL.md).
