# TWMPC user guide

TRAUNWERK is the instrument, the sound and the art of Christoph Campregher (trockenmoos): <https://github.com/trockenmoos-droid/traunwerk>. TWMPC is only its port to MPC OS, by L'Cronx. This guide is for version 0.1.1.

## Playing it

- Press PLAY on the Force / MPC: the pattern follows its tempo. PLAY in the plugin runs it on its own BPM while MPC is stopped.
- Pads play the voices: kick 36, snare 38, clap 39, hat 42, open 46, tom 45, wood 37, bell 56. Any other note plays voice (note − 36) mod 8. The hat chokes the open hat.
- Q-Links follow the page. The data wheel moves the knob you touched last.

## PATTERN

- Tap a step: off, hit, accent. Drag to paint.
- **ACCENT**: taps write accents. **LENGTH**: tap a row's last step. **CLEAR**: tap a row to empty it. **STEP** goes back to normal.
- Tap a voice's name to select and hear it. **M** mutes, **S** solos, the **padlock** protects the row from the randomizer, the trail, erosion and Imprint.
- Small dots are sand, rings are ghost notes, the bar under a name is its wear. Q-Links: the eight levels.

## BODY and STRIKE

The selected voice. STRIKE is the first few milliseconds, played straight; BODY is the grain cloud behind it. Dots show the last hit's grains: time across, place in the sample up. **SAMPLE** loads your own sound (the first 2.5 seconds), **BUILT-IN** goes back.

## AVALANCHE (tab SLIDE)

FEED drops sand on the grid. When a cell holds THRESHOLD grains it tips into its neighbours and leaves ghost notes (GHOSTS: how loud). EROSION lets avalanches change steps for good. **AVALANCHE!** forces one.

## MYCELIUM

Tap a voice, then another: a thread from the first to the second. Tap the same pair again: weak, mid, strong, off. When the first plays, the second may follow after the delay (1/32 to 1/8). AMOUNT is how often. **CUT**, then a voice, removes its threads.

## COMPOST

COMPOST mixes in grains from the machine's own last 4 seconds. **FRESH** empties it. WEATHERING shows how worn each voice is; RECOVERY is how fast it heals. How fast it wears is WEAR on STRIKE.

## IMPRINT

**LOAD IMPRINT** listens to a recording (the first 60 seconds) and takes a kit, a groove and a rough pattern from it. Locked rows are left alone. GROOVE sets how much of its timing is used, SWING adds swing.

## BREADCRUMBS (tab CRUMBS)

**ROLL THE DICE** changes the PATTERN, the SOUND or ALL, by AMOUNT. Every roll leaves a crumb. Drag along the trail to morph between them.

## TRAUN FALLS (tab FALLS)

On or off with the big button. WARP bends time inside each bar (every bar still starts on the beat), STUTTER repeats hits, SHUFFLE reads steps from elsewhere in the row, FRAY makes every hit a little different.

## MASTER

Presets: < and > step through them, the name opens the list. **SAVE** makes KIT 001, 002 and so on, with your samples inside; they are in USER. BPM is used only while MPC is stopped.

## The browser

- Tap a folder to open it. **UP** goes back one folder. The path at the top is buttons: tap any part to go back to it. DRIVES lists the internal drive and everything plugged in.
- The data wheel moves the selection; dragging scrolls. **HEAR** plays the sound while held. **LOAD** loads it.
- Every voice, and Imprint, opens where it was last used.
- In USER, **DELETE** asks once more (SURE?) before removing a kit.

## His names and ours

| Original | Here |
|---|---|
| ANSCHLAG / KÖRPER | STRIKE / BODY |
| LAWINE, SCHWELLE, WARNSTUFE | AVALANCHE, THRESHOLD, DANGER LEVEL |
| MYZEL, MENGE | MYCELIUM, AMOUNT |
| KOMPOST, FRISCH | COMPOST, FRESH |
| VERWITTERUNG, ERHOLUNG | WEATHERING, RECOVERY |
| ABDRUCK | IMPRINT |
| BROTKRUMEN, WÜRFELN, Krümel | BREADCRUMBS, ROLL THE DICE, crumbs |
| MUSTER / KLANG / ALLES | PATTERN / SOUND / ALL |
| TRAUNFALL: STOTTERN, UMSCHICHTEN, ZERFASERN | TRAUN FALLS: STUTTER, SHUFFLE, FRAY |
| HOLZ, GLOCKE | WOOD, BELL |
| Moos Minimal, Trommelweiber, Sägewerk Steeg, Glöckler | Moss Minimal, Drum Women, Steeg Sawmill, Bell Runners |
| Lawinenhang, Myzelgeflecht, Kompost, Traunfall | Avalanche Slope, Mycelium Web, Compost, Traun Falls |

## Your own layout

Make `data/user/layout.txt` in the plugin's folder, in the form of `data/layout.txt` (`id x,y,w,h` under each page's name). Updates keep it. It moves what the plugin draws and its own buttons; a knob's touch place is in the skin, so for moved knobs the plugin has to be built again.
