import SwiftUI

struct ExpertLatexEditorView: View {
  @Bindable var model: ProjectModel

  var body: some View {
    VStack(spacing: 0) {
      HStack(spacing: 10) {
        Label("Mode Expert LaTeX", systemImage: "chevron.left.forwardslash.chevron.right")
          .font(.headline)

        Spacer()

        Button("Régénérer", systemImage: "arrow.counterclockwise", action: model.regenerateExpertLatex)
          .buttonStyle(.bordered)
          .controlSize(.small)
          .help("Réinitialiser main.tex depuis l'éditeur visuel")

        Button("Mode visuel", systemImage: "rectangle.and.pencil.and.ellipsis", action: model.toggleExpertMode)
          .buttonStyle(.borderedProminent)
          .tint(ULBrand.indigo)
          .controlSize(.small)
      }
      .padding(.horizontal, 14)
      .padding(.vertical, 10)
      .background(.bar)

      Divider()

      StylePaletteStrip(style: model.state.style, docType: model.docType)
        .padding(.horizontal, 14)
        .padding(.vertical, 6)
        .background(.quaternary.opacity(0.25))

      Divider()

      if model.expertTocWarning {
        HStack(spacing: 10) {
          Label(
            "Le sommaire automatique est protégé dans les Paramètres.",
            systemImage: "exclamationmark.triangle.fill"
          )
          .font(.caption)
          .foregroundStyle(.orange)

          Spacer()

          Button("Restaurer le sommaire", action: model.restoreExpertToc)
            .buttonStyle(.bordered)
            .controlSize(.small)
        }
        .padding(.horizontal, 14)
        .padding(.vertical, 8)
        .background(.orange.opacity(0.12))

        Divider()
      }

      TextEditor(text: $model.expertLatexSource)
        .font(.callout.monospaced())
        .autocorrectionDisabled(true)
        .scrollContentBackground(.hidden)
        .padding(10)
        .background(Color(nsColor: .textBackgroundColor))
        .onChange(of: model.expertLatexSource) { _, _ in
          model.handleExpertLatexChange()
        }
    }
  }
}
