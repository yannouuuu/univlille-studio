import SwiftUI

struct CompteRenduContentForm: View {
  @Bindable var model: ProjectModel

  var body: some View {
    Section("Informations de la réunion") {
      TextField("Intitulé du compte-rendu", text: $model.state.compte_rendu.title)
      TextField("Date", text: $model.state.compte_rendu.date)
      TextField("Lieu", text: $model.state.compte_rendu.location)
      TextField("Auteur / secrétariat", text: $model.state.meta.author)
      Toggle("Sommaire compact", isOn: $model.state.compte_rendu.toc)
    }

    Section("Participants (\(model.state.compte_rendu.participants.count))") {
      ForEach($model.state.compte_rendu.participants) { $part in
        HStack(spacing: 10) {
          Toggle("Présent(e)", isOn: $part.present)
            .labelsHidden()
            .help("Présent(e)")

          TextField("Nom", text: $part.name)
          TextField("Fonction", text: $part.role)

          Button("Supprimer ce participant", systemImage: "trash", role: .destructive) {
            model.removeParticipant(id: part.id)
          }
          .labelStyle(.iconOnly)
          .buttonStyle(.borderless)
          .help("Supprimer ce participant")
        }
      }

      Button("Ajouter un participant", systemImage: "plus", action: model.addParticipant)
    }

    Section("Ordre du jour (\(model.state.compte_rendu.sections.count))") {
      ForEach($model.state.compte_rendu.sections) { $sec in
        VStack(alignment: .leading, spacing: 8) {
          HStack {
            TextField("Point de l'ordre du jour", text: $sec.title)
              .font(.headline)

            if model.state.compte_rendu.sections.count > 1 {
              Button("Supprimer ce point", systemImage: "trash", role: .destructive) {
                model.removeCompteRenduSection(id: sec.id)
              }
              .labelStyle(.iconOnly)
              .buttonStyle(.borderless)
              .help("Supprimer ce point")
            }
          }

          TextField("Notes et décisions", text: $sec.body, axis: .vertical)
            .lineLimit(4...10)
            .padding(6)
            .background(.primary.opacity(0.04), in: .rect(cornerRadius: 8, style: .continuous))
        }
        .padding(.vertical, 4)
      }

      Button("Ajouter un point", systemImage: "plus", action: model.addCompteRenduSection)
    }
  }
}
