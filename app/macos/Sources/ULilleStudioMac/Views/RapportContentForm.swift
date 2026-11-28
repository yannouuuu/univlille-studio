import SwiftUI

struct RapportContentForm: View {
  @Bindable var model: ProjectModel

  var body: some View {
    Section("Informations du rapport") {
      TextField("Titre", text: $model.state.meta.title)
      TextField("Sous-titre", text: $model.state.meta.subtitle)
      TextField("Auteur", text: $model.state.meta.author)
      TextField("Direction / UFR", text: $model.state.meta.direction)
      TextField("Sujet (métadonnée PDF)", text: $model.state.rapport.subject)
      TextField("Date", text: $model.state.meta.date)
      Toggle("Table des matières", isOn: $model.state.rapport.toc)
    }

    Section("Chapitres (\(model.state.rapport.sections.count))") {
      ForEach($model.state.rapport.sections) { $sec in
        VStack(alignment: .leading, spacing: 8) {
          HStack {
            TextField("Titre du chapitre", text: $sec.title)
              .font(.headline)

            if model.state.rapport.sections.count > 1 {
              Button("Supprimer ce chapitre", systemImage: "trash", role: .destructive) {
                model.removeReportSection(id: sec.id)
              }
              .labelStyle(.iconOnly)
              .buttonStyle(.borderless)
              .help("Supprimer ce chapitre")
            }
          }

          TextField("Contenu du chapitre", text: $sec.body, axis: .vertical)
            .lineLimit(4...10)
            .font(.body)
            .padding(6)
            .background(.primary.opacity(0.04), in: .rect(cornerRadius: 8, style: .continuous))
        }
        .padding(.vertical, 4)
      }

      Button("Ajouter un chapitre", systemImage: "plus", action: model.addReportSection)
    }
  }
}
