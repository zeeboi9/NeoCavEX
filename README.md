# NeoCavEX

[Cave Explorer](https://github.com/xtreme8000/CavEX) by [xtreme8000](https://github.com/xtreme8000) is a Wii homebrew game with the goal to recreate most of the core survival aspects up until Beta 1.7.3. ~~Any features beyond *will not* be added.~~

*NeoCavEX*  is fork of CavEX with lots for features merged from both fCavEX's. Mainly making their ideas more inline with the original's by including bug fixes and making chests, signs and furnaces more compatible with beta 1.7.3

I took [xtreme800]'s fork and brought in newer merges from [jilleb] while adding features I've been working on for a long time. And main focus is on the Wii unlike the 2 fCavEX's


---
**yyy257 additions**

there are a lot so I'm gonna link them https://github.com/yyy257/fCavEX/blob/master/CHANGES.md 

**jilleb additions**

* Redstone functionality: redstone torches, wires, pressure plates can power doors and trapdoors. It's an early version and wire placement doesn't look good yet. Pistons and repeaters are planned to be added as well.
* Farming crops: dirt to farmland with a hoe, planting seeds to let crops grow
* Growing mushrooms: mushrooms spread when they're in the dark.
* Fire: You can set stuff on fire with your flint&steel, fire can spread to flammable objects.
* Bed: Using a bed progresses time. Still a work in progress but the basics are there
* Stars at night, to make it easier to orient during total darkness at night.
* Particle effects for torches. Just looks a bit better. (uses particles.png)
* TNT can now explode.

**NeoCavEX additions**

* Custom button mapping
* GameCube controller support.
* Main menu and settings UI.
* Screenshot browser.
* Sound effects (doors, footsteps, water, lava, ladders, etc).
* Save format is compatible with beta 1.7.3 again
* numerous bug fixes(block placement, tilling problem with dirt and grass, furnace, and few more)

---

**Planned features** *(in no particular order, not complete)*
* Block gravity: sand and gravel drop down when there's nothing underneath them to support
* Water/lava flow: once a brick has been removed next to, or underneath a liquid, it will flow there
* Mobs
* Minecarts
* Generation of new chunks
* Biome colors
* Real texture pack support
* Beta 1.7.3 multiplayer support
* signs with text
* furnaces taking time to smelt instead of being instantaneous
* improves settings to give more control of video settings


**Known issues**
* Texture orientation for blocks that have a specific "direction"
	- Bed placement isn't correct yet
	- Redstone wire texture goes only in 1 orientation, no corners and intersections are displayed (although redstone does work in all directions)
	- Rails have the same texture behavior as redstone wire.
* Probably more, but don't be a hater please.


## Screenshot

![ingame0](1796762726.png)


## Build instructions

You need to download these libraries yourself and place their source files to the following directories. They are required for any platform.

| library                                        | files                                                                                                         | destination           |
| ---------------------------------------------- | ------------------------------------------------------------------------------------------------------------- | --------------------- |
| [LodePNG](https://github.com/lvandeve/lodepng) | `lodepng.h` and `lodepng.c`                                                                                   | `source/lodepng/`     |
| [cglm](https://github.com/recp/cglm)           | `include/cglm/`                                                                                               | `source/cglm/`        |
| [cNBT](https://github.com/chmod222/cNBT)       | `buffer.c`, `buffer.h`, `list.h`, `nbt_loading.c`, `nbt_parsing.c`, `nbt_treeops.c`, `nbt_util.c` and `nbt.h` | `source/cNBT/`        |
| [parson](https://github.com/kgabis/parson)     | `parson.h` and `parson.c`                                                                                     | `source/parson/`      |
| [M*LIB](https://github.com/P-p-H-d/mlib)       | any root `*.h`                                                                                                | compiler include path |
| [ini](https://github.com/rxi/ini)              | `ini.h` and `ini.c`(nvm, don't use the version in here its got a few extra features needed)                   | `source/ini/`         |

### Wii

For the Wii platform you need to install the [devkitPro](https://devkitpro.org/wiki/Getting_Started) Wii/Gamecube environment. Additionally install zlib and the sound libraries using pacman of devkitPro.

```bash
dkp-pacman -S wii-dev ppc-zlib
```

To build, simply run make in the root directory. You might need to load the cross compiler env first (required e.g. if you use [fish](https://fishshell.com/) instead of bash).

```bash
source /etc/profile.d/devkit-env.sh
make
```

There should then be a .dol file in the root directory that your Wii can run. To copy the game to your `apps/` folder, it needs to look like this:
```
cavex
├── assets
│   ├── terrain.png
│   ├── particles.png
│   ├── items.png
│   ├── anim.png
│   ├── default.png
│   ├── gui.png
│   └── gui2.png
├── saves
│   ├── world
│   └── ...
├── settings
│   └── controls.ini
├── config
├── boot.dol
├── config.json
├── icon.png
└── meta.xml
```

### Credits
Gamecube icon assets:https://kenney.nl/assets/input-prompts

Audio(but they were edited before implementing):
for most: https://github.com/luanti-org/
button:https://freesound.org/people/7778/sounds/202314/
screenshot:https://freesound.org/people/Tonik1105/sounds/520684/
classic oo:https://freesound.org/people/thecheeseman/sounds/44429/
lava: https://freesound.org/people/chaosportal/sounds/133449/
door: https://freesound.org/people/PNMCarrieRailfan/sounds/684538/
I used their wrapper for audio: https://devkitpro.org/






