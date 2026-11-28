import AppKit
import CoreText
import SwiftUI

enum ULBrand {
  static let indigo = Color(red: 0x58 / 255.0, green: 0x62 / 255.0, blue: 0xED / 255.0)
  static let bleuHorizon = Color(red: 0x00 / 255.0, green: 0x00 / 255.0, blue: 0x37 / 255.0)
  static let rougeAction = Color(red: 0xFC / 255.0, green: 0x53 / 255.0, blue: 0x5C / 255.0)
  static let beigeSerein = Color(red: 0xFA / 255.0, green: 0xF0 / 255.0, blue: 0xE1 / 255.0)
  static let jauneSurligneur = Color(red: 0xFF / 255.0, green: 0xD2 / 255.0, blue: 0x4B / 255.0)
  static let grisNeutre = Color(red: 0x63 / 255.0, green: 0x65 / 255.0, blue: 0x6A / 255.0)

  static let swatches: [(name: String, hex: String)] = [
    ("Bleu Horizon", "#000037"),
    ("Indigo Inclusif", "#5862ED"),
    ("Rouge Action", "#FC535C"),
    ("Beige Serein", "#FAF0E1"),
    ("Blanc", "#FFFFFF"),
    ("Noir", "#000000"),
    ("Surligneur", "#FFD24B"),
    ("Gris neutre", "#63656A"),
  ]
}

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

  func toHexString() -> String? {
    let ns = NSColor(self).usingColorSpace(.sRGB)
    guard let c = ns else { return nil }
    let r = Int(round(min(max(c.redComponent, 0), 1) * 255))
    let g = Int(round(min(max(c.greenComponent, 0), 1) * 255))
    let b = Int(round(min(max(c.blueComponent, 0), 1) * 255))
    return String(format: "#%02X%02X%02X", r, g, b)
  }
}

enum ULGlassStyle {
  case regular
  case prominent
}

extension View {
  @ViewBuilder
  func ulGlassSurface(
    interactive: Bool = false,
    tint: Color? = nil,
    cornerRadius: CGFloat = 14
  ) -> some View {
    #if compiler(>=6.2)
    if #available(macOS 26.0, *) {
      let base: Glass = {
        var g = Glass.regular
        if let tint { g = g.tint(tint) }
        if interactive { g = g.interactive() }
        return g
      }()
      self.glassEffect(base, in: RoundedRectangle(cornerRadius: cornerRadius, style: .continuous))
    } else {
      self.background(
        .regularMaterial,
        in: RoundedRectangle(cornerRadius: cornerRadius, style: .continuous)
      )
    }
    #else
    self.background(
      .regularMaterial,
      in: RoundedRectangle(cornerRadius: cornerRadius, style: .continuous)
    )
    #endif
  }

  @ViewBuilder
  func ulGlassCapsule(interactive: Bool = false, tint: Color? = nil) -> some View {
    #if compiler(>=6.2)
    if #available(macOS 26.0, *) {
      let base: Glass = {
        var g = Glass.regular
        if let tint { g = g.tint(tint) }
        if interactive { g = g.interactive() }
        return g
      }()
      self.glassEffect(base, in: Capsule())
    } else {
      self.background(.regularMaterial, in: Capsule())
    }
    #else
    self.background(.regularMaterial, in: Capsule())
    #endif
  }

  @ViewBuilder
  func ulBackgroundExtension() -> some View {
    #if compiler(>=6.2)
    if #available(macOS 26.0, *) {
      self.backgroundExtensionEffect()
    } else {
      self
    }
    #else
    self
    #endif
  }

  @ViewBuilder
  func ulGlassButton(_ style: ULGlassStyle = .regular) -> some View {
    #if compiler(>=6.2)
    if #available(macOS 26.0, *) {
      switch style {
      case .regular:
        self.buttonStyle(.glass)
      case .prominent:
        self.buttonStyle(.glassProminent)
      }
    } else {
      switch style {
      case .regular:
        self.buttonStyle(.bordered)
      case .prominent:
        self.buttonStyle(.borderedProminent)
      }
    }
    #else
    switch style {
    case .regular:
      self.buttonStyle(.bordered)
    case .prominent:
      self.buttonStyle(.borderedProminent)
    }
    #endif
  }
}

struct ULGlassContainer<Content: View>: View {
  let spacing: CGFloat
  @ViewBuilder let content: Content

  init(spacing: CGFloat = 10, @ViewBuilder content: () -> Content) {
    self.spacing = spacing
    self.content = content()
  }

  var body: some View {
    #if compiler(>=6.2)
    if #available(macOS 26.0, *) {
      GlassEffectContainer(spacing: spacing) {
        content
      }
    } else {
      HStack(spacing: spacing) { content }
    }
    #else
    HStack(spacing: spacing) { content }
    #endif
  }
}

enum ULFontLoader {
  private static var registered = false

  @MainActor
  static func registerBundledFonts(assetsRoot: String) {
    guard !registered, !assetsRoot.isEmpty else { return }
    let candidates = [
      "\(assetsRoot)/fonts/Marianne/fontes desktop/Marianne-Bold.otf",
      "\(assetsRoot)/fonts/Marianne/fontes desktop/Marianne-Regular.otf",
      "\(assetsRoot)/fonts/Spectral/Spectral-Regular.ttf",
    ]
    for path in candidates {
      let url = URL(fileURLWithPath: path)
      if FileManager.default.fileExists(atPath: path) {
        CTFontManagerRegisterFontsForURL(url as CFURL, .process, nil)
      }
    }
    registered = true
  }
}
