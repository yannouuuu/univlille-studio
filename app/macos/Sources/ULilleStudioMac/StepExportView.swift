import SwiftUI

struct StepExportView: View {
  @Bindable var model: ProjectModel

  var body: some View {
    Form {
      Section {
        TextField("Nom de base du projet", text: Binding(
          get: { model.state.meta.slug },
          set: {
            model.state.meta.slug = $0
            model.commitChanges(recompile: false)
          }
        ))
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
          Button {
            model.exportZIPInteractive()
          } label: {
            Label("Exporter l'archive ZIP (Overleaf)", systemImage: "archivebox.fill")
              .frame(maxWidth: .infinity)
          }
          .controlSize(.large)
          .buttonStyle(.borderedProminent)
          .tint(ULBrand.indigo)

          HStack(spacing: 10) {
            Button {
              model.exportDirectoryInteractive()
            } label: {
              Label("Dossier LaTeX", systemImage: "folder")
                .frame(maxWidth: .infinity)
            }
            .controlSize(.large)
            .buttonStyle(.bordered)

            Button {
              model.exportPDFInteractive()
            } label: {
              Label("Enregistrer PDF", systemImage: "doc.fill")
                .frame(maxWidth: .infinity)
            }
            .controlSize(.large)
            .buttonStyle(.bordered)
          }

          Button {
            model.copyMainTexToClipboard()
          } label: {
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
            Image(systemName: model.exportBannerIsError ? "xmark.circle.fill" : "checkmark.circle.fill")
              .foregroundStyle(model.exportBannerIsError ? .red : .green)
            Text(msg)
              .font(.callout)
            Spacer()
            if model.exportBannerPath != nil {
              Button("Afficher") {
                model.revealExportedPath()
              }
              .buttonStyle(.bordered)
            }
          }
        }
      }
    }
    .formStyle(.grouped)
  }
}
