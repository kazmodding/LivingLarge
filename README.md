# Living Large

An addon for [Kerosene](https://kerosene.gg): GTA VI, Xbox Series build 1.0.2.1, story mode, offline only.

The game has four body fat levels. Living Large adds ten more for Lucia and Jason, Chubby 1-4, High 1-5 and Max, and the life
that comes with them: what they eat and what it costs, how they feel, how they move, how clothes fit, the good days and the
struggles. Eat too much and sleep, and they gain; train and eat less, and they lose it again.

It isn't a sexual mod: the body is made more appealing and its challenges real, without any adult content.

## What it does

- **Body:** fourteen stages, a body editor with ready-made bodies, where the weight goes, the face, physics for the belly, chest
  and butt, arms and chest that touch instead of passing through, clothes that fit and stretch.
- **Movement:** a heavier gait, tiring, breathing, doorways, seats, vehicles, gestures and touches.
- **Life:** food with its own calories and prices, cravings, mood, shops and perks, workouts and conditioning, a journal,
  Mirror Check, Hold This Size.
- **The city:** people with their own body measurements and weights.
- Nearly every feature has its own slider, where 0 turns it off. [docs/GUIDE.md](docs/GUIDE.md) says where each one is,
  [docs/CHANGES.md](docs/CHANGES.md) lists every version.

## You need

- Kerosene 0.10.0 or newer with its ViceHook: https://kerosene.gg
- Game build 1.0.2.1. Tested under larp 1.4-rc.1; other layers are untested.

## Install

1. Close the game. Back up your saves.
2. Copy what is in the release's "mods" folder into your own "mods" folder, the one that has Kerosene.asi in it.
3. Start the game and open Kerosene's menu: Addons > Heavy Weight (the addon's name inside the game, until the rename).

Don't use Kerosene's own Wardrobe > Body Shape for Jason and Lucia at the same time: both want to shape the same body.

## Build

Windows, Visual Studio 2022 with "Desktop development with C++". Clone Kerosene beside this folder (or set KSRC to it), then
run `build.bat`:

```
git clone https://github.com/ACDevkit/Kerosene ..\Kerosene
build.bat
```

`settings\` goes into `mods\Kerosene\addons\heavy-weight\`, `build\HeavyWeight.asi` into `mods\`.

## Credits

Living Large is a fork of **Heavy Weight** 0.27.3 (GPL-3.0): the stages, the body editor and its ready-made bodies, the first
belly physics, arms against the hips and the clothes fit are its author's work, and the repository's history keeps that
release as it was. Everything after it is Living Large's. Heavy Weight itself is built on the work of KLVS and Z-ROX, Modmee,
the Kerosene contributors, NaVAWU, letilav0, 0x000NULL and modpapi: the full list is in [CREDITS.txt](CREDITS.txt).

## License

GPL-3.0-or-later, see [LICENSE](LICENSE). Reused code keeps its own licences: [LICENCES.txt](LICENCES.txt).

A fan project, not affiliated with Rockstar Games or Take-Two. No game files are included.
