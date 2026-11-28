import SwiftUI

struct StatusCapsuleView: View {
  let model: ProjectModel

  var body: some View {
    switch model.compileState {
    case .compiling:
      capsuleContainer {
        HStack(spacing: 8) {
          ProgressView().controlSize(.small)
          Text("Compilation LaTeX…")
            .font(.caption.weight(.medium))
        }
      }
    case let .error(summary):
      capsuleContainer {
        Button(action: model.openLogSheet) {
          HStack(spacing: 6) {
            Image(systemName: "exclamationmark.triangle.fill")
              .foregroundStyle(.red)
              .accessibilityHidden(true)
            Text(summary)
              .font(.caption.weight(.medium))
              .lineLimit(1)
            Text("Journal")
              .font(.caption.weight(.semibold))
              .foregroundStyle(ULBrand.indigo)
          }
        }
        .buttonStyle(.plain)
      }
    default:
      EmptyView()
    }
  }

  private func capsuleContainer<Content: View>(@ViewBuilder content: () -> Content) -> some View {
    ULGlassContainer(spacing: 8) {
      content()
        .padding(.horizontal, 14)
        .padding(.vertical, 8)
        .ulGlassCapsule(interactive: true)
        .shadow(color: .black.opacity(0.14), radius: 12, y: 5)
    }
    .padding(.bottom, 18)
  }
}
