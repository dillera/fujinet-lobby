# lobby

The FujiNet Game Lobby/Game board client.

The goal of the Lobby is to make it easy to find and play online games that span multiple platforms.

The FujiNet Game Lobby Client displays a real time list of online game servers.

##  Use
On startup, enter your name (on first run), then pick from a list of available online servers. The Lobby will download and mount and boot the correct client for that server, after storing the server details in an **AppKey**. 

The client will read the **AppKey**, connect to the server, and start the game.

## Lobby Server
Details about implementing a game server or client and working with the Lobby Server can be viewed at https://github.com/FujiNetWIFI/servers/tree/main/lobby.

On line docs are available at: http://lobby.fujinet.online/docs



## Atari 8-bit

`make atari` builds `r2r/atari/lobby.xex`, and `lobby.atr` to boot from. It needs 48K without a
cartridge, and turns off the BASIC of an XL or XE. This one has its own code, in `src/bitmap` and `src/atari`: it draws proportional text
on a GRAPHICS 8 screen with [propfont](https://github.com/nwah/propfont), as FujiNet News does.

The games are on the left, and the tables of the selected one on the right, with their seats. Under
them is how busy the game is, or the selected table's server and program. Green is where somebody is
playing, and red is a table with no free seats.

Arrow keys (with or without CTRL) or a joystick move, and left and right go from one list to the other.
RETURN, fire or OPTION picks, ESC goes back (from the games, to CONFIG). R refreshes, Q switches to
the QA lobby, C changes your name, and M switches mono mode on and off.

- The colors are players that cover the whole screen, with the text showing through: `src/atari/irq.s` explains that.
- A game's tables are asked for when it has been selected for a moment, and then kept until R.
- propfont's license is `src/bitmap/LICENSE.propfont`. For the fonts see below.

## Apple II

`make apple2` builds `r2r/apple2/lobby.po`, a ProDOS disk to boot from. It needs 64K, and runs on a
II Plus and later. It is the Atari's client on the hi-res screen: the same two lists, with their own
code in `src/apple2` and the rest shared in `src/bitmap`.

Arrow keys or a joystick move, and left and right go from one list to the other. A II Plus has no up
and down arrows: A and Z, or - and =, do the same. RETURN, space or the joystick's button picks, ESC
goes back (from the games, to CONFIG). R refreshes, Q switches to the QA lobby, C changes your name,
and M switches mono mode on and off.

- Hi-res has no colors to spare, so the selection is inverted, and in the list that the keys don't work
  on it has a line above and below. On a color screen the text has colored edges: see below.
- The program goes from $4000, above the screen, to ProDOS at $BF00. About 4K are free.
- `src/bitmap/screen.h` lists what a new machine has to have.

## CoCo

`make coco` builds `r2r/coco/lobby.dsk`, for HDB-DOS on a CoCo 1, 2 or 3. `AUTOEXEC.BAS` starts
`LOBLOAD`, which runs the lobby for the machine:

| | `LOBBY3` | `LOBBY2` |
|---|---|---|
| Runs on | a CoCo 3 with 128K | a CoCo 1 or 2 with 32K or 64K |
| Screen | 320x192 in 16 colors | PMODE 4, 256x192 |
| Code | `src/coco3` | `src/coco2`, `src/bitmap/mono` |

They share the lobby in `src/bitmap` with the Atari and the Apple II, and `src/bitmap/cmoc` with each
other. The text client is on the disk too: `LOADM"LOBBY":EXEC`.

Arrow keys or a joystick move, and left and right go from one list to the other. ENTER, space or the
joystick's button picks, BREAK goes back (from the games, to CONFIG). R refreshes, Q switches to the
QA lobby, C changes your name, and M switches mono mode on and off. A joystick works once its button
has been pressed.

S changes the colors: on a CoCo 3 from those for an RGB monitor to those for a TV, and on a CoCo 1 or
2 from green to white.

- BASIC and its disk buffers stay as they are, as BASIC runs the games: `RUNM` with the name of the
  game's disk. See `src/bitmap/cmoc/restart.c`.
- The CoCo 3's screen is made as in FujiNet News: propfont draws in a shadow of it with two colors,
  and `src/coco3/screen.c` copies what is new and adds the colors. `make_colors.py` has those, and
  makes `colors.h`.
- On a CoCo 1 or 2 the screen is where BASIC has its graphics pages, and the program goes from $2600 to
  $7D00 at most. There are a few hundred bytes free. To fit, it shows 48 games at most, and two buffers
  are in BASIC's text screen.
- cmoc 0.1.97 can compare a variable with the first member of a structure in an array wrong. There is
  a note at the place in `src/bitmap/main.c` where it did.

## C64

`make c64` builds `r2r/c64/lobby.prg`. It needs FujiNet firmware from after November 2026, or a nightly
build: what the C64 and the FujiNet say to each other changed in 2026. It is the same lobby again, with
its own code in `src/c64`.

Cursor keys or a joystick in port 2 move, and left and right go from one list to the other. RETURN, space
or fire picks, STOP or the left arrow goes back (from the games, to CONFIG). R refreshes, Q switches to
the QA lobby, C changes your name, and M switches mono mode on and off.

- To start a game it starts the C64 again, without clearing memory, and has BASIC do
  `LOAD"*",8,1` and `RUN`, as CONFIG does.
- Rows are 11 pixels high and the C64 has colors for cells of 8, so the selection is inverted, as on the
  Apple II.
- The bitmap is at $A000, under BASIC, and its colors are at $8C00, where the program has to end.
- Strings are in ASCII. Only what the FujiNet opens as `N:` has to be in PETSCII.

## Fonts and mono mode

These lobbies show the letters that each machine has always had, but proportional:

| Machine | Letters |
|---|---|
| Atari | the ROM's, at $E000, made proportional when the lobby starts |
| C64 | the same, from the character ROM |
| Apple II | `apple2e.pf`, those of an enhanced IIe, as programs can't read the video ROM. A II Plus gets its lowercase too |
| CoCo 1 and 2 | `coco2.pf`, those of the MC6847T1 video chip, which programs can't read either. The chips without lowercase get it too |
| CoCo 3 | `coco3.pf`, those of BASIC's graphics screens, at $F09D in the ROM |

M changes to mono mode: black and white, and Helvetica Bold, from X.Org, whose license is
`src/bitmap/fonts/COPYING`. It is for composite monitors and TVs. There a stroke that is one pixel wide
has a color, even if it is white, as two pixels take about as long as a cycle of NTSC's color signal.
Most of Helvetica Bold's strokes are two pixels wide, which leaves about half of that color. The Atari's
own letters have such strokes too. An Apple IIgs and a CoCo 3 are also told to leave color out of their
composite signal. M again changes back.

The key bar shows the keys that there is room for. The others work too.

## ZX Spectrum

`make zxspectrum` builds `r2r/zxspectrum/lobby.rom`, a 16K Interface 2 cartridge for the FujiNet
card, which lives at `apps.irata.online:/zx-spectrum/lobby.rom`. The card boots it from slot 1; it
unpacks the lobby to 8000h and runs it there, so it needs a 48K or bigger Spectrum. The lobby asks
the server for platform `spectrum`.

ENTER picks, BREAK goes back (from the games list, to CONFIG). CAPS SHIFT with 5-8, the same keys
without CAPS SHIFT, or a Kempston stick move. R refreshes, Q switches to the QA lobby, C changes
your name.

The card boots cartridges only, for now. A game whose ZX client is a tape or a snapshot is
refused with a message.

The cartridge unpacks the lobby with Einar Saukas' ZX0 decoder (z88dk's
`dzx0_standard.asm`, BSD 3-Clause, Copyright (c) 2021, Einar Saukas; the notice is in
`src/zxspectrum/cart/dzx0_standard.asm`).
