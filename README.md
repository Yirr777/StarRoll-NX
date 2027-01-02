<p align="center"><img src="switch/art/banner.png" alt="Star Roll"></p>

# Star Roll

*Mario Party* (N64, USA) as native Nintendo Switch homebrew: a fork of
[n64hub/mario-party-recomp](https://github.com/n64hub/mario-party-recomp) built for the Switch with devkitPro, drawn by
RT64 on Mesa's NVK Vulkan driver. Part of a series of Switch ports of the N64 Mario Party games (1, 2 and 3), with a
three-in-one build as the end goal. Same family as
[PartyBoard-NX](https://github.com/Yirr777/PartyBoard-NX) (Mario Party 4).

> **Made with AI.** The Switch port, like the project it comes from, was written by AI agents (Claude), directed and
> play-tested on real hardware by a person.

**Nothing of Nintendo's here.** The repo holds no ROM, no game asset, no Nintendo logo or character art, and no
code recompiled from a ROM; the icon and banner are original drawings (`switch/art/`). You supply your own
*Mario Party* (USA) ROM. The [releases](https://github.com/Yirr777/StarRoll-NX/releases) have the `.nro`, as other
N64 recompilations' Switch ports do: the program with the game's code recompiled into it, and no game data.

## Switch features

- Boots straight into the game after the first run (launcher on demand with `SHOW_LAUNCHER=1` in `env.txt`).
- Native resolution in each mode (720p handheld, 1080p docked) and 16:9 widescreen.
- Framerate Auto (default) picks the steadiest rate for the dock, the charger or the battery. For now that is the game's own 30 fps everywhere, rock steady. 60 fps interpolation is optional (Framerate: Display).
- Nintendo Switch Online's N64 button layout; Pro Controller, Joy-Con (pairs or single), the original GameCube
  controller through Nintendo's adapter, and the NSO N64 controller (untested).
- Up to four players, also in handheld mode; the system's controller screen opens by itself when controllers change,
  or from *Controls > Connect Controllers*.
- German and French text from the European ROM placed beside the North American one (Language: Auto follows the
  console). The European ROM's message banks match the North American one's message for message, so they are added
  to the ROM the game reads and the game's message module is pointed at the chosen one
  ([switch/src/nx_language.cpp](switch/src/nx_language.cpp)). German and French also take the European font's
  letters with accents and their widths, which the North American font leaves blank
  ([switch/src/nx_glyphs.cpp](switch/src/nx_glyphs.cpp)).
- Spanish text from a fan translation: Mario Party was never released in Spanish, but
  [PacoChan's "Mario Party en español" (v1.0, 2011)](https://pacochan.net/romhacking/mario-party-n64/) translates it,
  as a patch for the European ROM. With that patched ROM beside the game too, Language offers Español (Auto picks it on
  a console in Spanish): its Spanish bank (in the European ROM's German slot) is added as the others are, and its font's
  letters with accents, redrawn for Spanish, are written while it is chosen. Neither the patch nor the translation is
  in this repository or in the releases: the port reads them from the ROM you patched.
- Character Models starts at Original on Switch (the models each scene picks, as on the console): docked, the
  minigames hold 30 fps with it, where High Detail let their instructions drop to 24-27.
- Releases hold the SD card's files with the `.nro` (`switch/package.sh`) and the HOME menu forwarder.
- A single Joy-Con held sideways, read by position (Nintendo Switch Online's mapping: SL = Z, SR = R, - or + held as a shift for the C buttons, Start and the menu).
- Skip Intro (straight to the title screen), fast-forward on R3.
- Shader cache on the SD card, so a scene compiles its shaders only once.
- RT64 HD texture packs from `textures/` (docked only, always, or off).
- Power profiles like sys-clk's: in handheld the GPU runs at 460.8 MHz on the battery and 768 MHz on a charger. Also video capture and a check for new releases on GitHub.
- Menus trimmed to what applies on a Switch.

## Building for Switch

You need devkitPro (devkitA64, libnx, the switch portlibs) under MSYS2, the toolchain the PC build needs for
`patches/` (a clang with a MIPS backend and ld.lld), the Switch Mesa build (mesa-switch / NVK), and your ROM at
`roms/marioparty.us.z64`.

```sh
TARGET=MarioPartyRecompiled_nro ./switch/build.sh   # applies switch/patches/*.patch, builds build-switch/starroll.nro
./switch/package.sh                                 # sd:/switch/starroll/ layout zipped in dist/ (no ROM; contains your recompiled code)
```

The Switch changes to the submodules live in [switch/patches/](switch/patches/); `switch/export_patches.sh`
writes them again after a submodule is changed. The port's own code is in [switch/src/](switch/src/), and
[switch/README-SD.txt](switch/README-SD.txt) is the player's guide that goes on the SD card.

Star Roll is an unofficial fan project, not affiliated with or endorsed by Nintendo; Mario Party is Nintendo's
trademark. The repository holds no code recompiled from the ROM; the releases' `.nro` does, and no ROM or game data.

---

*The upstream project's README follows.*

# Mario Party: Recompiled

> **Made with AI.** Almost all of the code, documentation and tests in this repo were written by AI agents
> (Claude), directed and play-tested by a person. None of it is offered to the upstream projects it builds on, which
> don't take AI-written code.

A native PC port of the N64 *Mario Party* (USA), made by static recompilation
([N64Recomp](https://github.com/N64Recomp/N64Recomp) + [N64ModernRuntime](https://github.com/N64Recomp/N64ModernRuntime) +
[RT64](https://github.com/rt64/rt64), with [RecompFrontend](https://github.com/N64Recomp/RecompFrontend)'s launcher
and menus): the game's own MIPS code translated to C and run natively, with RT64 drawing it. The symbols come from the
[mariopartyrd/marioparty](https://github.com/mariopartyrd/marioparty) decompilation. It is not an emulator.

The repo holds no ROM, no asset from the game and no data extracted from it: you supply your own ROM, and nothing in
git or CI is made from one except the symbol names and addresses in `syms/`.

**Status:** plays its boards and minigames in widescreen (RT64's Aspect Ratio Expand, with each board's view and
background taken to the window's edges and the players' panels to its corners), interpolated to the display's rate. The game's process scheduler, which
switches between dozens of small processes with its own setjmp and longjmp, runs each process on a thread of its own,
one at a time, on the desktop and in a browser alike ([docs/processes.md](docs/processes.md)), from the code the
Mario Party recomps share ([mario-party-engine](https://github.com/n64hub/mario-party-engine)). The game also plays
in a browser, built from your ROM as a web page with a prebuilt shader list ([docs/web.md](docs/web.md)).

## The ROM

*Mario Party* (USA), as a big-endian `.z64` of 32 MiB with SHA-1 `1159bd56730094bfc71be30113e1cfc8bacf34f3`. Other
regions are not supported.

## Getting it

Releases for Windows (a zip: unzip it and run `MarioPartyRecompiled.exe` from that folder) and Linux on x86-64 (a
`.tar.gz`: extract it and run `MarioPartyRecompiled` in that folder) are on the
[Releases page](https://github.com/n64hub/mario-party-recomp/releases), without the ROM: pick yours with Load ROM.
The Linux build needs glibc 2.35 or newer (Ubuntu 22.04, Debian 12 or later), a Vulkan driver, and GTK 3 and FreeType,
which desktop distributions have; it brings its own SDL2. Or build it as below.

## Building

You need that ROM at `roms/marioparty.us.z64`. On Windows: LLVM's clang-cl, CMake 3.31 and Ninja, and a clang with a
MIPS backend plus ld.lld for `patches/`. On Linux: `clang lld libsdl2-dev libgtk-3-dev libfreetype-dev`, CMake 3.31
and Ninja.

From the repo's root in a bash shell:

```sh
git -c core.longpaths=true submodule update --init --recursive   # paths past Windows' 260 characters
bash tools/recompile.sh -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl   # the game's code as C
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo \
      -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl \
      -DPATCHES_C_COMPILER=<MIPS clang> -DPATCHES_LD=<ld.lld>
ninja -C build MarioPartyRecompiled
```

With [ccache](https://ccache.dev) on `PATH` every compile goes through it, so a new build dir or another checkout
of the same code compiles only what changed since the last build on that computer (CMakeLists.txt says how).

`tools/recompile.sh` builds N64Recomp from the submodule the first time, then translates the game. Run
`build/MarioPartyRecompiled.exe` from the repo's root, pick the ROM with Load ROM, then Start Game.

The symbols in `syms/` are made from the decomp's own build of the game (`tools/build_decomp.sh`, which needs the ROM
and Docker, then `tools/gen_syms.sh`). They only change when `lib/marioparty` moves.

A release is built by `tools/release.sh`: `windows` (Git Bash) and `linux` (Linux with Docker) build and pack its two
archives into `out/` from the same commit of `main`, `boot windows` and `boot linux` boot each from a new folder, as a
player first runs it, and `publish` publishes them as the GitHub release `v<version_string>` (`src/main/main.cpp`)
with `releases/v<version>.md` as its notes, `--prerelease` marking it a prerelease (the script's header says more).

The save is checked by machine on the Linux build, with N64Recomp-browser's `tools/remote_frame_dump.sh <build>
MarioPartyRecompiled marioparty.n64.us.1.0 <rom> tools/save_plan.txt <out> --saves tools/load_plan.txt`:
`tools/save_plan.txt` sets the sound to Mono in the Option House, which the game saves as the house is left, then the
program is restarted in the same folder with `saves/` and its file behind symlinks, and `tools/load_plan.txt` finds
the setting read back at boot, the file untouched on the way into the village, and Stereo saved again through the links.

## Controls

A gamepad, or the keyboard. The defaults, each of which can be changed in the menu (Esc, or Back on a pad), on Controls:

| N64           | Gamepad (Xbox names)               | Keyboard     |
|---------------|------------------------------------|--------------|
| Control Stick | Left stick                         | W A S D      |
| A             | A                                  | Space        |
| B             | B                                  | Left Shift   |
| Z             | Left trigger                       | Q            |
| L             | Left bumper                        | E            |
| R             | Right trigger                      | R            |
| Start         | Start                              | Enter        |
| C Up          | Right stick up, or its click       | Up arrow     |
| C Down        | Right stick down                   | Down arrow   |
| C Left        | Right stick left, or Y             | Left arrow   |
| C Right       | Right stick right, or X            | Right arrow  |
| D-pad         | D-pad                              | I J K L      |
| Fast-Forward  | Right bumper                       | Tab          |

Fast-Forward, no button of the N64's, plays the game three times as fast for as long as it is held, its sound too: for
the computer players' turns, or an event seen many times. Any player can hold it. It does nothing in online play. Two
options on the General tab change it: Fast-Forward Speed, 2x to 5x, and Fast-Forward Button, whose Toggle turns it on at
one press and off at the next.

A settings file saved before Fast-Forward came keeps its bindings, where B is the pad's X and C Right its B: Reset to
defaults, on Controls, changes them to these.

The minigames that spin the stick take WASD pressed round in turn (W, A, S, D, about ten keys a second): that turned
Pedal Power's pedal about 2.2 times a second, near the 70 turns in 30 seconds it asks for. A gamepad's stick is easier.

Up to four people play four players, each with a pad of their own or the keyboard: each pad plays a player of its own
with no setup, in the order the pads were plugged in, and the keyboard plays player 1 beside the first pad. To choose
who plays which, open the menu (Esc), and on Controls press Assign players, then a button on each player's pad (or a
key) in the players' order, and Confirm; after, the keyboard stays player 1's unless a player was given it. As on a
console, a player without a pad is the computer's, and who else the computer plays is the game's own setting.

## Options

The menu (Esc) holds the settings, and its General tab ends with two for the boards, the same in each of the Mario
Party recomps. Each is Original by default, which plays as the console does:

- **Board Movement**, Fast: the players walk from space to space in half the time, as Mario Party 3's own Fast walking
  speed does, whatever the walking speed in a game's pause menu says.
- **Map Scrolling**, Fast: the view moves twice as fast when you look around a board's map.

After them comes **Character Models**, High Detail by default: each character is drawn with their high detail model
in every scene, where most minigames and some screens draw a lighter one (all but Grab Bag, which needs the lighter
one). Original draws the one each scene picks. A change takes effect from the next minigame or screen.

Then **Message Box Text**, Original by default, which draws a message box's text tilted with the box as it swings open
and shut, as on the console. Hide During Animation shows the text once the box is fully open and hides it as the box
starts to close.

Its Graphics tab ends with **Texture Filtering**, Nearest by default: every texture drawn sharp, its pixels square,
3D models' too. Original draws each as the console does: most sprites and backgrounds sharp, but some of them, and
most 3D models, smoothed.

## Mods

The desktop build loads N64Recomp mods (`.nrm`) made for it (`game_id = "marioparty"`): in the launcher, before Start
Game, open Mods and press Install Mods, or drop the file onto the window, or put it in the `mods` folder
(`%LOCALAPPDATA%\MarioPartyRecompiled\mods` on Windows, `~/.config/MarioPartyRecompiled/mods` on Linux), and turn it on
in the Mods list. The page in a browser loads no mods. How to make one, and what a mod can change: [mario-party-engine's
docs/mods.md](https://github.com/n64hub/mario-party-engine/blob/main/docs/mods.md).

## Thanks

Thanks to [clintosfan](https://github.com/clintosfan) for testing it and reporting what they found, from minigames and
boards cut off at 4:3 in a wide window to seams across textures and characters that jittered between the game's frames.

The controller pictures in the button prompts (`switch/src/nx_controllers.h`) are based on "Switch Button Icons and
Controls" and "GameCube Button Icons and Controls" by [Zacksly](https://zacksly.itch.io), licensed under
[CC BY 3.0](https://creativecommons.org/licenses/by/3.0/). They were modified: logos and printed text removed, the
GameCube A button recoloured, scaled down.

The Spanish text comes from [PacoChan](https://pacochan.net)'s fan translation, "Mario Party en español" (v1.0, 2011),
read from a ROM the player patched with it: thanks to PacoChan for it.

## License

GPL-3.0 (`LICENSE`), as the recompilations it follows. The decomp in `lib/marioparty` is its own project.
