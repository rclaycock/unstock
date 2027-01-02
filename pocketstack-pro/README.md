<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../brand/pocketstack-pro-ivory.svg">
  <img src="../brand/pocketstack-pro-ink.svg" width="156" alt="PocketStack Pro">
</picture>

# PocketStack Pro for the LEKATO ME-05

**Offline experiment, version 0.4.** The experimental Play and Bench applications deliberately kept hardware outputs silent. The physical board, routing, power controls and recovery path remain unverified.

[mix.inc](mix.inc) combines the guitar with independent left and right backing channels after the effects. Both paths go through the master and a shared stereo peak limiter. [mixer.h](mixer.h) extracts the required 60032 helpers with the Pro timing changes. At 48 kHz, 48 samples of lookahead give one millisecond of latency. The gain limit at the join protects both adjacent blocks. Hold lasts 12 blocks and release has a 75 ms time constant.

[address.h](address.h) is the bank selector with the catalogue replaced by two constants. Address 65 is reserved. The short form uses one seven-bit value. A second value of one extends the address through 151. The function assumes a framed message and checks the payload bounds. It has no device transport.

Run `make test` in the repository root to exercise the address range and 500 mixer blocks with asymmetric peaks and a backing channel. The historical board experiment drew on [Open Stomp](https://github.com/JackMechem/open-stomp-firmware/tree/7ab9fe4f54149606c123b0c5e80a173cc29c9a7b). No board driver is included.

## Testing the library offline

The offline bench keeps a simulated bank separate from the factory bank. Test a slot by writing a synthetic item, reading its bytes back, removing it and checking that the slot is empty. Reopening the factory bank should return the original bytes. The bench also checks that a damaged file is rejected and that the offline page cannot open a network connection. These are software checks only.
