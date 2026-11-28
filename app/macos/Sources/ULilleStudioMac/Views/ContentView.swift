import SwiftUI

struct ContentView: View {
  @Bindable var model: ProjectModel
  @State private var columnVisibility: NavigationSplitViewVisibility = .all

  var body: some View {
    NavigationSplitView(columnVisibility: $columnVisibility) {
      StudioSidebarView(model: model)
        .navigationSplitViewColumnWidth(min: 190, ideal: 215, max: 260)
    } detail: {
      PDFPreviewPane(model: model)
        .frame(maxWidth: .infinity, maxHeight: .infinity)
        .ulBackgroundExtension()
    }
    .navigationSplitViewStyle(.balanced)
    .inspector(isPresented: $model.showInspector) {
      StudioInspectorView(model: model)
        .inspectorColumnWidth(min: 360, ideal: 420, max: 520)
    }
    .navigationTitle(model.docType.title)
    .navigationSubtitle(model.step.title)
    .toolbar {
      ToolbarItemGroup(placement: .principal) {
        if model.pageCount > 0 {
          Button("Page précédente", systemImage: "chevron.left", action: model.previousPage)
            .disabled(model.currentPageIndex <= 0)

          Text("\(model.currentPageIndex + 1) / \(model.pageCount)")
            .font(.callout.monospaced().weight(.medium))
            .monospacedDigit()
            .foregroundStyle(.secondary)
            .padding(.horizontal, 4)

          Button("Page suivante", systemImage: "chevron.right", action: model.nextPage)
            .disabled(model.currentPageIndex + 1 >= model.pageCount)
        }

        Button("Réduire", systemImage: "minus.magnifyingglass", action: model.zoomOut)

        Button(
          "Ajuster",
          systemImage: model.fitToWidth
            ? "arrow.up.left.and.arrow.down.right.circle.fill"
            : "arrow.up.left.and.arrow.down.right",
          action: model.toggleFitToWidth
        )
        .help("Ajuster à la fenêtre")

        Button("Agrandir", systemImage: "plus.magnifyingglass", action: model.zoomIn)

        Button("Recompiler", systemImage: "arrow.clockwise", action: model.recompileNow)
          .help("Recompiler le PDF (⌘R)")
      }

      ToolbarItem(placement: .primaryAction) {
        CompileToolbarIndicator(model: model)
      }

      ToolbarItem(placement: .primaryAction) {
        Button(
          model.state.ui.dark_mode ? "Apparence claire" : "Apparence sombre",
          systemImage: model.state.ui.dark_mode ? "sun.max" : "moon",
          action: model.toggleDarkMode
        )
        .help("Basculer clair / sombre (⌘⇧D)")
      }

      ToolbarItem(placement: .primaryAction) {
        Button(action: model.exportZIPInteractive) {
          Label("Exporter ZIP", systemImage: "square.and.arrow.up")
            .labelStyle(.titleAndIcon)
        }
        .ulGlassButton(.prominent)
        .tint(ULBrand.indigo)
        .help("Exporter l'archive Overleaf (⌘E)")
      }

      ToolbarItem(placement: .primaryAction) {
        Button("Inspecteur", systemImage: "sidebar.trailing", action: model.toggleInspector)
          .help("Afficher ou masquer l'inspecteur (⌥⌘I)")
      }
    }
    .preferredColorScheme(model.state.ui.dark_mode ? .dark : .light)
    .sheet(isPresented: $model.showAboutSheet) {
      AboutSheet()
    }
    .sheet(isPresented: $model.showLogSheet) {
      CompilerLogSheet(logText: model.compileLog, onCopy: model.copyLogToClipboard)
    }
    .task {
      await model.compileIfIdle()
    }
  }
}
