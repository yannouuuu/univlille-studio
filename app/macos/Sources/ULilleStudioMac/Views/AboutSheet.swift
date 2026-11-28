import SwiftUI

struct AboutSheet: View {
  @Environment(\.dismiss) private var dismiss

  var body: some View {
    ScrollView {
      VStack(alignment: .leading, spacing: 18) {
        HStack(alignment: .center, spacing: 14) {
          ZStack {
            RoundedRectangle(cornerRadius: 12, style: .continuous)
              .fill(ULBrand.bleuHorizon)
              .frame(width: 48, height: 48)
            Text("UL")
              .font(.headline)
              .bold()
              .foregroundStyle(ULBrand.beigeSerein)
          }
          .accessibilityHidden(true)

          VStack(alignment: .leading, spacing: 3) {
            Text("ULille Studio")
              .font(.title2.weight(.semibold))
            Text("Version \(String(cString: ulc_version())) — \(String(cString: ulc_disclaimer()))")
              .font(.subheadline)
              .foregroundStyle(.secondary)
          }
          Spacer()
        }

        Divider()

        VStack(alignment: .leading, spacing: 8) {
          Text("Flux de rédaction")
            .font(.headline)
          Text("Configurez le gabarit (rapport, lettre, compte-rendu ou présentation Beamer), ajustez la palette et la typographie, rédigez le contenu puis exportez une archive Overleaf, un projet autonome ou le PDF compilé.")
            .font(.callout)
            .foregroundStyle(.secondary)
        }

        VStack(alignment: .leading, spacing: 6) {
          Text("Crédits et licences")
            .font(.headline)
          Text("Styles LaTeX initiaux par Pierre Boulet (Université de Lille), distribués sous licence GNU GPL v3. Interface macOS native SwiftUI Liquid Glass pilotée par la bibliothèque partagée ulille_core.")
            .font(.callout)
            .foregroundStyle(.secondary)
        }

        HStack {
          Spacer()
          Button("Fermer", action: dismiss.callAsFunction)
            .keyboardShortcut(.cancelAction)
            .buttonStyle(.borderedProminent)
            .tint(ULBrand.indigo)
        }
      }
      .padding(24)
    }
    .frame(minWidth: 440, idealWidth: 480, maxWidth: 560)
  }
}
