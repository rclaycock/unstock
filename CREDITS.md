# People and projects

The first thing I wanted was a particular sound. Having other people’s working code to read, and being able to hear how they’d approached it, made a huge difference. Thank you to everyone who made that possible.

## Code in this collection

* [Boyd Timothy’s Flick](https://github.com/joulupukki/Flick/tree/e435cf8c7228b016faeaa31e72cc9dac4fce8592), copyright 2025 and 2026 Boyd Timothy, GPL-3.0-or-later. The [harmonic tremolo](https://github.com/joulupukki/Flick/blob/e435cf8c7228b016faeaa31e72cc9dac4fce8592/src/tremolo_effect.cpp#L95-L175) and [filters](https://github.com/joulupukki/Flick/blob/e435cf8c7228b016faeaa31e72cc9dac4fce8592/src/flick_filters.hpp) are the starting point for the C port, the Flick HT and Trem voices and the harmonic branch in the TONEX models. The PocketFlick delay and reverb ports also draw on Flick.
* [Valley Audio Soft and Dale Johnson](https://github.com/ValleyAudio/ValleyRackFree) developed Plateau. The Dattorro tank came through Flick’s PlateauNEVersio implementation. See the [licence](notices/Plateau-licence.md) and [additional notices](notices/Plateau-notices.md).
* [DaisySP](https://github.com/daisyaudio/DaisySP) informed PocketFlick’s fractional delay and smoothing. [MIT and accompanying notices](notices/DaisySP-licence.txt).
* The StompLibrary contributors wrote [Harm 42](zoom/harm.h) and [Spring 42](zoom/spring.h). Both remain under the [StompLibrary MIT licence](notices/StompLibrary-MIT.txt).
* [Faust](https://github.com/grame-cncm/faust) was used to express and compile the per-sample equations in the TONEX tremolos. The graphs, hand-written scheduling code and generated kernels are separate parts of the work.

## Hardware, editors and supporting research

These are sources for the wider builds. Their firmware, apps and driver trees are outside this collection.

| Project | What it helped with |
| --- | --- |
| [OpenRig](https://github.com/askitcommv-bit/openrig-tonex-one/tree/v1.5.16) | Full-size IK129 board and clock documentation, early routing comparisons, controller protocol and the model parser. The [switching work](https://github.com/askitcommv-bit/openrig-tonex-one/pull/145) also gave us a useful comparison for peak loads |
| [pmaudio](https://github.com/0TheRain0/pmaudio/tree/4539c863c6081094541b5d3e4eb7bd6b3bcb6220) and [Molecular](https://github.com/nzimas/molecular/tree/440285354e2fc9554b965119d7f2077597bac055) | Pocket Master startup, board layout, controls, the two processors and USB audio feedback |
| [OpenGP5](https://github.com/OpenGP5/OpenGP5/tree/e373ae304306b8794747987f976aec5764cedcb1) and [Petabyte’s font](https://github.com/petabyt/font) | Polled transfer pattern, peripheral references and the small display font |
| [Open Stomp](https://github.com/JackMechem/open-stomp-firmware/tree/7ab9fe4f54149606c123b0c5e80a173cc29c9a7b) | Driver subset and the Tiny Stomp comparison for the offline ME-05 experiment |
| [Zoom Explorer](https://github.com/thammer/zoom-explorer) and [stomphacks](https://github.com/thammer/stomphacks) | Current-patch and display handling in StompLibrary, and the starting point for custom MS+ effects |
| [Zoom-Effects](https://github.com/goldcider/Zoom-Effects) and [zoom-zt2](https://github.com/mungewell/zoom-zt2) | Model lists and cross-checks for the Zoom library |
| [Ignitron](https://github.com/stangreg/Ignitron), [PGSparkLite](https://github.com/richtamblyn/PGSparkLite), [Soundshed](https://github.com/soundshed/soundshed-app) and [SparkIO](https://github.com/paulhamsh/SparkIO) | Spark control names, parameter comparisons, Bluetooth protocol notes and message handling |
| [Guitarix](https://github.com/brummer10/guitarix), [Stone Phaser](https://github.com/jpcima/stone-phaser) and [Dataforte Audio](https://github.com/dataforte-audio) | Circuit references for separate drive, phaser and modulation experiments |
| [Airwindows](https://github.com/airwindows/airwindows) and [Resilio Versio](https://github.com/jeffebauer/resilio-versio) | Earlier Zoom space and spring experiments outside the nine effects here |

## Licence and changes

Rupert Laycock, 27 December 2026. Development and testing with OpenAI Codex. The porting work includes converting signal paths to C, changing sample rates and block sizes, adapting controls, and separating the effects from the hardware. This release adds a desktop renderer, listening comparisons, synthetic tests and standalone Swift examples.

Unless a file carries a different notice, the new code is available under the [GNU General Public License version 3 or later](LICENSE). [The PocketFlick tuner](pocketflick/tuner523.h) is GPL-3.0-only. Use GPL version 3 for the test executable that combines the tuner with the other GPL components. Existing notices and permissive licences remain in force. The code comes without warranty.

Flick Projects is independent of the original Flick pedal, OpenRig and the manufacturers. Device names identify the hardware used or investigated. No endorsement is implied.
