# The first harmonic tremolo

The two bands move in opposite directions. Start with a low pass at 144 Hz and a high pass at 636 Hz. For a modulation value of m, multiply the low band by 1 + m and the high band by 1 − m. Sum them, then apply the high pass, low pass, low shelf and two peaks.

[The original C++](https://github.com/joulupukki/Flick/blob/e435cf8c7228b016faeaa31e72cc9dac4fce8592/src/tremolo_effect.cpp#L95-L175) is by Boyd Timothy. [The C port](flick_core.h) uses 13 floats of history per channel. Keep phase shared for linked stereo and give each channel its own zeroed state.

```c
#define FLICK_FS 48000
#include "flick_core.h"

static Flick channel;
static float phase;
float tick(float x) {
    float m = 1.25f * 0.55f * flick_sin(phase);
    phase += 3.5f / FLICK_FS;
    if (phase >= 1.f) phase -= 1.f;
    return flick_sample(&channel, x, m);
}
```

This simple example evaluates the sine every sample. The [Zoom implementation](../zoom/zoom.h) interpolates it over 16 frames. The multiplier of 1.25 means the quieter band can change polarity at depths above 80%. With depth at zero you still hear the filters. Use a dry mix for a transparent bypass.

[coefficients.py](coefficients.py) generates [coeff.h](coeff.h) for the actual processing rate. The original Daisy code runs its audio loop every other codec sample. These ports use the stated filter frequencies directly. Matching the response of a physical Daisy pedal remains an open question.
