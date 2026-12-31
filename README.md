# MHGU Recomp Dialog Skip

A small mod for MHGU Recomp. Talk to a quest counter lady, such as the Bherna Gal, and the Quest Counter opens right away. Her small talk and her goodbye line are skipped.

These talks still play:

- **Important talks**, marked by a yellow or red speech bubble.
- **Talks that ask you to choose something**, such as canceling a quest.

Other villagers talk as usual. A counter in another village or hub is recognized the first time you use it.

## What you need

- MHGU Recomp on Windows. Tested with version 0.22.2.
- The game at version 1.4.0. The mod uses addresses from that version and won't work with others.

It has not been tested on a Switch or an emulator.

## Install

Your *game folder* is the one with `mhgurecomp.exe` in it. Close the game first.

1. Download `MHGU-Dialog-Skip.zip` from [Releases](https://github.com/Aboliax/MHGU_Recomp_Dialog_Skip/releases/latest) and unpack it into your game folder. You should end up with `mods\dialog-skip\romfs\nativeNX\plugins\dialog_skip.nro`.
2. If you have a `mods\load_order.txt`, add a line `dialog-skip` to it. Only listed mods load when that file exists. If you don't have one, there is nothing to do.

The mod has no menu. It is on while it is installed. To uninstall, delete `mods\dialog-skip` and take its line out of `load_order.txt`.

## Is it working?

The game's `log.txt` should have the line `[dialogskip] v1.0 loaded`. Each talk with a counter lady adds a line that says whether it was skipped.

## Build it yourself

You need Python 3 and Zig from pip:

```
pip install ziglang
python build.py
```

This makes `out/MHGU-Dialog-Skip.zip`. All of the mod's logic is in `src/dialog_skip.c`. The other files in `src` turn it into a plugin file.
