import SwiftUI

struct StepContentView: View {
  @Bindable var model: ProjectModel

  var body: some View {
    VStack(spacing: 0) {
      if !model.validationErrors.isEmpty {
        VStack(alignment: .leading, spacing: 4) {
          ForEach(model.validationErrors) { err in
            Label(err.message, systemImage: "exclamationmark.triangle.fill")
              .font(.caption)
              .foregroundStyle(.orange)
          }
        }
        .frame(maxWidth: .infinity, alignment: .leading)
        .padding(.horizontal, 16)
        .padding(.vertical, 10)
        .background(.orange.opacity(0.10))
        Divider()
      }

      switch model.docType {
      case .rapport:
        RapportEditorView(model: model)
      case .lettre:
        LettreEditorView(model: model)
      case .compteRendu:
        CompteRenduEditorView(model: model)
      case .presentation:
        PresentationEditorView(model: model)
      }
    }
    .onChange(of: model.contentSnapshot) { _, _ in
      model.handleContentChange()
    }
  }
}
