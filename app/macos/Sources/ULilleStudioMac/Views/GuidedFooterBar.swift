import SwiftUI

struct GuidedFooterBar: View {
  let model: ProjectModel

  var body: some View {
    VStack(spacing: 0) {
      Divider()
      HStack(spacing: 12) {
        if model.step.rawValue > 0 {
          Button("Précédent", systemImage: "chevron.left", action: model.goToPreviousStep)
            .buttonStyle(.bordered)
        }

        VStack(alignment: .leading, spacing: 2) {
          Text("Étape \(model.step.stepNumber) sur \(StudioStep.allCases.count) — \(model.step.headline)")
            .font(.callout)
            .foregroundStyle(.secondary)
        }

        Spacer()

        if model.step != .document {
          Text("\(model.docType.title) · \(model.language.label)")
            .font(.caption)
            .foregroundStyle(.tertiary)
        }

        if model.step != .export {
          Button("Continuer", systemImage: "chevron.right", action: model.goToNextStep)
            .buttonStyle(.borderedProminent)
            .tint(ULBrand.indigo)
        } else {
          Button("Exporter l'archive ZIP", systemImage: "archivebox.fill", action: model.exportZIPInteractive)
            .buttonStyle(.borderedProminent)
            .tint(ULBrand.indigo)
        }
      }
      .padding(.horizontal, 20)
      .padding(.vertical, 10)
    }
    .background(.bar)
  }
}
