// SPDX-License-Identifier: GPL-3.0-or-later
import Foundation

func testMini() throws {
    var total = 0
    for on in [false,true] {
        for db in stride(from: -84, through: -30, by: 3) {
            for ms in stride(from: 25, through: 800, by: 25) {
                let g = InputGate(enabled: on, threshold: db, release: ms)
                let (a,b) = try g.bytes()
                let roundTrip = try InputGate.read(a,b)
                precondition(g == roundTrip)
                total += 1
            }
        }
    }
    for storage in ["signed","byte","float"] {
        let d = PocketDial(name:"Depth", byte:1, initial:50, low:0, high:100, step:1,
                           unit:"%", storage:storage, offset:0, scale:1, options:[])
        var bytes = [UInt8](repeating:0,count:5)
        try d.encode(57, into:&bytes)
        let v = try d.decode(bytes)
        precondition(v == 57 && !d.allowed(1.2) && !d.allowed(.nan))
        precondition((try? d.decode([])) == nil)
    }
    print("Stack Mini  \(total) gate settings and three dial formats")
}
func testZoom() {
    let now = Date()
    var row = DSPMeter.Row(id:1, name:"Delay", parameter:9, changed:now)
    func reading(_ value:String) -> [EditorScreenValue] {
        [EditorScreenValue(screen:1, parameter:9, name:"Ticks", value:value)]
    }
    row.accept(reading("000F1"), at:now)
    precondition(row.high == 15)
    row.accept(reading("000F1"), at:now.addingTimeInterval(2))
    precondition(row.current(at:now.addingTimeInterval(4)) == .stale)
    row.accept(reading("000F2"), at:now.addingTimeInterval(4))
    precondition(row.current(at:now.addingTimeInterval(5)).ticks == 15)
    precondition(DSPMeter.Reading("STOP") == .stopped && DSPMeter.Reading("00000") == .missing)
    print("Zoom  activity, stale readings and status codes")
}
func testGlobal() {
    var words = [Int](repeating:0,count:16)
    precondition(!EditorProtocol.validGlobal(words))
    words[7]=127
    precondition(EditorProtocol.validGlobal(words))
    words[12]=101
    precondition(!EditorProtocol.validGlobal(words) && !EditorProtocol.validGlobal([]))
    print("Stack Editor  global control ranges and length")
}
try testMini()
testZoom()
testGlobal()

// Apply a partial edit only when every resulting position is valid.
func patchedPositions(_ current: [Int], _ patch: [Int?], _ limits: [ClosedRange<Int>]) -> [Int]? {
    guard current.count == patch.count, current.count == limits.count else { return nil }
    let result = current.indices.map { patch[$0] ?? current[$0] }
    return result.indices.allSatisfy { limits[$0].contains(result[$0]) } ? result : nil
}

let dialLimits = [0...12, 0...12, 0...12]
precondition(patchedPositions([3,6,8], [nil,5,nil], dialLimits) == [3,5,8])
precondition(patchedPositions([3,2,8], [nil,5,nil], [0...12,0...4,0...12]) == nil)
precondition(patchedPositions([3,6,8], [nil,5], dialLimits) == nil)
precondition(patchedPositions([3,6,8], [nil,5,nil], []) == nil)
print("Stack Editor  partial edits and invalid positions")
