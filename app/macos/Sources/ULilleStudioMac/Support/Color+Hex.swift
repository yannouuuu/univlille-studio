import SwiftUI

extension Color {
  init(hexString: String, fallback: Color = .primary) {
    let clean = hexString.trimmingCharacters(in: CharacterSet.alphanumerics.inverted)
    guard clean.count == 6, let val = UInt64(clean, radix: 16) else {
      self = fallback
      return
    }
    let r = Double((val >> 16) & 0xFF) / 255.0
    let g = Double((val >> 8) & 0xFF) / 255.0
    let b = Double(val & 0xFF) / 255.0
    self = Color(red: r, green: g, blue: b)
  }

  func hexString(in environment: EnvironmentValues) -> String {
    let resolved = resolve(in: environment)
    let r = Self.hexByte(for: resolved.red)
    let g = Self.hexByte(for: resolved.green)
    let b = Self.hexByte(for: resolved.blue)
    return "#\(r)\(g)\(b)"
  }

  private static func hexByte(for component: Float) -> String {
    let clamped = min(max(Double(component), 0), 1)
    let byte = Int((clamped * 255.0).rounded())
    let hex = String(byte, radix: 16, uppercase: true)
    return hex.count == 1 ? "0\(hex)" : hex
  }
}
