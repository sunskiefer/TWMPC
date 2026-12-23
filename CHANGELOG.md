# Changelog

## 0.1.1 (2026-12-23)

Tested on an Akai Force with MPC OS 3.9.1, 2026-12-23. The aarch64 (Gen 2) and SDK builds have not been run on a device.

- **Touch from a remote screen viewer works.** 0.1.0 listened only to the machine's own touchscreen, so clicks from a viewer never reached PLAY, the steps, the voices or the folder browser. It now listens to every touchscreen, also one that appears later.
- **The pages show in a remote screen viewer.** They are painted into MPC's own picture on every machine (0.1.0 did that only on newer MPC OS), with the spare display layer as the fallback.
- **TRAUNWERK's own knobs are back:** the ring, the value arc and the dots that follow the value, drawn as in his code. His flat panels, grain display, danger squares and green playhead too. Only keys and buttons are raised.
- A finger on MPC's Q-Link panel or a pop-up no longer presses what lies under it.


## 0.1.0 (2026-12-23), not released
- First build: TRAUNWERK 1.0.0 on MPC OS.
