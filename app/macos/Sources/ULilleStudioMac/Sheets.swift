import AppKit
import SwiftUI

struct AboutSheet: View {
  @Environment(\.dismiss) private var dismiss

  var body: some View {
    VStack(alignment: .leading, spacing: 18) {
      HStack(alignment: .center, spacing: 14) {
        ZStack {
          RoundedRectangle(cornerRadius: 12, style: .continuous)
            .fill(ULBrand.bleuHorizon)
            .frame(width: 48, height: 48)
          Text("UL")
            .font(.system(size: 18, weight: .bold))
            .foregroundStyle(ULBrand.beigeSerein)
        }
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
          .fixedSize(horizontal: false, vertical: true)
      }

      VStack(alignment: .leading, spacing: 6) {
        Text("Crédits et licences")
          .font(.headline)
        Text("Styles LaTeX initiaux par Pierre Boulet (Université de Lille), distribués sous licence GNU GPL v3. Interface macOS native SwiftUI Liquid Glass pilotée par la bibliothèque partagée ulille_core.")
          .font(.callout)
          .foregroundStyle(.secondary)
          .fixedSize(horizontal: false, vertical: true)
      }

      HStack {
        Spacer()
        Button("Fermer") {
          dismiss()
        }
        .keyboardShortcut(.cancelAction)
        .ulGlassButton(.prominent)
        .tint(ULBrand.indigo)
      }
    }
    .padding(24)
    .frame(width: 480)
  }
}

struct CompilerLogSheet: View {
  let logText: String
  @Environment(\.dismiss) private var dismiss

  var body: some View {
    VStack(alignment: .leading, spacing: 14) {
      HStack {
        Label("Journal de compilation LaTeX", systemImage: "terminal")
          .font(.headline)
        Spacer()
        Button("Copier") {
          NSPasteboard.general.clearContents()
          NSPasteboard.general.setString(logText, forType: .string)
        }
        .ulGlassButton(.regular)
        Button("Fermer") {
          dismiss()
        }
        .keyboardShortcut(.cancelAction)
        .ulGlassButton(.prominent)
        .tint(ULBrand.indigo)
      }

      ScrollView {
        Text(logText.isEmpty ? "Aucun message de compilation disponible." : logText)
          .font(.system(.caption, design: .monospaced))
          .textSelection(.enabled)
          .frame(maxWidth: .infinity, alignment: .leading)
          .padding(12)
      }
      .background(.quaternary.opacity(0.4), in: RoundedRectangle(cornerRadius: 10, style: .continuous))
    }
    .padding(20)
    .frame(width: 680, height: 420)
  }
}
