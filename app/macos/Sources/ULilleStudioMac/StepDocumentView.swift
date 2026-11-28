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
      HStack(spacing: 14) {
        ZStack {
          RoundedRectangle(cornerRadius: 10, style: .continuous)
            .fill(selected ? ULBrand.indigo.opacity(0.16) : Color.primary.opacity(0.06))
            .frame(width: 38, height: 38)
          Image(systemName: choice.symbol)
            .font(.system(size: 16, weight: .semibold))
            .foregroundStyle(selected ? ULBrand.indigo : .secondary)
        }

        VStack(alignment: .leading, spacing: 2) {
          Text(choice.title)
            .font(.body.weight(.semibold))
            .foregroundStyle(.primary)
          Text(choice.subtitle)
            .font(.caption)
            .foregroundStyle(.secondary)
        }

        Spacer()

        Image(systemName: selected ? "checkmark.circle.fill" : "circle")
          .font(.system(size: 17))
          .foregroundStyle(selected ? ULBrand.indigo : Color.secondary.opacity(0.45))
      }
      .padding(10)
      .background(
        RoundedRectangle(cornerRadius: 12, style: .continuous)
          .fill(selected ? ULBrand.indigo.opacity(0.08) : Color.clear)
      )
      .overlay(
        RoundedRectangle(cornerRadius: 12, style: .continuous)
          .stroke(selected ? ULBrand.indigo.opacity(0.75) : Color.primary.opacity(0.08),
                  lineWidth: selected ? 1.5 : 1)
      )
      .contentShape(Rectangle())
    }
    .buttonStyle(.plain)
  }
}
