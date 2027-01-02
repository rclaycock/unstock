# How the Unstock builds fit together

The useful comparison started with three blocks. With delay, spring and tremolo all on, you can hear what each one is doing by keeping the settings still and moving the blocks.

| Order | What changes when you mute the strings |
| --- | --- |
| Tremolo → Delay → Spring | Each repeat carries the movement already on the original note |
| Delay → Tremolo → Spring | The tremolo moves the repeats as they enter the spring |
| Delay → Spring → Tremolo | The tremolo keeps moving everything left in the tail |

The [listening room](compare.py) isolates the last two positions by leaving out the delay. It makes the change easiest to hear on a short chord with space after it.

## From the first port to the stereo rigs

I started by porting the harmonic tremolo from [Boyd Timothy’s Flick](https://github.com/joulupukki/Flick). Unstock brings together the Stack builds that grew out of that experiment. Older pedal displays and screenshots still show the names used at the time.

**F01 and Stack HT.** The first pair used the same [filter design](core/) on two very different clocks. The Pocket Master experiment ran a mono block of 64 samples at 48 kHz. The Zoom version ran 16 samples per channel at 44.1 kHz. F01 was exercised under ARM emulation. The early Zoom comparison ran a desktop build of the callback. Those tests predate the later physical installations.

**Stack 6 on the full-size TONEX.** The first [OpenRig](https://github.com/askitcommv-bit/openrig-tonex-one) comparison covered all six permutations of the three blocks. Stack 5 added the Brown ’61 and Black ’63 pair. Stack 6 expanded the controls, routing, editor and effect library. The 60021 work tested when stereo calculations could be shared. Equal input alone is insufficient. The histories have to agree, the width has to be zero and the balance centred. At Width 65 the two channels keep running independently. See [the mirror check](tonex/f6_trem.h).

The 60025 experiments separated alternate control assignments from work on independent voices. By 60031, computer playback and guitar monitoring had separate controls at 48 kHz. [60032](tonex/) moved the high-speed USB interface to 96 kHz while retaining the 48 kHz effects clock. That distinction matters if you’re measuring time per callback or comparing a desktop render.

**Zoom Duo and Trio.** A two-effect reverb and tremolo setup grew into a three-slot chain. StackTape+ and Stack 63 were followed by the Brown 61 and Valve Echo ports. The later Width work left the saved 390 ms delay in place and allowed the display to show milliseconds. [The nine callbacks](zoom/) can be run independently, which makes it easier to compare the two delay designs.

## Fitting the rig into smaller devices

**PocketStack on the Pocket Master.** The 05.18 stereo experiment exposed the cost of running a drive, wide tape, spring and wide harmonic tremolo together. One combination reached 104% on the effects processor. The 05.19 branch returned to a mono signal in both ears and added peak protection at the output. The 05.21 work tested parametric gain offline. The installed 05.22 bank used 25 gain positions per voice. [05.22.1](pocketstack/) added the tuner on the controller side.

**Stack Mini on the Spark MINI G2.** Digital noise in the first build made playing tests essential. Stack 2 played spring and harmonic tremolo together cleanly on the sound tested. The next candidate was skipped. [PFM1](spark-mini/) kept the existing amp section and offered 20 drive choices and 41 post effects in the full device experiment. The most useful listening test was moving Brown ’61 while the spring was still ringing.

**PocketStack Pro.** The ME-05 experiment took a different route. The [mixer](pocketstack-pro/) places backing audio after guitar processing and shares peak protection across the two inputs. Amp changes were staged so downstream effects could keep their histories. The board assumptions and analogue output still need physical confirmation.

**Stack Portable.** The iPhone experiment moved the larger rig off the pedal. The challenge was getting from a 44.1 kHz USB stream to 48 kHz processing and back without losing samples at callback boundaries. The [streaming test](portable/) replaces the rig with a loopback so the timing can be checked by itself.

## What can be reproduced here

[The tests](TESTING.md) exercise the published components. Device measurements above come from individual development sessions. The catalogue, firmware packaging, full editors, recordings and recovery material remain outside this release.
