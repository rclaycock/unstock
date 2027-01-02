# Flick Portable for iPhone

The idea was to use a Pocket Master as the guitar input and stereo headphone output, with an iPhone in the middle running a larger effects chain.

[Stream.inc](Stream.inc) bridges the rate and block sizes. At 44.1 kHz the input clock advances by 147 on a 160-phase grid. After processing in 48-frame blocks at 48 kHz, the return uses a 147-phase table and a small FIFO. Both converters have 80 taps. At 48 kHz the converter stages are bypassed.

The [host test](../tests/check.c) replaces the rig with a unity loopback. It sends one second of a 1 kHz test signal in uneven chunks. Both input rates must result in 1,000 processing blocks, matching channels, the expected energy and no reported faults.

The original application reached an iPhone simulator. The real phone, cable and pedal round trip remains unverified. This folder contains the stream code only.
