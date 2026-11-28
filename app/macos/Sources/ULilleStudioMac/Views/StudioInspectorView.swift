import SwiftUI

struct StudioInspectorView: View {
  @Bindable var model: ProjectModel

  var body: some View {
    VStack(spacing: 0) {
      StepEditorView(model: model)
        .frame(maxWidth: .infinity, maxHeight: .infinity)

      Divider()

      HStack(spacing: 10) {
        if model.step.rawValue > 0 {
          Button("Précédent", systemImage: "chevron.left", action: model.goToPreviousStep)
            .buttonStyle(.bordered)
        }

        Spacer()

        if model.step != .export {
          Button("Continuer", systemImage: "chevron.right", action: model.goToNextStep)
            .buttonStyle(.borderedProminent)
            .tint(ULBrand.indigo)
        }
      }
      .padding(.horizontal, 16)
      .padding(.vertical, 10)
    }
  }
}
