import SwiftUI

struct PreviewShimmerOverlay: View {
  let isActive: Bool

  @Environment(\.accessibilityReduceMotion) private var reduceMotion
  @State private var sweepProgress: Double = -0.35

  var body: some View {
    Group {
      if isActive {
        if reduceMotion {
          Color.primary.opacity(0.04)
        } else {
          GeometryReader { geo in
            let width = max(geo.size.width, 1)
            LinearGradient(
              colors: [
                .clear,
                Color.white.opacity(0.18),
                ULBrand.indigo.opacity(0.10),
                .clear,
              ],
              startPoint: .leading,
              endPoint: .trailing
            )
            .frame(width: width * 0.45)
            .offset(x: sweepProgress * width)
          }
          .clipped()
          .onAppear {
            sweepProgress = -0.35
            withAnimation(.linear(duration: 1.1).repeatForever(autoreverses: false)) {
              sweepProgress = 1.25
            }
          }
          .onDisappear {
            sweepProgress = -0.35
          }
        }
      }
    }
    .allowsHitTesting(false)
    .accessibilityHidden(true)
  }
}
