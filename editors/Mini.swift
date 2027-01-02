// SPDX-License-Identifier: GPL-3.0-or-later
// Adapted from the Flick MINI editor. No Bluetooth or device identifiers.
enum MiniError: Error { case invalid, range }
import Foundation

// The editor, radio adapter and engine use one set of dial positions and ranges.
struct PocketDial: Decodable, Sendable {
    let name: String
    let byte: Int
    let initial, low, high, step: Double
    let unit, storage: String
    let offset, scale: Double
    let options: [String]

    func value(_ v: Double) -> String {
        if !options.isEmpty && allowed(v) && Int(exactly: ((v-low)/step).rounded()) != nil {
            let i = Int(((v-low)/step).rounded())
            if options.indices.contains(i) { return options[i] }
        }
        return v.formatted(.number.precision(.fractionLength(0...2))) + unit
    }
    func allowed(_ v: Double) -> Bool {
        guard v.isFinite, step.isFinite, step > 0, v >= low, v <= high else { return false }
        let n = (v-low)/step
        return abs(n-n.rounded()) < 0.000001
    }
    private func check(_ data: [UInt8]) throws {
        let width = storage == "float" ? 4 : 1
        guard byte >= 0, byte <= data.count - width, scale.isFinite,
              scale != 0, offset.isFinite, step.isFinite, step > 0 else { throw MiniError.invalid }
    }
    func encode(_ value: Double, into data: inout [UInt8]) throws {
        try check(data)
        guard allowed(value) else { throw MiniError.range }
        let v = (value-offset)/scale
        switch storage {
        case "float":
            guard Float(v).isFinite else { throw MiniError.range }
            data.word(byte,Float(v).bitPattern)
        case "signed":
            guard let i = Int8(exactly:v) else { throw MiniError.range }
            data[byte] = UInt8(bitPattern:i)
        case "byte":
            guard let i = UInt8(exactly:v) else { throw MiniError.range }
            data[byte] = i
        default: throw MiniError.invalid
        }
    }
    func decode(_ data: [UInt8]) throws -> Double {
        try check(data)
        let raw: Double
        switch storage {
        case "float": raw = Double(Float(bitPattern:data.u32(byte)))
        case "signed": raw = Double(Int8(bitPattern:data[byte]))
        case "byte": raw = Double(data[byte])
        default: throw MiniError.invalid
        }
        let v = raw * scale + offset
        let snapped = ((v-low)/step).rounded()*step + low
        guard allowed(snapped), abs(v-snapped) < 0.0001 else { throw MiniError.range }
        return snapped
    }
}
extension Array where Element == UInt8 {
    mutating func word(_ off:Int,_ v:UInt32) {
        for i in 0..<4 { self[off+i] = UInt8(truncatingIfNeeded:v>>(8*i)) }
    }
    func u32(_ off:Int) -> UInt32 {
        var value:UInt32 = 0
        for i in 0..<4 { value |= UInt32(self[off+i]) << (8*i) }
        return value
    }
}
// Use the existing 17 exact words. Ordinary PFM1 sounds must stay identical.
struct InputGate: Codable, Equatable, Sendable {
    var enabled = false
    var threshold = -60
    var release = 175

    func bytes() throws -> (UInt8,UInt8) {
        if self == Self() { return (1,0) }
        guard (-84 ... -30).contains(threshold),threshold%3==0,
              (25...800).contains(release),release%25==0 else {throw MiniError.range}
        // Encode the centre release as zero so toggling the default
        // threshold only needs a single live parameter.
        return (UInt8((enabled ? 192 : 64)+(threshold+84)/3), UInt8(release/25-1)^6)
    }

    static func read(_ code:UInt8, _ decay:UInt8) throws -> Self {
        if code == 1 && decay == 0 {return Self()}
        guard (64...82).contains(code&127),decay<32 else {throw MiniError.invalid}
        let value=Self(enabled:code>=128,threshold:-84+3*Int(code&31),release:25*(1+Int(decay^6)))
        guard try value.bytes() == (code,decay) else {throw MiniError.invalid}
        return value
    }
}
