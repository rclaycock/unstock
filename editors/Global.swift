// SPDX-License-Identifier: GPL-3.0-or-later
// Global setting constraints from Flick Editor 60032.
struct EditorProtocol {
    static func validGlobal(_ v: [Int]) -> Bool {
        let limits = [47,35,1,5,15,119,127,127,6,119,1,100,100,1,0,0]
        guard v.count == 16, v[6] < v[7], v[8] == 0 || v[5] != v[9] else { return false }
        return v.indices.allSatisfy { (0...limits[$0]).contains(v[$0]) }
    }
}
