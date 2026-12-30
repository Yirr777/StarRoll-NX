A fix release of Star Roll, a native recompilation of Mario Party (N64) as Nintendo Switch homebrew.

**You need your own copy of the game.** This release contains no ROM and no game data: the game is read from your ROM.

## Fixed

- **The first start goes straight to the game, now for real.** In 0.1.1 the first start took the ROM in the folder but still stopped at the launcher; only the second start went straight to the game. Now the first one does too. If no ROM in the folder is the right one, the launcher opens as before.

## Update

Replace `sd:/switch/starroll/starroll.nro` with the one in `StarRoll-switch.zip`, or extract the whole zip to the root of your SD card. Your settings and saves are kept. The forwarder (`StarRoll-forwarder.nsp`) needs no update, but the new one shows version 0.1.2 in the HOME menu.

## Install

1. Extract `StarRoll-switch.zip` to the root of your SD card (this creates `sd:/switch/starroll/`).
2. Copy your *Mario Party* (USA) ROM there, beside `starroll.nro` (.z64, .n64 or .v64, any name; SHA-1 of the .z64: `1159bd56730094bfc71be30113e1cfc8bacf34f3`). For German and French, add *Mario Party (Europe) (En,Fr,De)* beside it.
3. Hold **R** while opening any installed game to open the Homebrew Menu in title mode, then start Star Roll. It will not run from the Album.

**HOME menu icon (optional):** install `StarRoll-forwarder.nsp` with DBI or Goldleaf (needs up-to-date sigpatches). It starts the game with full memory, without holding R, and allows video capture.

## Reporting bugs

Include `sd:/switch/starroll/log.txt` and the newest file in `sd:/atmosphere/crash_reports/`.

Mario Party is a trademark of Nintendo. This project is not affiliated with Nintendo or with n64hub.
