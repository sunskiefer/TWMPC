# TWMPC

**TRAUNWERK, the granular drum machine by trockenmoos, running on the Akai Force and the MPC. Open source.**

![TWMPC on the PATTERN page](docs/img/1-pattern.png)

> ## This is his instrument. We only ported it.
>
> **TRAUNWERK is the work of Christoph Campregher ([trockenmoos](https://www.trockenmoos.com/plugins/)).**
> The idea, the concept, the instrument, the sound, the **art and the whole look** are his: the colours, the moss, the knobs with their arc and drifting spores, the grain cloud, the spore network, the compost ring, the falls.
> TWMPC is the port of it to MPC OS, by L'Cronx. If you like what you hear and see, thank him first.
>
> **Original plugin (Windows, macOS, Linux):** <https://github.com/trockenmoos-droid/traunwerk> · <https://www.trockenmoos.com/plugins/>

| | |
|---|---|
| **Version** | 0.1.1, a port of TRAUNWERK 1.0.0 |
| **Kind** | Instrument (drum machine), VST2 for MPC OS |
| **Tested** | Akai Force, MPC OS 3.9.1 (2026-12-23) |
| **Not yet tested** | Gen 2 MPCs (aarch64) and the SDK package for MPC OS 3.10.1 and later: both are built and checked in an emulator only |
| **Licence** | GNU AGPL-3.0, the same as the original. All source is here |

**Contents:** [Who made what](#who-made-what) · [What it is](#what-it-is) · [The pages](#the-pages) · [Your own samples](#your-own-samples) · [Presets](#presets) · [Playing it](#playing-it) · [Install](#install) · [What the port changes](#what-the-port-changes) · [How the port works](#how-the-port-works) · [Build it yourself](#build-it-yourself) · [Tests](#tests) · [Known limits](#known-limits) · [Licence](#licence)

## Who made what

| Part | Whose work |
|---|---|
| Idea, concept, testing of TRAUNWERK | **Christoph Campregher (trockenmoos)** |
| Art and look: colours, knobs, displays, panels, logo type | **trockenmoos** |
| Sound engine, sequencer, sandpile, network, compost, imprint, randomizer, Traun Falls | **trockenmoos**; its code was written by Claude (Anthropic) in conversation with him, as his README says |
| The ten TRAUNWERK presets and the built-in drum sounds | **trockenmoos** |
| Port to MPC OS: pages, touch, folder browser, screen drawing, packaging | L'Cronx |
| Raised keys and buttons (the only change to the look) | L'Cronx |
| The 72 presets in the L'CRONX folder | L'Cronx |
| MPC plugin wrapper and release tools | [open-mpc / sd88me](https://github.com/open-mpc/mpc-vst-plugins) |

His source files are in [`upstream/`](upstream), **unchanged**, at the commit named in [`upstream/COMMIT`](upstream/COMMIT). The port compiles those very files.

## What it is

Eight drum voices that aren't sample players: **every hit is a cloud of grains**, and the sequencer has a few things other drum machines don't.

- **Two layers per hit.** STRIKE plays the first milliseconds straight, so the attack stays sharp. BODY is the grain cloud behind it. DECAY thins out the grains instead of fading the volume.
- **Avalanche.** Sand falls on the 8 × 16 grid. A full cell tips into its neighbours and leaves ghost notes: long calm, then a fill.
- **Mycelium.** Threads between voices. When one plays, others can grow a hit out of it.
- **Compost.** The kit feeds on its own last four seconds.
- **Weathering.** Voices wear out with every hit and recover in the rests.
- **Imprint.** Takes a kit, a groove and a rough pattern from any recording.
- **Breadcrumbs.** A randomizer whose throws leave a trail you can morph along.
- **Traun Falls.** Time that bends inside the bar while every downbeat stays put, with stutters, shuffled and frayed steps.
- **Polymeter.** Each row has its own length.

## The pages

The original is one large window. Here its controls are spread over ten pages. The pictures are drawn by the plugin's own ARM code.

| | |
|---|---|
| **PATTERN**: 8 × 16 steps, accents, row lengths, mute, solo, lock<br>![PATTERN](docs/img/1-pattern.png) | **BODY**: the grain cloud of the selected voice<br>![BODY](docs/img/2-body.png) |
| **STRIKE**: attack, bite, tone, wear, level, pan<br>![STRIKE](docs/img/3-strike.png) | **AVALANCHE** (tab SLIDE): the sandpile<br>![AVALANCHE](docs/img/4-avalanche.png) |
| **MYCELIUM**: the spore network<br>![MYCELIUM](docs/img/5-mycelium.png) | **COMPOST**: feedback and weathering<br>![COMPOST](docs/img/6-compost.png) |
| **IMPRINT**: a kit and groove from a recording<br>![IMPRINT](docs/img/7-imprint-loaded.png) | **BREADCRUMBS** (tab CRUMBS): roll and morph<br>![BREADCRUMBS](docs/img/8-breadcrumbs-rolled.png) |
| **TRAUN FALLS** (tab FALLS): bent time<br>![TRAUN FALLS](docs/img/9-traun-falls.png) | **MASTER**: presets, saving, play, tempo, drive<br>![MASTER](docs/img/10-master.png) |

The displays are live: grains, sand, playhead, spores, wear and the knobs' arcs and dots move as it plays.

## Your own samples

![The folder browser](docs/img/browser-folder.png)

SAMPLE on BODY or STRIKE opens a folder browser.

- It lists the **internal drive, SSD, SD card and USB drives**, and goes into any folder and back up again. The path at the top is buttons.
- **WAV, AIFF, FLAC, OGG and MP3.**
- The data wheel moves through the list, HEAR plays the sound while you hold it, LOAD puts it on the voice.
- **Loaded sounds are saved inside the MPC project**, as in the original.

## Presets

82 presets, plus your own.

- **TRAUNWERK folder: his ten**, straight from his code. Only the names are in English: Init, Moss Minimal, Drum Women, Steeg Sawmill, Bell Runners, Avalanche Slope, Mycelium Web, Compost, Krippenstein Breaks, Traun Falls.
- **L'CRONX folder: 72 made for this port**, from Croydon Warehouse to Hollow Log. Patterns and settings by L'Cronx, played by his engine with his built-in sounds. There are no sample files in the plugin.
- **USER folder: yours.** SAVE on MASTER adds a kit, with its samples inside. There is no limit on how many.

## Playing it

- **Follows MPC's play and tempo.** With MPC stopped, PLAY in the plugin runs it on its own BPM.
- **Pads and MIDI notes play the voices:** kick 36, snare 38, clap 39, hat 42, open 46, tom 45, wood 37, bell 56. Any other note plays voice (note − 36) mod 8.
- **Q-Links** follow the page. The **data wheel** moves the knob you touched last, or the list when the browser is open.
- **Automation:** all 133 of the original's parameters. MIDI CC 20-35 and NRPN work too.
- **Touch** works from the screen and from a remote screen viewer.

Everything in detail, and a table of his German names beside the English ones: **[user guide](docs/USER-GUIDE.md)**.

## Install

Download from [Releases](../../releases):

| File | For |
|---|---|
| `TWMPC-0.1.1-mpc-armv7.zip` | **Akai Force and Gen 1 MPCs** |
| `TWMPC-0.1.1-mpc-aarch64.zip` | Gen 2 MPCs |
| `TWMPC-0.1.1-mpc-sdk.zip` | MPC OS 3.10.1 and later, both processors in one folder |

1. You need root shell access (SSH) on the device.
2. Copy the zip over, unzip it and run `sh install.sh` as root. It backs up `MPC.settings`, adds the plugin and **restarts MPC**, so save your project first.
3. Add a plugin track and pick **TWMPC**.

`sh uninstall.sh` takes it out again. Updates and uninstalling leave your own kits alone. More in `INSTALL.md` inside the zip. Back up first and use it at your own risk.

## What the port changes

The aim was to leave it as it is. These are all the differences:

- One window became ten touch pages with large text and controls.
- The words are in English.
- Keys and buttons are raised. Knobs, panels, displays and colours keep his look.
- Mouse gestures became touch: ACCENT, LENGTH and CLEAR are buttons, CUT removes threads.
- Added: the folder browser, MP3, the L'CRONX presets, saving your own kits.

The sound code is not changed.

## How the port works

- **Engine.** His processor, engine, presets and imprint are compiled from `upstream/Source` for ARM with the headless modules of JUCE 8.0.15. A small stand-in for JUCE's parameter class ([`src/shim`](src/shim)) replaces the part that needs a desktop. It keeps the original's parameter names and state format.
- **Host.** [`src/engine.cpp`](src/engine.cpp) connects it to MPC through open-mpc's VST2 wrapper: transport, tempo, notes, parameters, project state, presets.
- **Pages.** [`src/ui.cpp`](src/ui.cpp) draws his look in software and redraws only what changed. MPC keeps its own (invisible) knobs underneath, so touch, focus, data wheel and Q-Links behave as in any MPC plugin.
- **Screen.** [`src/screen.c`](src/screen.c) and [`src/frame_hook.c`](src/frame_hook.c) paint the pages into MPC's own picture just before it is shown, and never over MPC's pop-ups or Q-Link panel. If that isn't possible they use a spare display layer. This is L'Cronx's [MPC screen overlay framework](https://github.com/sunskiefer/MPC-os-screen-overlay-drawing-and-usage).
- **Touch.** Read directly from every touchscreen the system has.

| Folder | What is in it |
|---|---|
| `upstream/` | TRAUNWERK 1.0.0, unchanged |
| `src/` | The port |
| `layout/` | Where every control sits, in one text file |
| `data/` | Button art, font, the L'CRONX presets |
| `tools/` | Scripts that make the skin, the parameters and the art |
| `tests/` | The tests below |
| `third_party/` | MPC wrapper, release tools, stb |
| `docs/` | User guide and pictures |

## Build it yourself

You need Linux, Python 3 with Pillow, numpy and scipy, Zig (`pip install ziglang`), gcc, and a checkout of [JUCE 8.0.15](https://github.com/juce-framework/JUCE/tree/8.0.15).

```bash
git clone https://github.com/sunskiefer/TWMPC && cd TWMPC
export JUCE=/path/to/JUCE-8.0.15
./build.sh                  # Force and Gen 1 (armv7)
ARCH=aarch64 ./build.sh     # Gen 2
./release.sh                # all three zips, into dist/
```

To move a control, change `layout/layout.txt` (`id x,y,w,h`) and build again.

## Tests

`tests/run.sh` runs the ARM code under `qemu-arm`:

- the pages, the browser, loading and saving,
- the packaged plugin on a pretend Force with a display, a touchscreen and a remote viewer: presses, all ten pages, MPC's panel on top.

`tests/host.cpp` loads the packaged plugin as a host does: all 82 presets sound and none clips, projects come back the same, it starts on the first beat and is silent when stopped.

## Known limits

- Gen 2 MPCs and MPC OS 3.10.1 and later are untested. Reports are welcome in [Issues](../../issues).
- Processor load on the device has not been measured.
- MPC OS 3.x only.

For the desktop plugin, please go to [the original](https://github.com/trockenmoos-droid/traunwerk). For anything about the MPC port, write here, not to him.

## Licence

**GNU Affero General Public License 3.0**, as the original: see [LICENSE](LICENSE). The complete source of the released plugin is in this repository. There is no warranty.

Included work by others keeps its own licence ([THIRD-PARTY.txt](THIRD-PARTY.txt)): JUCE (used under its AGPL-3.0 option), the MPC wrapper and release tools (MIT, sd88me and contributors), stb (public domain / MIT) and Liberation Sans (SIL Open Font License 1.1). L'Cronx's screen overlay code is given under AGPL-3.0 in this project.

Akai, Force and MPC are trademarks of their owners. This project is not affiliated with or endorsed by them.

Port by L'Cronx · [more plugins](https://sunskiefer.github.io) · [Ko-fi](https://ko-fi.com/lcronx)
