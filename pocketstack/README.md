<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../brand/pocketstack-ivory.svg">
  <img src="../brand/pocketstack-ink.svg" width="156" alt="PocketStack">
</picture>

# PocketStack on the Pocket Master

The original F01 test put the Flick algorithm into a 48 kHz tremolo slot. The later PocketStack builds moved to a mono 44.1 kHz path. Both headphone channels receive the same signal.

The public host brings together the 05.13 effects source and the 05.22.1 tuner. It processes 64 samples at a time. [brown.h](brown.h) takes the state layout and gain lookup out of the full chain so [Brown ’61](brown61.h) can run on its own. [stack.c](stack.c) holds the fractional digital delay and Dattorro reverb. The delay line and reverb tank use half-precision storage. The Makefile maps the original ARM storage type to Clang’s `_Float16`.

Try `pocket-echo`, `pocket-plate` or `pocket-brown` with a 44.1 kHz take. For the spring order test, the [MINI host](../host/spark.c) supplies the reverb and the same PocketStack Brown callback runs on either side.

## Tuning

[tuner523.h](tuner523.h) reads a clean mono input, filters and decimates to 11,025 Hz and spreads a correlation search across callbacks. A sequence discontinuity clears the old reading. The 05.22.1 installation passed 63 settled USB readings across ten test notes, including drop D, and cleared on silence. Digital output muted and returned on exit. A fast telemetry poll timed out once. Coarse timer warnings also occurred outside the tuner. Analogue output was not measured in that session.

The public test generates 24 pitch cases and checks release after silence. The tuner retains GPL-3.0-only.

## Checking an effect before loading it

The newer PocketStack loader checks the whole file against the expected length and checksum for a supported revision. It then checks the header, model, version and payload checksum separately. A valid payload alone cannot establish that the package is for this target. After saving a local copy, reopen it and compare it with the validated original. These checks detect mistakes and corruption. They do not authenticate a publisher.

## Updating a live rig in 05.30.1

Use a stable effect ID and revision to identify a module. A library index can change after removal or reordering. Before removing an item, check saved rigs and live slots, including bypassed slots.

Build edits against the version you read. Keep the draft separate until the device accepts the complete change. If the live version has moved, read the rig again before merging edits. If a reply goes missing, read back the current state before retrying. A lost acknowledgement can follow a successful change.
