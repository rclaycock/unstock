# Variable gain without loading another amp

[gain.h](gain.h) isolates the gain control from Stack Six build 60032. Six rows describe the parts of a model that change with the knob. The anchor positions are 11, 12, 14, 15, 17 and 18 in the engine’s internal scale.

Within each interval a polynomial adjusts the level of 72 interpolated terms. Another 49 terms are interpolated directly. That leaves the rest of the 1,871-float working buffer alone. The update moves at most 0.025 units per call before settling at the target.

The public example uses a plain float array and synthetic rows. [The test](../tests/check.c) checks the midpoint, the number of changed values and the sweep to the last anchor. Callers supply initialised data and finite positions within the anchor range. The functions assume those preconditions.

There are no trained weights in this example. It demonstrates how we move between settings. It cannot produce an amp sound on its own.

## Building a gain sweep

Keep the six anchor rows in a fixed order. Use the two rows bracketing the requested position and divide the distance from the lower anchor by the interval width. The widths vary. A position of 13 is halfway between 12 and 14, while 14.5 is halfway between 14 and 15.

For a synthetic test, fill each row with its one-based row number. Set the constant term of every interval polynomial to two and the other terms to zero. At 13 the second and third rows give 2.5. The scaled group should read 5 and the direct group should read 2.5. At 14 both intervals must agree. When fitting a different polynomial per interval, check that its value at one matches the next polynomial at zero to avoid a step at the join.

Initialise the buffer at the starting position before calling `slide`. It returns immediately when the position already equals the target. Each call then takes 9.5% of the remaining distance, capped at 0.025 in either direction, and snaps to the target below 0.00005. The caller sets the update cadence, so smoothing time depends on how often it runs.
