# Installing Living Large

Living Large is a Kerosene addon for GTA VI story mode. It goes into the same `mods` folder as Kerosene, and takes a minute to put in.

## What you need first

| | |
|---|---|
| The game | GTA VI, Xbox Series build **1.0.2.1**, story mode, offline |
| The layer | **larp 1.4.0** (the one it is played on; other layers are untested) |
| Kerosene | **0.14.5 or newer**, with the ViceHook it comes with (played on Kerosene 0.15.0, ViceHook 0.33.0) |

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
