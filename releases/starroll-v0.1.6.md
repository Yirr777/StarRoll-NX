A release of Star Roll, a native recompilation of Mario Party (N64) as Nintendo Switch homebrew, that adds Spanish.

**You need your own copy of the game.** This release contains no ROM and no game data: the game is read from your ROM.

## New

- **Spanish text, from a fan translation.** Mario Party was never released in Spanish, but [PacoChan](https://pacochan.net) translated it in 2011: ["Mario Party en español" v1.0](https://pacochan.net/romhacking/mario-party-n64/), a patch for the European ROM. Put a copy of *Mario Party (Europe) (En,Fr,De)* patched with it in `sd:/switch/starroll/`, and *- > General > Language* offers **Español**. **Auto** picks it on a console set to Spanish. The text is drawn with the translation's own font, with á, é, í, ó, ú, ñ, ¿ and ¡, and the port's menus follow the language too.
  - The patch and the translation are not in this release. The port reads them from the ROM you patched.
  - Keep the unpatched European ROM there too if you want German and French. Both can sit side by side under any name.
  - The patcher is a Windows program: run it on a PC, on a copy of the European ROM, then copy the result to the SD card.

## Update

Replace `sd:/switch/starroll/starroll.nro` with the one in `StarRoll-switch.zip`, or extract the whole zip to the root of your SD card. Your settings and saves are kept. The forwarder (`StarRoll-forwarder.nsp`) needs no update, but the new one shows version 0.1.6 in the HOME menu.

## Install

1. Extract `StarRoll-switch.zip` to the root of your SD card (this creates `sd:/switch/starroll/`).
2. Copy your *Mario Party* (USA) ROM there, beside `starroll.nro` (.z64, .n64 or .v64, any name; SHA-1 of the .z64: `1159bd56730094bfc71be30113e1cfc8bacf34f3`).
   - For German and French, add *Mario Party (Europe) (En,Fr,De)* beside it.
   - For Spanish, add the European ROM patched with PacoChan's translation.
3. Hold **R** while opening any installed game to open the Homebrew Menu in title mode, then start Star Roll. It will not run from the Album.

**HOME menu icon (optional):** install `StarRoll-forwarder.nsp` with DBI or Goldleaf (needs up-to-date sigpatches). It starts the game with full memory, without holding R, and allows video capture.

## Reporting bugs

Include `sd:/switch/starroll/log.txt` and the newest file in `sd:/atmosphere/crash_reports/`.

## Credits

Spanish text: "Mario Party en español" by [PacoChan](https://pacochan.net), read from a ROM the player patched with it.

Controller pictures based on "Switch Button Icons and Controls" and "GameCube Button Icons and Controls" by [Zacksly](https://zacksly.itch.io) ([CC BY 3.0](https://creativecommons.org/licenses/by/3.0/)), modified.

Mario Party is a trademark of Nintendo. This project is not affiliated with Nintendo or with n64hub.
