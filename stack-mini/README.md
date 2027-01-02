<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../brand/stack-mini-ivory.svg">
  <img src="../brand/stack-mini-ink.svg" width="156" alt="Stack Mini">
</picture>

# Stack Mini on Spark MINI G2

On one MINI G2 the PFM1 build ran a clean guitar sound with multi-head tape delay, Stack 63 and Brown ’61 together. Changing the order from the phone changed the way the spring died away. The test used a temporary sound. Saving a Pocket sound and recalling it after a power cycle was tested in emulation only. A successful update on a running unit does not establish cold recovery.

## Try the change of order

```sh
python3 listen.py brown-first take.wav before.wav
python3 listen.py spring-first take.wav after.wav
```

The desktop example folds the input to mono, processes 64 frames per call and duplicates the result to two outputs. It isolates the spring and tremolo from the rest of the rig. [f63.c](f63.c) maps the dials and divides the block into two calls to [the spring](recall_spring.h). The dry path stays at 44.1 kHz while the tank runs at 11.025 kHz. [Brown ’61](../pocketstack/brown61.h) runs at the full rate.

[The three other delay ports](stack_delay.c) are `mini-drum`, `mini-oil` and `mini-pitch`. These use a shared design with a 32,768-sample half-precision history. The age counter stops the new voice reading the old sound before new samples arrive. [mini.h](mini.h) is a reduced desktop interface. The host supplies fixed patches and starts a fresh process for each take.

The device build used the MINI’s own amp section. None of that software, the radio connection or the firmware update path is part of this renderer.

## Stack Mini S5 storage checks

The editor chooses a record version according to which controls the sound needs. A legacy sound with the default gate can still use the original record. A custom gate needs the second format. S5 program settings need the third. To test a change, round-trip the same synthetic sound through the record, local file and library, then compare the decoded controls. Reject truncated records, damaged checksums and missing program data before replacing a saved sound.

## When short replies work but full reads fail

On one MINI G2, the Mac received all 32 short status replies on S5 but only 17 of 32 complete preset replies. The missing data was at the end of long messages. A status check alone would have missed the problem.

With the same Mac editor and revised pacing in S5B, all 32 long replies in the repeat batches had the expected length and frame count. A separate session stopped on an unexpected first header and was outside those batches. Median time for successful long reads rose from 493 to 555.5 ms. This test measured complete messages, not radio range.
