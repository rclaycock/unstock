<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../brand/stack-6-ivory.svg">
  <img src="../brand/stack-6-ink.svg" width="156" alt="Stack Six">
</picture>

# Stack Six on the full-size TONEX Pedal

The first listening test used [OpenRig v1.5.16](https://github.com/askitcommv-bit/openrig-tonex-one/tree/v1.5.16) to compare six orders of tape, spring and tremolo. The later Stack builds used their own signal path. This work does not add an effect to IK’s factory software.

## Six voices at 48 kHz

| Render name | What to listen for |
| --- | --- |
| `sine` | Smooth amplitude change |
| `harmonic` | Opposing filtered bands from Boyd Timothy’s design |
| `opto` | A more abrupt pulse |
| `original` | An earlier three-band sound with the middle held steady |
| `brown61` | Two bands with a shared bias response |
| `black63` | Lamp and photocell attack and recovery |

[The C implementation](f6_trem.h) is the 60032 version. [The host](../host/tonex.c) loads the shared [tables](valve_tables.h) first. Call `f6tm_init` with a fresh state before switching families, validate controls with `f6tm_valid` and pass separate 48-frame float channels to `f6tm_post48`. The listening tool starts each file with zeroed state and the built-in defaults.

The [Faust models](Models/) show the sample equations from the earlier 60021 work. The C header also includes the control schedule and later optimisations. The graphs alone do not regenerate the entire header. [curves.py](FiveTrem/curves.py) models the oscillator and valve current, [contour.py](Six/contour.py) the inverse slope and [echo_curves.py](Six/echo_curves.py) the echo stages. These are circuit approximations.

## 60032 hardware notes

One full-size IK129 booted 60032 and retained its saved settings. The guitar engine ran at 48 kHz. [half32.h](half32.h) converts blocks to 96 kHz. The USB interface exposed stereo 24-bit audio at 96 kHz on a high-speed connection. Computer playback joined after the guitar effects, with a separate level.

The Mac ran two silent duplex checks for 8 and 22 seconds. Capture dropped 320 and 704 frames respectively during startup. The longer run stayed at 704 through the final in-stream reading. The codec reported no overrun, underrun or late blocks. One subsequent MIDI open timed out. The editor later reconnected. This run did not measure analogue latency or assess the sound.

The [OpenRig board notes](https://github.com/askitcommv-bit/openrig-tonex-one/blob/v1.5.16/tonex-one/nam-a2/docs/ik129.md) and published clock settings were particularly useful in understanding which side supplies the audio clocks.

## Stack Six design note for a gated reverb

A hard gate after a reverb can chatter as a sustained note passes back and forth across the threshold. In the newer experiment, the detector listens to the input independently of the level feeding the reverb. An attack opens the gate. A lower threshold can keep it open as the note decays. Changing sensitivity then changes how hard you need to pick without driving the reverb harder.

For a timed release, stop sending new signal to the tank when the gate closes and fade the existing wet output. Try a loud synthetic pulse followed by a quiet one during the fade. The second pulse should pass through the dry path without starting a new wash. Compare that with a hard cut. The desktop host in this repository does not include this experimental reverb.

## Browsing in 60037

At Home, turn PARAMETER left for saved rigs or right for amps. Changing lists leaves the current sound alone. Turn PRESET to select an entry. Both lists skip empty slots and wrap at the ends. Recalling a rig replaces unsaved edits. With no saved rigs the pedal starts in the amp list.

The desktop example still targets the earlier processing core. The [signal plan example](../core/signal_plan.py) shows how the newer builder checks memory allocation before compiling a design.
