import SwiftUI

struct ContentView: View {
  @Bindable var model: ProjectModel
  @Environment(\.accessibilityReduceMotion) private var reduceMotion

  var body: some View {
    Group {
      if model.step == .document {
        StepDocumentView(model: model)
          .transition(stepTransition)
      } else {
        HSplitView {
          Group {
            if model.isExpertMode {
              ExpertLatexEditorView(model: model)
            } else {
              StepEditorView(model: model)
            }
          }
          .frame(minWidth: 380, idealWidth: 460, maxWidth: 580, maxHeight: .infinity)

          PDFPreviewPane(model: model)
            .frame(minWidth: 420, maxWidth: .infinity, maxHeight: .infinity)
        }
        .transition(stepTransition)
      }
    }
    .animation(reduceMotion ? nil : .smooth(duration: 0.26), value: model.step)
    .safeAreaInset(edge: .bottom, spacing: 0) {
      GuidedFooterBar(model: model)
    }
    .navigationTitle("ULille Studio")
    .navigationSubtitle(
      model.step == .document
        ? "Choisir un gabarit"
        : "\(model.docType.title) — \(model.step.title)"
    )
    .toolbar {
      ToolbarItem(placement: .principal) {
        StepNavigationBar(model: model)
      }

      if model.step != .document {
        if model.pageCount > 0 {
          ToolbarItemGroup(placement: .primaryAction) {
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

          #if compiler(>=6.2)
          if #available(macOS 26.0, *) {
            ToolbarSpacer(.fixed, placement: .primaryAction)
          }
          #endif
        }

        ToolbarItemGroup(placement: .primaryAction) {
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

        #if compiler(>=6.2)
        if #available(macOS 26.0, *) {
          ToolbarSpacer(.fixed, placement: .primaryAction)
        }
        #endif

        ToolbarItem(placement: .primaryAction) {
          Button(
            model.isExpertMode ? "Mode visuel" : "Mode Expert",
            systemImage: "chevron.left.forwardslash.chevron.right",
            action: model.toggleExpertMode
          )
          .tint(model.isExpertMode ? ULBrand.indigo : nil)
          .help("Éditeur LaTeX expert avec synchronisation du style (⌘⌥E)")
        }

        #if compiler(>=6.2)
        if #available(macOS 26.0, *) {
          ToolbarSpacer(.fixed, placement: .primaryAction)
        }
        #endif
      }

      if case let .error(summary) = model.compileState {
        ToolbarItem(placement: .primaryAction) {
          Button("Erreur LaTeX", systemImage: "exclamationmark.triangle.fill", action: model.openLogSheet)
            .tint(.red)
            .help(summary)
        }

        #if compiler(>=6.2)
        if #available(macOS 26.0, *) {
          ToolbarSpacer(.fixed, placement: .primaryAction)
        }
        #endif
      }

      ToolbarItem(placement: .primaryAction) {
        Button("Paramètres", systemImage: "gearshape", action: model.openSettingsSheet)
          .help("Paramètres, langue et compilation (⌘,)")
      }
    }
    .preferredColorScheme(model.state.ui.dark_mode ? .dark : .light)
    .sheet(isPresented: $model.showSettingsSheet) {
      SettingsSheet(model: model)
    }
    .sheet(isPresented: $model.showLogSheet) {
      CompilerLogSheet(logText: model.compileLog, onCopy: model.copyLogToClipboard)
    }
    .task {
      await model.compileIfIdle()
    }
  }

  private var stepTransition: AnyTransition {
    if reduceMotion {
      return .opacity
    }
    return .asymmetric(
      insertion: .move(edge: model.transitionForward ? .trailing : .leading).combined(with: .opacity),
      removal: .move(edge: model.transitionForward ? .leading : .trailing).combined(with: .opacity)
    )
  }
}
