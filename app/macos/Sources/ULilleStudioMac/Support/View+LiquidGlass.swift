import SwiftUI

extension View {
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
      self.glassEffect(base, in: .capsule)
    } else {
      self
        .background(.regularMaterial, in: .capsule)
        .shadow(color: .black.opacity(0.14), radius: 12, y: 5)
    }
    #else
    self
      .background(.regularMaterial, in: .capsule)
      .shadow(color: .black.opacity(0.14), radius: 12, y: 5)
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
