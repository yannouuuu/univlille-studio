import SwiftUI

struct ContentView: View {
  @Bindable var model: ProjectModel
  @State private var columnVisibility: NavigationSplitViewVisibility = .all

  private var pageCount: Int {
    model.pdfDocument?.pageCount ?? 0
  }

  private var itemCountBadge: Int {
    switch model.docType {
    case .rapport: return model.state.rapport.sections.count
    case .lettre: return 0
    case .compteRendu: return model.state.compte_rendu.sections.count
    case .presentation: return model.state.presentation.slides.count
    }
  }

  var body: some View {
    NavigationSplitView(columnVisibility: $columnVisibility) {
      sidebarView
        .navigationSplitViewColumnWidth(min: 190, ideal: 215, max: 260)
    } detail: {
      PDFPreviewPane(model: model)
        .frame(maxWidth: .infinity, maxHeight: .infinity)
        .ulBackgroundExtension()
    }
    .navigationSplitViewStyle(.balanced)
    .inspector(isPresented: $model.showInspector) {
      inspectorView
        .inspectorColumnWidth(min: 360, ideal: 420, max: 520)
    }
    .navigationTitle(model.docType.title)
    .navigationSubtitle(model.step.title)
    .toolbar {
      ToolbarItemGroup(placement: .principal) {
        if pageCount > 0 {
          Button {
            if model.currentPageIndex > 0 { model.currentPageIndex -= 1 }
          } label: {
            Label("Page précédente", systemImage: "chevron.left")
          }
          .disabled(model.currentPageIndex <= 0)

          Text("\(model.currentPageIndex + 1) / \(pageCount)")
            .font(.system(.callout, design: .monospaced).weight(.medium))
            .monospacedDigit()
            .foregroundStyle(.secondary)
            .padding(.horizontal, 4)

          Button {
            if model.currentPageIndex + 1 < pageCount { model.currentPageIndex += 1 }
          } label: {
            Label("Page suivante", systemImage: "chevron.right")
          }
          .disabled(model.currentPageIndex + 1 >= pageCount)
        }

        Button {
          model.fitToWidth = false
          model.zoomScale = max(0.5, model.zoomScale - 0.15)
        } label: {
          Label("Réduire", systemImage: "minus.magnifyingglass")
        }

        Button {
          model.fitToWidth.toggle()
        } label: {
          Label("Ajuster", systemImage: model.fitToWidth
            ? "arrow.up.left.and.arrow.down.right.circle.fill"
            : "arrow.up.left.and.arrow.down.right")
        }
        .help("Ajuster à la fenêtre")

        Button {
          model.fitToWidth = false
          model.zoomScale = min(2.4, model.zoomScale + 0.15)
        } label: {
          Label("Agrandir", systemImage: "plus.magnifyingglass")
        }

        Button {
          model.scheduleCompile(immediate: true)
        } label: {
          Label("Recompiler", systemImage: "arrow.clockwise")
        }
        .help("Recompiler le PDF (⌘R)")
      }

      ToolbarItem(placement: .primaryAction) {
        toolbarCompileIndicator
      }

      ToolbarItem(placement: .primaryAction) {
        Button {
          model.toggleDarkMode()
        } label: {
          Label(
            model.state.ui.dark_mode ? "Apparence claire" : "Apparence sombre",
            systemImage: model.state.ui.dark_mode ? "sun.max" : "moon"
          )
        }
        .help("Basculer clair / sombre (⌘⇧D)")
      }

      ToolbarItem(placement: .primaryAction) {
        Button {
          model.exportZIPInteractive()
        } label: {
          Label("Exporter ZIP", systemImage: "square.and.arrow.up")
            .labelStyle(.titleAndIcon)
        }
        .ulGlassButton(.prominent)
        .tint(ULBrand.indigo)
        .help("Exporter l'archive Overleaf (⌘E)")
      }

      ToolbarItem(placement: .primaryAction) {
        Button {
          model.showInspector.toggle()
        } label: {
          Label("Inspecteur", systemImage: "sidebar.trailing")
        }
        .help("Afficher ou masquer l'inspecteur (⌥⌘I)")
      }
    }
    .preferredColorScheme(model.state.ui.dark_mode ? .dark : .light)
    .sheet(isPresented: $model.showAboutSheet) {
      AboutSheet()
    }
    .sheet(isPresented: $model.showLogSheet) {
      CompilerLogSheet(logText: model.compileLog)
    }
    .onAppear {
      if case .idle = model.compileState {
        model.scheduleCompile(immediate: true)
      }
    }
  }

  private var sidebarView: some View {
    List(selection: Binding<StudioStep?>(
      get: { model.step },
      set: { next in
        if let next { model.step = next }
      }
    )) {
      Section("Étapes") {
        ForEach(StudioStep.allCases) { s in
          let badge = (s == .content && itemCountBadge > 0) ? itemCountBadge : 0
          if badge > 0 {
            Label(s.title, systemImage: s.symbol)
              .badge(badge)
              .tag(s)
          } else {
            Label(s.title, systemImage: s.symbol)
              .tag(s)
          }
        }
      }

      Section("Gabarit") {
        ForEach(DocTypeChoice.allCases) { choice in
          Button {
            model.selectDocType(choice)
          } label: {
            HStack {
              Label(choice.title, systemImage: choice.symbol)
              Spacer()
              if model.docType == choice {
                Image(systemName: "checkmark")
                  .font(.caption.weight(.semibold))
                  .foregroundStyle(ULBrand.indigo)
              }
            }
          }
        }
      }

      Section("Projet") {
        LabeledContent("Langue", value: model.language.label)

        Button {
          model.showLogSheet = true
        } label: {
          HStack {
            Label("Compilateur", systemImage: "terminal")
            Spacer()
            Text(compilerShortLabel)
              .font(.caption)
              .foregroundStyle(.secondary)
          }
        }

        Button {
          model.resetCurrentContent()
        } label: {
          Label("Réinitialiser le gabarit", systemImage: "arrow.counterclockwise")
        }

        Button {
          model.showAboutSheet = true
        } label: {
          Label("À propos", systemImage: "info.circle")
        }
      }
    }
    .listStyle(.sidebar)
  }

  private var inspectorView: some View {
    VStack(spacing: 0) {
      stepEditor
        .frame(maxWidth: .infinity, maxHeight: .infinity)

      Divider()

      HStack(spacing: 10) {
        if model.step.rawValue > 0 {
          Button {
            if let prev = StudioStep(rawValue: model.step.rawValue - 1) {
              model.step = prev
            }
          } label: {
            Label("Précédent", systemImage: "chevron.left")
          }
          .buttonStyle(.bordered)
        }

        Spacer()

        if model.step != .export {
          Button {
            if let next = StudioStep(rawValue: model.step.rawValue + 1) {
              model.step = next
            }
          } label: {
            Label("Continuer", systemImage: "chevron.right")
          }
          .buttonStyle(.borderedProminent)
          .tint(ULBrand.indigo)
        }
      }
      .padding(.horizontal, 16)
      .padding(.vertical, 10)
    }
  }

  @ViewBuilder
  private var toolbarCompileIndicator: some View {
    switch model.compileState {
    case .compiling:
      ProgressView()
        .controlSize(.small)
        .help("Compilation LaTeX en cours…")
    case let .error(summary):
      Button {
        model.showLogSheet = true
      } label: {
        Label("Erreur LaTeX", systemImage: "exclamationmark.triangle.fill")
          .foregroundStyle(.red)
      }
      .help(summary)
    default:
      EmptyView()
    }
  }

  private var compilerShortLabel: String {
    switch model.compileState {
    case let .ready(c, _): return c
    case .compiling: return "Compilation…"
    case .error: return "Erreur"
    case .unavailable: return "Absent"
    case .idle: return "Prêt"
    }
  }

  @ViewBuilder
  private var stepEditor: some View {
    switch model.step {
    case .document:
      StepDocumentView(model: model)
    case .style:
      StepStyleView(model: model)
    case .content:
      StepContentView(model: model)
    case .export:
      StepExportView(model: model)
    }
  }
}
