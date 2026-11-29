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
        Text("Nom utilisé pour les fichiers générés (\(model.suggestedSlug()).pdf / .html / .png / .zip).")
      }

      Section("Export principal (par défaut)") {
        Button(action: model.exportPDFInteractive) {
          Label("Exporter en PDF", systemImage: "doc.richtext.fill")
            .frame(maxWidth: .infinity)
        }
        .controlSize(.large)
        .buttonStyle(.borderedProminent)
        .tint(ULBrand.indigo)
      }

      Section("Web et Images") {
        Button(action: model.exportHTMLInteractive) {
          Label("Exporter en HTML autonome", systemImage: "globe")
            .frame(maxWidth: .infinity)
        }
        .controlSize(.large)
        .buttonStyle(.bordered)

        Picker("Format d'export PNG", selection: $model.pngExportMode) {
          ForEach(PNGExportMode.allCases) { mode in
            Text(mode.title).tag(mode)
          }
        }
        .pickerStyle(.segmented)

        Button(action: model.exportPNGInteractive) {
          Label(
            model.pngExportMode == .singleLongPage
              ? "Exporter en PNG (page entière)"
              : "Exporter les pages PNG (ZIP)",
            systemImage: "photo.on.rectangle"
          )
          .frame(maxWidth: .infinity)
        }
        .controlSize(.large)
        .buttonStyle(.bordered)
      }

      Section("Sources LaTeX") {
        HStack(spacing: 10) {
          Button(action: model.exportZIPInteractive) {
            Label("Archive Overleaf (ZIP)", systemImage: "archivebox")
              .frame(maxWidth: .infinity)
          }
          .buttonStyle(.bordered)

          Button(action: model.exportDirectoryInteractive) {
            Label("Dossier LaTeX", systemImage: "folder")
              .frame(maxWidth: .infinity)
          }
          .buttonStyle(.bordered)
        }

        Button(action: model.copyMainTexToClipboard) {
          Label("Copier le code main.tex", systemImage: "doc.on.doc")
            .frame(maxWidth: .infinity)
        }
        .buttonStyle(.bordered)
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
