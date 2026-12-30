A fix release of Star Roll, a native recompilation of Mario Party (N64) as Nintendo Switch homebrew.

**You need your own copy of the game.** This release contains no ROM and no game data: the game is read from your ROM.

## New

- **A menu made for the Switch:** press **−** to pause the game and open it: Continue, Connect Controllers, Options and Quit Game. It is in the game's blue, and in the language the game's text is in (German or French with the European ROM beside the game, English otherwise). In Options, L and R change tabs, X puts an option back to its default, the description of the option stays on the right, and the buttons show as a Switch controller's.

## Fixed

- **The original GameCube controller is recognised from the start** (Nintendo's adapter), with its buttons and its rumble. Until now it could show up as a Pro Controller.
- **Docking or undocking while playing** now switches between 1080p and 720p. Until now the resolution stayed as it was when the game started.
- **Button pictures change everywhere** when the controller style changes, also in the copies the game had already made of them.

## Update

Replace `sd:/switch/starroll/starroll.nro` with the one in `StarRoll-switch.zip`, or extract the whole zip to the root of your SD card. Your settings and saves are kept. The forwarder (`StarRoll-forwarder.nsp`) needs no update, but the new one shows version 0.1.4 in the HOME menu.

## Install

1. Extract `StarRoll-switch.zip` to the root of your SD card (this creates `sd:/switch/starroll/`).
2. Copy your *Mario Party* (USA) ROM there, beside `starroll.nro` (.z64, .n64 or .v64, any name; SHA-1 of the .z64: `1159bd56730094bfc71be30113e1cfc8bacf34f3`). For German and French, add *Mario Party (Europe) (En,Fr,De)* beside it.
3. Hold **R** while opening any installed game to open the Homebrew Menu in title mode, then start Star Roll. It will not run from the Album.

**HOME menu icon (optional):** install `StarRoll-forwarder.nsp` with DBI or Goldleaf (needs up-to-date sigpatches). It starts the game with full memory, without holding R, and allows video capture.

## Reporting bugs

Include `sd:/switch/starroll/log.txt` and the newest file in `sd:/atmosphere/crash_reports/`.

## Credits

Controller pictures based on "Switch Button Icons and Controls" and "GameCube Button Icons and Controls" by [Zacksly](https://zacksly.itch.io) ([CC BY 3.0](https://creativecommons.org/licenses/by/3.0/)), modified.

Mario Party is a trademark of Nintendo. This project is not affiliated with Nintendo or with n64hub.
