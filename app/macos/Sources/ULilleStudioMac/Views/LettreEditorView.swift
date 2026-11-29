import SwiftUI

struct LettreEditorView: View {
  @Bindable var model: ProjectModel
  @State private var showPartiesMeta = false

  var body: some View {
    let st = model.state.style
    let fond = Color(hexString: st.fond, fallback: .white)
    let accent = Color(hexString: st.accent, fallback: ULBrand.rougeAction)
    let texte = Color(hexString: st.texte, fallback: .primary)

    ScrollView {
      VStack(alignment: .leading, spacing: 16) {
        DisclosureGroup("Expéditeur et destinataire", isExpanded: $showPartiesMeta) {
          VStack(alignment: .leading, spacing: 10) {
            TextField("Direction / service", text: $model.state.lettre.direction)
              .textFieldStyle(.roundedBorder)
            HStack(spacing: 10) {
              TextField("Émetteur", text: $model.state.lettre.emitter)
                .textFieldStyle(.roundedBorder)
              TextField("Lieu et date", text: $model.state.lettre.location_date)
                .textFieldStyle(.roundedBorder)
            }
            TextField("Adresse retour", text: $model.state.lettre.address)
              .textFieldStyle(.roundedBorder)
            TextField("Adresse du destinataire", text: $model.state.lettre.recipient, axis: .vertical)
              .lineLimit(2...5)
              .textFieldStyle(.roundedBorder)
            TextField("Signature", text: $model.state.lettre.signature)
              .textFieldStyle(.roundedBorder)
          }
          .padding(.top, 8)
        }
        .padding(12)
        .background(.quaternary.opacity(0.35), in: .rect(cornerRadius: 12))

        VStack(alignment: .leading, spacing: 12) {
          Rectangle()
            .fill(ULBrand.bleuHorizon)
            .frame(height: 3)
            .accessibilityHidden(true)

          TextField("Objet du courrier", text: $model.state.lettre.object)
            .font(.title3.bold())
            .foregroundStyle(texte)
            .textFieldStyle(.plain)

          Rectangle()
            .fill(accent)
            .frame(width: 48, height: 2)
            .accessibilityHidden(true)

          RichFormatBar(text: $model.state.lettre.body)

          TextField("Rédigez le corps de votre lettre…", text: $model.state.lettre.body, axis: .vertical)
            .lineLimit(10...28)
            .font(.body)
            .foregroundStyle(texte)
            .textFieldStyle(.plain)
            .padding(12)
            .background(Color.primary.opacity(0.04), in: .rect(cornerRadius: 8))
        }
        .padding(18)
        .background(fond, in: .rect(cornerRadius: 12))
        .overlay {
          RoundedRectangle(cornerRadius: 12)
            .stroke(Color.primary.opacity(0.12), lineWidth: 1)
        }
      }
      .padding(16)
    }
  }
}
