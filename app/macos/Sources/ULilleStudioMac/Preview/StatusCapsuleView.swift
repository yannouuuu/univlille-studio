import SwiftUI

struct StatusCapsuleView: View {
  let model: ProjectModel
  @Environment(\.accessibilityReduceMotion) private var reduceMotion

  var body: some View {
    Group {
      if model.isUpdatingPreview || model.compileState == .compiling {
        capsuleContainer {
          HStack(spacing: 8) {
            ProgressView().controlSize(.small)
            Text("Mise à jour de l'aperçu…")
              .font(.caption.weight(.medium))
          }
        }
        .transition(capsuleTransition)
      } else if case let .error(summary) = model.compileState {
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
        .transition(capsuleTransition)
      } else if model.showUpdatedToast {
        capsuleContainer {
          Label("Aperçu à jour", systemImage: "checkmark.circle.fill")
            .font(.caption.weight(.medium))
            .foregroundStyle(.green)
        }
        .transition(capsuleTransition)
      }
    }
    .animation(reduceMotion ? nil : .smooth(duration: 0.22), value: model.isUpdatingPreview)
    .animation(reduceMotion ? nil : .smooth(duration: 0.22), value: model.showUpdatedToast)
    .animation(reduceMotion ? nil : .smooth(duration: 0.22), value: model.compileState)
  }

  private var capsuleTransition: AnyTransition {
    reduceMotion ? .opacity : .move(edge: .bottom).combined(with: .opacity)
  }

  private func capsuleContainer<Content: View>(@ViewBuilder content: () -> Content) -> some View {
    content()
      .padding(.horizontal, 14)
      .padding(.vertical, 8)
      .ulGlassCapsule(interactive: true)
      .padding(.bottom, 14)
  }
}
