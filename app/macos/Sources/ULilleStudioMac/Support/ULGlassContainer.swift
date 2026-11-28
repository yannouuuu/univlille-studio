import SwiftUI

struct ULGlassContainer<Content: View>: View {
  let spacing: Double
  @ViewBuilder let content: Content

  init(spacing: Double = 10, @ViewBuilder content: () -> Content) {
    self.spacing = spacing
    self.content = content()
  }

  var body: some View {
    #if compiler(>=6.2)
    if #available(macOS 26.0, *) {
      GlassEffectContainer(spacing: CGFloat(spacing)) {
        content
      }
    } else {
      HStack(spacing: CGFloat(spacing)) { content }
    }
    #else
    HStack(spacing: CGFloat(spacing)) { content }
    #endif
  }
}
