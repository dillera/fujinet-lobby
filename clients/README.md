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

`make atari` builds `r2r/atari/lobby.xex`, and `lobby.atr` to boot from. It needs 48K, and runs with or
without BASIC. This one has its own code, in `src/bitmap` and `src/atari`: it draws proportional text
on a GRAPHICS 8 screen with [propfont](https://github.com/nwah/propfont), as FujiNet News does.

The games are on the left, and the tables of the selected one on the right, with their seats. Under
them is how busy the game is, or the selected table's server and program. Green is where somebody is
playing, and red is a table with no free seats.

Arrow keys (with or without CTRL) or a joystick move, and left and right go from one list to the other.
RETURN, fire or OPTION picks, ESC goes back (from the games, to CONFIG). R refreshes, Q switches to
the QA lobby, C changes your name.

- The colors are players that cover the whole screen, with the text showing through: `src/atari/irq.s` explains that.
- A game's tables are asked for when it has been selected for a moment, and then kept until R.
- With BASIC there are only about a hundred bytes free. The comment at `LDFLAGS_EXTRA_ATARI` in the
  makefile has the limit.
- The font is Adobe Helvetica, from X.Org: its license is `src/bitmap/fonts/COPYING`, and propfont's is
  `src/bitmap/LICENSE.propfont`.

## Apple II

`make apple2` builds `r2r/apple2/lobby.po`, a ProDOS disk to boot from. It needs 64K, and runs on a
II Plus and later. It is the Atari's client on the hi-res screen: the same two lists, with their own
code in `src/apple2` and the rest shared in `src/bitmap`.

Arrow keys or a joystick move, and left and right go from one list to the other. A II Plus has no up
and down arrows: A and Z, or - and =, do the same. RETURN, space or the joystick's button picks, ESC
goes back (from the games, to CONFIG). R refreshes, Q switches to the QA lobby, C changes your name.

- Hi-res has no colors to spare, so the selection is inverted, and in the list that the keys don't work
  on it has a line above and below. On a color screen the text has colored edges, so it is best in
  monochrome.
- The program goes from $4000, above the screen, to ProDOS at $BF00. About 4K are free.
- `src/bitmap/screen.h` lists what a new machine has to have.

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
