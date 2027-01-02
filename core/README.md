# The first harmonic tremolo

The two bands move in opposite directions. Start with a low pass at 144 Hz and a high pass at 636 Hz. For a modulation value of m, multiply the low band by 1 + m and the high band by 1 − m. Sum them, then apply the high pass, low pass, low shelf and two peaks.

[The original C++](https://github.com/joulupukki/Flick/blob/e435cf8c7228b016faeaa31e72cc9dac4fce8592/src/tremolo_effect.cpp#L95-L175) is by Boyd Timothy. [The C port](stack_core.h) uses 13 floats of history per channel. Keep phase shared for linked stereo and give each channel its own zeroed state.

```c
#define STACK_FS 48000
#include "stack_core.h"

static Stack channel;
static float phase;
float tick(float x) {
    float m = 1.25f * 0.55f * stack_sin(phase);
    phase += 3.5f / STACK_FS;
    if (phase >= 1.f) phase -= 1.f;
    return stack_sample(&channel, x, m);
}
```

This simple example evaluates the sine every sample. The [Zoom implementation](../zoom/zoom.h) interpolates it over 16 frames. The multiplier of 1.25 means the quieter band can change polarity at depths above 80%. With depth at zero you still hear the filters. Use a dry mix for a transparent bypass.

[coefficients.py](coefficients.py) generates [coeff.h](coeff.h) for the actual processing rate. The original Daisy code runs its audio loop every other codec sample. These ports use the stated filter frequencies directly. Matching the response of a physical Daisy pedal remains an open question.

## Checking a signal plan before compiling

[The layout validator](signal_plan.py) extracts the memory checks from Stack Builder 53. It runs without a compiler or pedal. Each instruction holds an operation number, three input indices, a state offset, a state length and a destination index. Values and processor state share one buffer. Offsets count float words, not bytes.

Run this from the repository root.

```python
from core.signal_plan import validate

values = [0, 1, 0, 0]
nodes = [
    22, 0, 1, 0, 4, 1, 2,
    29, 2, 1, 0, 5, 99, 3,
]
assert validate(1, values, nodes, 104, 3) == 100
```

The first node owns word 4. The second owns words 5 through 103. Move the second start back to 4 and both nodes would write the same word. The check rejects that layout. Passing it establishes the shape of the buffer only. Audio behaviour, processing cost and target compatibility need separate tests.
