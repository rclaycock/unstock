# Unstock

Open-source guitar effects, firmware components and editor tools for the gear you already own.

I wanted to hear what would happen if I moved a harmonic tremolo from one side of a spring reverb to the other. That turned into a series of builds for the pedals and amps I use.

Try playing a chord and stopping it dead. Put Brown ’61 before Stack 63 and the spring reverb rings out naturally. Swap them over and you can hear the tremolo working on the tail, long after you’ve muted the strings.

You can try that here with your own guitar recording. The little listening room lets you switch between A, B and the dry take at the same point in the phrase.

Unstock is an independent project by Rupert Laycock in Melbourne. It started with [Boyd Timothy’s Flick](https://github.com/joulupukki/Flick). [OpenRig](https://github.com/askitcommv-bit/openrig-tonex-one) made the early work on the full-size TONEX Pedal possible. There’s a longer list of [people and projects to thank](CREDITS.md).

## Have a listen

Use a recent Clang with half-precision float support, Make and Python 3.10 or later. The examples use the Python standard library. No pedal, plug-in, login or amp library is needed.

```sh
git clone https://github.com/rclaycock/unstock.git
cd unstock
make test
python3 compare.py guitar.wav comparison.html
```

Replace `guitar.wav` with your own mono or stereo PCM WAV. Open `comparison.html` in your browser and start with the volume low. Press **Space** to play, **A** or **B** to switch, and **D** to hear the input. Click the waveform to move through the take.

| Input | Comparisons |
| --- | --- |
| 44.1 kHz | Brown ’61 either side of Stack 63, Harm 42 against Stack HT, StackTape+ against Valve Echo |
| 48 kHz | Brown ’61 against Black ’63, HT Original against Stack harmonic |

The page takes six seconds, adds two seconds for decay and embeds your audio locally. Use `--start 12` to start twelve seconds into a recording. Leave matching on for the first listen, then turn it off to hear the level differences. Keep generated pages private if you want the audio to stay private.

To render a whole take, choose one of the 25 options in `python3 listen.py --help`. These examples use different input rates.

```sh
python3 listen.py zoom-trio guitar-44100.wav trio.wav --tail 4
python3 listen.py brown61 guitar-48000.wav brown.wav
```

## The Stack builds

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="brand/stack-ivory.svg">
  <img src="brand/stack-ink.svg" width="156" alt="Stack">
</picture>

[The build notes](BUILDS.md) follow the first tremolo port through to the stereo rigs and the move back to mono on PocketStack. The notes keep the build names used at the time.

| Project | What you can use here | Where the device work got to |
| --- | --- | --- |
| [Harmonic tremolo](core/) | Harmonic tremolo and filter generator | Shared C port at 44.1 and 48 kHz |
| [Stack Six](stack-six/) · TONEX Pedal | Six stereo tremolos, Faust graphs, valve curves and output conversion | 60037 installed on a full-size IK129. [Browsing notes](stack-six/) |
| [Zoom MS-50G+](zoom/) | Nine stereo effects and Valve Echo → Stack 63 → Brown 61 | Saved chain read back on 1.40 |
| [PocketStack](pocketstack/) · Pocket Master | Brown ’61, delay, plate and a monophonic tuner | 05.30.1 installed. [Library checks](pocketstack/) |
| [Stack Mini](stack-mini/) · Spark MINI G2 | Mono Stack 63, three delays and the effect order comparison | S5B tested on one MINI G2. [Bluetooth results](stack-mini/) |
| [PocketStack Pro](pocketstack-pro/) · LEKATO ME-05 | Stereo mixer, lookahead limiter and address mapping | Offline experiment only |
| [Parametric amps](parametric/) | Six-point gain interpolation with synthetic data | Taken from the 60032 model controls |
| [Stack Editor](editors/) | Swift metering, dial handling and validation | Isolated checks from the Mac and iPhone editors |

## What’s in this release

These are the reusable parts of the builds, with a desktop host and tests. Our development amp library stays private. No captures, model weights, cabinet responses, recorded performances or vendor firmware are included.

There are **no installers or flashable images**. The hardware notes describe individual builds tested here. The desktop renders use the effect code with a new host and fixed starting settings. They bypass the converters, amp, cabinet, physical controls and the rest of the hardware signal path. They cannot establish compatibility with another unit.

If you’re working on something similar, I’d love to hear how you get on. [Test notes and contributions](TESTING.md) · [Credits and licences](CREDITS.md) · [GPL v3](LICENSE)
