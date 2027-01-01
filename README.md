# MHGU Recomp Dialog Skip

A small mod for MHGU Recomp that gets you through villager talks quickly.

**Menus open right away.** Talk to someone who opens a menu, such as a quest counter lady or a shopkeeper, and their small talk and goodbye are skipped.

**Hold the confirm button to fast-forward any other talk.** After about a third of a second the text runs through at high speed until you let go. A five-page talk takes about half a second. It stops when you are asked to choose something, so it never answers for you.

These talks are never skipped by themselves, but you can fast-forward them:

- **Important talks**, marked by a yellow or red speech bubble.
- **Talks that do more than show text**, such as asking a question or giving you an item.
- **Talks with villagers who don't open a menu**, or can't open it yet.

## Versions

| Release | What it does |
|---|---|
| [v2.0.0](https://github.com/Aboliax/MHGU_Recomp_Dialog_Skip/releases/tag/v2.0.0) | Everything described here. The same mod as [v2](https://github.com/Aboliax/MHGU_Recomp_Dialog_Skip/releases/tag/v2), with a `manifest.json` for mod managers |
| [v1](https://github.com/Aboliax/MHGU_Recomp_Dialog_Skip/releases/tag/v1) | Only skips small talk at quest counters |

Install only one of them. v2.0.0 replaces the older ones.

## What you need

- MHGU Recomp on Windows. Tested with version 0.22.2.
- The game at version 1.4.0. The mod uses addresses from that version and won't work with others.

It has not been tested on a Switch or an emulator.

## Install

Your *game folder* is the one with `mhgurecomp.exe` in it. Close the game first.

1. Get `MHGU-Dialog-Skip-Fast-Forward.zip` from [Releases](https://github.com/Aboliax/MHGU_Recomp_Dialog_Skip/releases/latest), or build it yourself (see below), and unpack it into your game folder. You should end up with `mods\dialog-skip\romfs\nativeNX\plugins\dialog_skip.nro`.
2. If you have a `mods\load_order.txt`, add a line `dialog-skip` to it. Only listed mods load when that file exists. If you don't have one, there is nothing to do.

The mod has no menu. It is on while it is installed. To uninstall, delete `mods\dialog-skip` and take its line out of `load_order.txt`.

## Is it working?

The game's `log.txt` should have the line `[dialogskip] v1.1 fast-forward loaded` (v2.0.0 still calls itself v1.1 there). Each talk with a villager adds a line that says whether it was skipped.

## Build it yourself

You need Python 3 and Zig from pip:

```
pip install ziglang
python build.py
```

This makes `out/MHGU-Dialog-Skip-Fast-Forward.zip`. All of the mod's logic is in `src/dialog_skip.c`. The other files in `src` turn it into a plugin file.
