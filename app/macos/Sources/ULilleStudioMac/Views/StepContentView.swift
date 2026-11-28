import SwiftUI

struct StepContentView: View {
  @Bindable var model: ProjectModel

  var body: some View {
    Form {
      if !model.validationErrors.isEmpty {
        Section("Champs requis") {
          VStack(alignment: .leading, spacing: 4) {
            ForEach(model.validationErrors) { err in
              Label(err.message, systemImage: "exclamationmark.triangle.fill")
                .font(.caption)
                .foregroundStyle(.orange)
            }
          }
        }
      }

      switch model.docType {
      case .rapport:
        RapportContentForm(model: model)
      case .lettre:
        LettreContentForm(model: model)
      case .compteRendu:
        CompteRenduContentForm(model: model)
      case .presentation:
        PresentationContentForm(model: model)
      }
    }
    .formStyle(.grouped)
    .onChange(of: model.contentSnapshot) { _, _ in
      model.handleContentChange()
    }
  }
}
