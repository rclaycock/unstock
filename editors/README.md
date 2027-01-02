# Stack Editor and companion tools for Mac and iPhone

Run `make editors` at the repository root with a recent Swift 6 toolchain. These Foundation examples use local values and do not open a device.

* [StompLibrary](DSPMeter.swift) decodes a five-character Zoom meter reading. The low four bits show activity. Two equal means are fresh when the activity value changes. A frozen display goes stale after 3.5 seconds.
* [Stack Mini](Mini.swift) encodes signed, unsigned and floating-point dials and preserves the original noise gate defaults. The standalone version adds buffer and scale checks. The test round trips 1,216 combinations of on/off, threshold and release.
* [Stack Editor](Global.swift) validates the 16 global settings on the 60032 branch, including relationships between fields.

The examples omit the app shells, hardware sessions and signing configuration. [main.swift](main.swift) provides test cases for each.
