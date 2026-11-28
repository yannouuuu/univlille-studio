import SwiftUI

struct StepDocumentView: View {
  @Bindable var model: ProjectModel

  var body: some View {
    Form {
      Section {
        VStack(spacing: 10) {
          ForEach(DocTypeChoice.allCases) { choice in
            DocTypeRow(
              choice: choice,
              selected: model.docType == choice
            ) {
              model.selectDocType(choice)
            }
          }
        }
        .padding(.vertical, 4)
      } header: {
        Text("Type de document")
      } footer: {
        Text("Chaque gabarit génère un projet autonome prêt pour Overleaf, Tectonic ou LuaLaTeX.")
      }

      Section("Langue de rédaction") {
        Picker("Langue", selection: $model.selectedLanguage) {
          ForEach(LanguageChoice.allCases) { lang in
            Text(lang.label).tag(lang)
          }
        }
        .pickerStyle(.segmented)
      }

      Section("Établissement") {
        HStack(spacing: 12) {
          ZStack {
            RoundedRectangle(cornerRadius: 8, style: .continuous)
              .fill(ULBrand.bleuHorizon)
              .frame(width: 34, height: 34)
            Text("UL")
              .font(.caption)
              .bold()
              .foregroundStyle(ULBrand.beigeSerein)
          }
          .accessibilityHidden(true)

          VStack(alignment: .leading, spacing: 2) {
            Text("Université de Lille")
              .font(.body.weight(.semibold))
            Text("42 rue Paul Duez, 59000 Lille — charte officielle")
              .font(.caption)
              .foregroundStyle(.secondary)
          }

          Spacer()

          Image(systemName: "checkmark.circle.fill")
            .foregroundStyle(ULBrand.indigo)
            .accessibilityHidden(true)
        }
        .padding(.vertical, 2)
      }
    }
    .formStyle(.grouped)
  }
}
