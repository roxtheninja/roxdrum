# Installing ROXDRUM

You need a computer with Chrome or Edge, and a USB data cable. You install it at your own risk.

1. Back up first what another firmware has saved: ROXDRUM does not read it, and may write over it.
2. Leave the FM-1 on, with the music stopped, connected straight to the computer. Close other MIDI programs.
3. Open the [install page](https://roxtheninja.github.io/roxdrum/install/) and press **Install**. Allow MIDI when the browser asks. "Also install m-bootloader" is
   not needed: it adds a recovery menu, and replaces M-VAVE's bootloader.
4. Do not unplug the FM-1 until it says DONE. If it stops halfway, plug it in again and press Install: it carries on.
5. If it does not start, switch it on while holding **OCT-**, and install again.

To go back, the same page puts M-VAVE's own firmware on the FM-1.

## Building it

[The workflow](../.github/workflows/build.yml) builds the package on GitHub, from this folder and fm1-base, at each push to `main`. It is under "Artifacts" of the run.
