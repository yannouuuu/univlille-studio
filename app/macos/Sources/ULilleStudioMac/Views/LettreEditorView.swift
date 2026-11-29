import SwiftUI

struct LettreEditorView: View {
  @Bindable var model: ProjectModel
  @State private var showPartiesMeta = false
  @State private var letterCanvasID = UUID()

  var body: some View {
    let st = model.state.style
    let accent = Color(hexString: st.accent, fallback: ULBrand.rougeAction)
    let texte = Color(hexString: st.texte, fallback: .primary)

    VStack(spacing: 0) {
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
      .background(.bar)

      Divider()

      WordPageCanvasView(
        model: model,
        itemID: letterCanvasID,
        aspectRatio: 210.0 / 297.0,
        inlineOnly: false,
        bodyText: $model.state.lettre.body
      ) {
        VStack(alignment: .leading, spacing: 8) {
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
        }
      } footer: {
        HStack {
          Spacer()
          TextField("Signature", text: $model.state.lettre.signature)
            .font(.callout)
            .foregroundStyle(texte.opacity(0.85))
            .multilineTextAlignment(.trailing)
            .textFieldStyle(.plain)
            .frame(maxWidth: 220)
        }
      }
    }
  }
}
