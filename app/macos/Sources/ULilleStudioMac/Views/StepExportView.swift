import SwiftUI

struct StepExportView: View {
  @Bindable var model: ProjectModel

  var body: some View {
    Form {
      Section {
        TextField("Nom de base du projet", text: $model.state.meta.slug)
      } header: {
        Text("Identifiant d'export")
      } footer: {
        Text("Utilisé comme nom du dossier ou de l'archive ZIP générée (\(model.suggestedSlug()).zip).")
      }

      Section("Contenu du projet autonome") {
        LabeledContent("Source LaTeX", value: "main.tex (chemins relatifs)")
        LabeledContent("Styles officiels", value: "ulille-*.sty + ulille-config.sty")
        LabeledContent("Ressources", value: "img/ + Marianne & Spectral")
        LabeledContent("Outillage", value: "Makefile, latexmkrc, LICENSES/")
      }

      Section("Actions d'export") {
        VStack(alignment: .leading, spacing: 10) {
          Button(action: model.exportZIPInteractive) {
            Label("Exporter l'archive ZIP (Overleaf)", systemImage: "archivebox.fill")
              .frame(maxWidth: .infinity)
          }
          .controlSize(.large)
          .buttonStyle(.borderedProminent)
          .tint(ULBrand.indigo)

          HStack(spacing: 10) {
            Button(action: model.exportDirectoryInteractive) {
              Label("Dossier LaTeX", systemImage: "folder")
                .frame(maxWidth: .infinity)
            }
            .controlSize(.large)
            .buttonStyle(.bordered)

            Button(action: model.exportPDFInteractive) {
              Label("Enregistrer PDF", systemImage: "doc.fill")
                .frame(maxWidth: .infinity)
            }
            .controlSize(.large)
            .buttonStyle(.bordered)
          }

          Button(action: model.copyMainTexToClipboard) {
            Label("Copier le code main.tex", systemImage: "doc.on.doc")
              .frame(maxWidth: .infinity)
          }
          .controlSize(.regular)
          .buttonStyle(.bordered)
        }
        .padding(.vertical, 4)
      }

      if let msg = model.exportBannerMessage {
        Section("Résultat") {
          HStack(spacing: 10) {
            Label(
              msg,
              systemImage: model.exportBannerIsError ? "xmark.circle.fill" : "checkmark.circle.fill"
            )
            .font(.callout)
            .foregroundStyle(model.exportBannerIsError ? .red : .green)

            Spacer()

            if model.exportBannerPath != nil {
              Button("Afficher", action: model.revealExportedPath)
                .buttonStyle(.bordered)
            }
          }
        }
      }
    }
    .formStyle(.grouped)
    .onChange(of: model.state.meta.slug) { _, _ in
      model.handleSlugChange()
    }
  }
}
