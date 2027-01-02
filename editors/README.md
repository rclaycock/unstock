<picture>
  <source media="(prefers-color-scheme: dark)" srcset="../brand/stack-ivory.svg">
  <img src="../brand/stack-ink.svg" width="156" alt="Stack">
</picture>

# Stack Editor and companion tools for Mac and iPhone

Run `make editors` at the repository root with a recent Swift 6 toolchain. These Foundation examples use local values and do not open a device.

* [StompLibrary](DSPMeter.swift) decodes a five-character Zoom meter reading. The low four bits show activity. Two equal means are fresh when the activity value changes. A frozen display goes stale after 3.5 seconds.
* [Stack Mini](Mini.swift) encodes signed, unsigned and floating-point dials and preserves the original noise gate defaults. The standalone version adds buffer and scale checks. The test round trips 1,216 combinations of on/off, threshold and release.
* [Stack Editor](Global.swift) validates the 16 global settings on the 60032 branch, including relationships between fields.

The examples omit the app shells, hardware sessions and signing configuration. [main.swift](main.swift) provides test cases for each.

## Changing a few controls at once

Stack applies a control preset as a partial edit. Keep one optional position per dial in the current model. An empty entry retains the current position, including the cabinet selection. Reject mismatched lengths and check every resulting position against its dial before applying any of them.

For example, start with three positions of 3, 6 and 8. A patch that changes only the middle dial to 5 gives 3, 5 and 8. If the middle dial only accepts positions 0 through 4, reject the whole edit. Match the destination model explicitly before mapping controls. A library handle is not a catalogue index.

## Stack Nano Link 0.2

The standalone editor separates dragging a slider from sending a value. It updates the display during the drag and sends one change on release. If the reply times out, read the control again before sending another change. The pedal may already have applied it. After an external footswitch change, refresh the selected effect before reusing its control positions.
