// SPDX-License-Identifier: GPL-3.0-or-later
// Offline adapter for StompLibrary. Only uses screen values supplied by the caller.
import Foundation
struct EditorScreenValue {
    let screen, parameter: Int
    let name, value: String
}
/// The allowance is an admission rule. Each metered Flick package reports only
/// its own callback, averaged over 256 blocks. No extra device requests are made.
struct DSPMeter {
    static let ticksPerBlock = 134_966.0   // Nominal 372 MHz, 16 frames at 44.1 kHz
    static let timeout: TimeInterval = 3.5

    enum Reading: Equatable {
        case mean(Int, UInt8)
        case waiting, missing, busy, stopped, fault, over, stale, excluded, duplicate

        init(_ text: String) {
            switch text {
            case "NODAT": self = .waiting
            case "BUSY": self = .busy
            case "STOP": self = .stopped
            case "FAULT": self = .fault
            case "OVER": self = .over
            default:
                let bytes = text.utf8
                guard bytes.count == 5, bytes.allSatisfy({ (48...57).contains($0) || (65...70).contains($0) }),
                      let word = Int(text, radix: 16), word >> 4 > 0 else { self = .missing; return }
                self = .mean(word >> 4, UInt8(word & 15))
            }
        }
        var ticks: Int? {
            if case let .mean(value, _) = self { return value }
            return nil
        }
        var label: String {
            switch self {
            case .mean: "Live"
            case .waiting: "Waiting"
            case .missing: "No reading"
            case .busy: "Busy"
            case .stopped: "Stopped"
            case .fault: "Timer fault"
            case .over: "Over range"
            case .stale: "Stale"
            case .excluded: "DSP limit"
            case .duplicate: "Repeated effect"
            }
        }
    }

    struct Row: Identifiable {
        let id: Int
        let name: String
        let parameter: Int
        var reading: Reading = .waiting
        var changed: Date
        var high: Int?

        func current(at now: Date) -> Reading {
            switch reading {
            case .duplicate, .excluded: return reading
            default:
                let age = now.timeIntervalSince(changed)
                return age < 0 || age >= DSPMeter.timeout ? .stale : reading
            }
        }

        mutating func accept(_ screens: [EditorScreenValue], at now: Date) {
            guard reading != .duplicate, reading != .excluded else { return }
            let matches = screens.filter { $0.screen == id && $0.parameter == parameter }
            let next: Reading = matches.count == 1 && matches[0].name == "Ticks"
                ? Reading(matches[0].value) : .missing
            // A frozen display can still arrive every second. Identical means
            // stay fresh only if the activity nibble advances.
            if next != reading || next.ticks == nil { changed = now }
            reading = next
            if let ticks = next.ticks { high = max(high ?? 0, ticks) }
        }
    }
}
