# Variable gain without loading another amp

[gain.h](gain.h) isolates the gain control from Flick 60032. Six rows describe the parts of a model that change with the knob. The anchor positions are 11, 12, 14, 15, 17 and 18 in the engine’s internal scale.

Within each interval a polynomial adjusts the level of 72 interpolated terms. Another 49 terms are interpolated directly. That leaves the rest of the 1,871-float working buffer alone. The update moves at most 0.025 units per call before settling at the target.

The public example uses a plain float array and synthetic rows. [The test](../tests/check.c) checks the midpoint, the number of changed values and the sweep to the last anchor. Callers supply initialised data and finite positions within the anchor range. The functions assume those preconditions.

There are no trained weights in this example. It demonstrates how we move between settings. It cannot produce an amp sound on its own.
