# ROXDRUM

![ROXDRUM playing on its LIVE page](docs/roxdrum-screen.png)

Groovebox for music making. ROXDRUM turns the M-VAVE FM-1 into a live groovebox for techno, jungle and ambient: chopped breaks, an 808 / 909 drum machine, bass lines and
chord pads that you play and loop, with build-ups, sixteen effects, four versions of each sequence and twelve dark songs to start from.

- **[Install it](https://roxtheninja.github.io/roxdrum/install/)** from Chrome or Edge, with the FM-1 connected by USB
- **[Try it in the browser](https://roxtheninja.github.io/roxdrum/emu/)**
- **[The manual](https://roxtheninja.github.io/roxdrum/ROXDRUM-manual.pdf)** (PDF, 23 pages)
- [Releases](https://github.com/roxtheninja/roxdrum/releases): the package and its checksum

Tested on a real FM-1. You install it at your own risk; the install page can put M-VAVE's own firmware back. **Back up first** what another firmware has
saved: ROXDRUM does not read it, and may write over it.

## The source

Everything is in [`source/`](source): the firmware in `source/app`, the sounds in `source/samples`, the tests in `source/app/tests`. The platform under it is
[fm1-base](https://github.com/charlesvestal/fm1-base) at commit `a62027d`. [The workflow](.github/workflows/build.yml) builds the package from there, on GitHub.

## Versions

- **1.9.9**: `source/`, and [Roxdrum 1.9.9](Roxdrum%201.9.9): a cleaner start screen
- [Roxdrum 1.9.8](Roxdrum%201.9.8): GLUE pumps with the kick, and no clicks
- [Roxdrum 1.9.7](Roxdrum%201.9.7): the pads have names of their own
- [Roxdrum 1.9.6](Roxdrum%201.9.6): GLUE, a compressor on the mix
- [Roxdrum 1.9.5](Roxdrum%201.9.5)
- [Roxdrum 1.9.4](Roxdrum%201.9.4)
- [Roxdrum 1.9.3](Roxdrum%201.9.3)
- [Roxdrum 1.9.2](Roxdrum%201.9.2)
- [Roxdrum 1.9.1](Roxdrum%201.9.1)
- [Roxdrum 1.9.0](Roxdrum%201.9.0)
- **1.8.1**: `roxdrum-source.zip`, here at the top, as it was.

## Licence and credits

GPL-3.0-only. ROXDRUM is a modified [MemCard 1.0.2](https://github.com/alb-bis/MemCard), by alb:bis, and not an official MemCard release. It is built on
[fm1-base](https://github.com/charlesvestal/fm1-base) (Charles Vestal and others) and [felucca-bsp](https://github.com/hugelton/felucca-bsp) (Leo Kuroshita, Hügelton
Instruments). How BREAK is played follows CHOPPAH, by Laurens Profittlich; the 808 and 909 sounds are rendered from X0X. All of it, sound by sound:
[source/samples/CREDITS.md](source/samples/CREDITS.md). Not affiliated with M-VAVE.
