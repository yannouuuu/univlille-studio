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
              selected: model.docType == choice,
              action: { model.selectDocType(choice) }
            )
          }
        }
        .padding(.vertical, 4)
      } header: {
        Text("Type de document")
      } footer: {
        Text("Chaque gabarit génère un projet autonome prêt pour Overleaf, Tectonic ou LuaLaTeX.")
      }

      Section("Langue de rédaction") {
        Picker("Langue", selection: Binding(
          get: { model.language },
          set: { model.selectLanguage($0) }
        )) {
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
              .font(.system(size: 13, weight: .bold))
              .foregroundStyle(ULBrand.beigeSerein)
          }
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
        }
        .padding(.vertical, 2)
      }
    }
    .formStyle(.grouped)
  }
}

private struct DocTypeRow: View {
  let choice: DocTypeChoice
  let selected: Bool
  let action: () -> Void

  var body: some View {
    Button(action: action) {
      HStack(spacing: 12) {
        Image(systemName: choice.symbol)
          .font(.system(size: 16, weight: .medium))
          .foregroundStyle(selected ? ULBrand.indigo : .secondary)
          .frame(width: 24)

        VStack(alignment: .leading, spacing: 2) {
          Text(choice.title)
            .font(.body.weight(selected ? .semibold : .regular))
            .foregroundStyle(.primary)
          Text(choice.subtitle)
            .font(.caption)
            .foregroundStyle(.secondary)
        }

        Spacer()

        if selected {
          Image(systemName: "checkmark.circle.fill")
            .font(.system(size: 16))
            .foregroundStyle(ULBrand.indigo)
        }
      }
      .padding(.horizontal, 8)
      .padding(.vertical, 6)
      .background(
        RoundedRectangle(cornerRadius: 8, style: .continuous)
          .fill(selected ? ULBrand.indigo.opacity(0.10) : Color.clear)
      )
      .contentShape(Rectangle())
    }
    .buttonStyle(.plain)
  }
}
