import SwiftUI

struct LettreContentForm: View {
  @Bindable var model: ProjectModel

  var body: some View {
    Section("Expéditeur et destinataire") {
      TextField("Direction / service", text: $model.state.lettre.direction)
      TextField("Émetteur", text: $model.state.lettre.emitter)
      TextField("Adresse retour", text: $model.state.lettre.address)
      TextField("Lieu et date", text: $model.state.lettre.location_date)
      TextField("Signature", text: $model.state.lettre.signature)

      VStack(alignment: .leading, spacing: 4) {
        Text("Destinataire")
          .font(.caption)
          .foregroundStyle(.secondary)
        TextField("Adresse du destinataire", text: $model.state.lettre.recipient, axis: .vertical)
          .lineLimit(3...6)
          .padding(6)
          .background(.primary.opacity(0.04), in: .rect(cornerRadius: 8, style: .continuous))
      }
    }

    Section("Message") {
      TextField("Objet", text: $model.state.lettre.object)
      TextField("Corps de la lettre", text: $model.state.lettre.body, axis: .vertical)
        .lineLimit(6...14)
        .padding(6)
        .background(.primary.opacity(0.04), in: .rect(cornerRadius: 8, style: .continuous))
    }
  }
}
