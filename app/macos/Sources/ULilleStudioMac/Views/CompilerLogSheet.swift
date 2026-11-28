import SwiftUI

struct CompilerLogSheet: View {
  let logText: String
  let onCopy: () -> Void
  @Environment(\.dismiss) private var dismiss

  var body: some View {
    VStack(alignment: .leading, spacing: 14) {
      HStack {
        Label("Journal de compilation LaTeX", systemImage: "terminal")
          .font(.headline)
        Spacer()
        Button("Copier", action: onCopy)
          .buttonStyle(.bordered)
        Button("Fermer", action: dismiss.callAsFunction)
          .keyboardShortcut(.cancelAction)
          .buttonStyle(.borderedProminent)
          .tint(ULBrand.indigo)
      }

      ScrollView {
        Text(logText.isEmpty ? "Aucun message de compilation disponible." : logText)
          .font(.caption.monospaced())
          .textSelection(.enabled)
          .frame(maxWidth: .infinity, alignment: .leading)
          .padding(12)
      }
      .background(.quaternary.opacity(0.4), in: .rect(cornerRadius: 10, style: .continuous))
    }
    .padding(20)
    .frame(minWidth: 540, idealWidth: 680, minHeight: 340, idealHeight: 420)
  }
}
