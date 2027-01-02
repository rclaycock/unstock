# Testing Unstock

Run these from the top of a clean checkout.

```sh
make test
make editors
```

The first command uses Clang, Make and Python. The second is optional and uses Swift. Neither command opens MIDI, USB, Bluetooth or the audio output. The desktop checks were run on Apple silicon. Other platforms are unverified.

## What the tests measure

[The C tests](tests/check.c) exercise pitch, limiter peaks, the address map, oscillator error, control validation and gain interpolation. [The Python checks](tests/verify.py) run every render option in a separate process. Inputs are generated test signals.

| Check | Result on the release checkout |
| --- | --- |
| 25 impulse renders | Finite, non-silent and different from the input |
| Stack HT, 90 Hz and 4 kHz | Power correlation −0.9845 over 100 ms windows |
| Brown ’61 before and after Stack 63 | RMS difference 0.00001504 across the two tails, 0.5 to 1 second after the impulse |
| PocketStack tuner | 24 synthetic note and detuning cases within one cent, then release on silence |
| PocketStack Pro limiter | Highest observed sample 0.891251 across 500 test blocks |
| WAV handling | Mono and stereo, 16, 24 and 32 bit PCM, sample rate rejection and overwrite protection |

For the band test we send two separate tones at the same starting phase and compare their power envelopes. Negative correlation means that when the low tone gets louder the high one tends to get quieter. The tail measurement demonstrates an order difference on a specific impulse. It is not a measure of preference.

## Listening and contributing

[listen.py](listen.py) outputs stereo 16-bit PCM, preserves the input rate and pads the end for decay. It trims the whole file if the peak exceeds 0.98 and prints the gain used. [compare.py](compare.py) builds a standalone page from the [listening room template](host/player.html.in). It keeps the takes aligned, switches via a short crossfade and compensates for render trims. Matching uses RMS over six seconds including any silence. Record a short phrase with a clear stop.

Changes to default controls belong in [the host](host/). A useful issue includes the render name, OS, compiler, sample rate, an input anyone can generate, what you expected and what happened. Please keep backups, device identifiers and third-party audio out of issues and pull requests.

[Signal plan checks](core/signal_plan.py) run with `make test`. The synthetic example combines fixed and variable state allocations. Negative cases cover malformed instructions, invalid indices, overlapping state, unused memory, non-finite values and an incorrect output slot.

## Comparing two effect implementations

For a two-stage drive, check each stage on its own before comparing the pair. Use the same synthetic input, sample rate and dial positions on both renderers. Run a single tone at two levels, then a pair of tones together. A quiet test can pass while the louder input exposes a difference in clipping. Reset the effect between takes and compare the tails as well as the peaks. An effect that agrees in isolation can still behave differently when the first stage drives the second.
