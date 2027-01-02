# Nine effects for the Zoom MS-50G+

The Zoom port runs 16 frames at a time. Left and right sit in consecutive blocks on a 44.1 kHz bus. Each effect has its own state and history. [The desktop adapter](../host/zoom.c) compiles each header separately, supplies that memory and calls the render function with fixed dials. [render.c](../host/render.c) has the settings.

| Render name | Effect | Source |
| --- | --- | --- |
| `valve` | Valve Echo, full-rate stereo delay, valve stages and Width | [valveecho.h](valveecho.h) |
| `tape` | FlickTape+, two half-rate delay lines and up to three heads | [tapeplus.h](tapeplus.h) |
| `spring63` | Flick 63, pick-sensitive dispersion and an eight-line tank | [spring63.h](spring63.h) |
| `spring42` | Spring 42, the earlier compact tank | [spring.h](spring.h) |
| `verb` | Flick Verb, a cross-fed stereo tank | [verb.h](verb.h) |
| `brown` | Brown 61, harmonic tremolo with stereo spread | [brown61.h](brown61.h) |
| `trem` | Flick Trem, smooth, harmonic and rounded square voices | [trem.h](trem.h) |
| `ht` | Flick HT, linked stereo harmonic tremolo | [zoom.h](zoom.h) |
| `harm42` | Harm 42, dry signal plus a modulated band difference | [harm.h](harm.h) |

Try `zoom-trio` to run Valve Echo into Flick 63 and then Brown 61. The saved delay was 390 ms. Width 50 keeps the original stereo image. Move above 50 for stereo spread on a mono input. The desktop defaults use Width 50 for the echo and 65 for the tremolo.

On firmware 1.40 the saved chain read back with all three effects active. A timing check at echo Width 0, 50 and 100 found no excluded blocks. Across 50 readings the median was 23,139 ticks and the highest sampled total was 23,395 ticks for the three effects. These are meter readings, not a worst-case execution bound. The earlier delay comparison included analogue recordings. The Width update was checked through the host and the pedal controls.

The [Swift meter](../editors/DSPMeter.swift) checks a changing activity value so that a frozen number goes stale. Device packages, local effect IDs and backups are intentionally separate.
