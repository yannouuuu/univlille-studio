import SwiftUI

struct ContentView: View {
  @Bindable var model: ProjectModel
  @State private var columnVisibility: NavigationSplitViewVisibility = .all

  var body: some View {
    let scheme: ColorScheme = model.state.ui.dark_mode ? .dark : .light
    HStack(spacing: 0) {
      if columnVisibility != .detailOnly {
        sidebarView
          .frame(width: 222)
          .padding(10)
          .background(model.state.ui.dark_mode ? Color(white: 0.14, opacity: 0.85) : Color(white: 0.98, opacity: 0.85))
          .ulGlassSurface(cornerRadius: 16)
          .padding(.leading, 12)
          .padding(.vertical, 12)
          .transition(.move(edge: .leading).combined(with: .opacity))
      }

      HSplitView {
        stepEditor
          .frame(minWidth: 400, idealWidth: 470, maxWidth: 560, maxHeight: .infinity)

        PDFPreviewPane(model: model)
          .frame(minWidth: 380, maxWidth: .infinity, maxHeight: .infinity)
      }
    }
    .environment(\.colorScheme, scheme)
    .background(Color(nsColor: .windowBackgroundColor))
    .navigationTitle("ULille Studio")
    .navigationSubtitle(model.step.title)
    .toolbar {
      ToolbarItemGroup(placement: .navigation) {
        Button {
          withAnimation(.easeOut(duration: 0.2)) {
            columnVisibility = (columnVisibility == .detailOnly) ? .all : .detailOnly
          }
        } label: {
          Label("Barre latérale", systemImage: "sidebar.left")
        }
        .help("Afficher ou masquer la barre latérale")

        if model.step.rawValue > 0 {
          Button {
            if let prev = StudioStep(rawValue: model.step.rawValue - 1) {
              model.step = prev
            }
          } label: {
            Label("Précédent", systemImage: "chevron.left")
          }
          .help("Étape précédente")
        }
      }

      ToolbarItemGroup(placement: .primaryAction) {
        Button {
          model.toggleDarkMode()
        } label: {
          Label(
            model.state.ui.dark_mode ? "Mode clair" : "Mode sombre",
            systemImage: model.state.ui.dark_mode ? "sun.max" : "moon"
          )
        }
        .help("Basculer clair / sombre (⌘⇧D)")

        Button {
          model.resetCurrentContent()
        } label: {
          Label("Réinitialiser", systemImage: "arrow.counterclockwise")
        }
        .help("Réinitialiser le gabarit courant")

        Button {
          model.showAboutSheet = true
        } label: {
          Label("À propos", systemImage: "info.circle")
        }
        .help("À propos d'ULille Studio")

        if model.step != .export {
          Button {
            if let next = StudioStep(rawValue: model.step.rawValue + 1) {
              model.step = next
            }
          } label: {
            Label("Continuer", systemImage: "arrow.right")
          }
          .ulGlassButton(.prominent)
          .tint(ULBrand.indigo)
        } else {
          Button {
            model.exportZIPInteractive()
          } label: {
            Label("Exporter ZIP", systemImage: "archivebox.fill")
          }
          .ulGlassButton(.prominent)
          .tint(ULBrand.indigo)
        }
      }
    }
    .preferredColorScheme(model.state.ui.dark_mode ? .dark : .light)
    .onChange(of: model.state.ui.dark_mode, initial: true) { _, dark in
      NSApp.appearance = NSAppearance(named: dark ? .darkAqua : .aqua)
    }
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
    let isDark = model.state.ui.dark_mode
    let primaryFg: Color = isDark ? Color.white.opacity(0.92) : Color(white: 0.12)
    let secondaryFg: Color = isDark ? Color.white.opacity(0.62) : Color(white: 0.42)

    return VStack(alignment: .leading, spacing: 12) {
      HStack(spacing: 10) {
        ZStack {
          RoundedRectangle(cornerRadius: 9, style: .continuous)
            .fill(ULBrand.bleuHorizon)
            .frame(width: 32, height: 32)
          Text("UL")
            .font(.system(size: 12, weight: .bold))
            .foregroundStyle(ULBrand.beigeSerein)
        }
        VStack(alignment: .leading, spacing: 1) {
          Text("ULille Studio")
            .font(.headline)
            .foregroundStyle(primaryFg)
          Text("Outil non officiel")
            .font(.caption2)
            .foregroundStyle(secondaryFg)
        }
      }
      .padding(.horizontal, 14)
      .padding(.top, 8)

      VStack(spacing: 4) {
        ForEach(StudioStep.allCases) { s in
          let active = (model.step == s)
          let completed = (s.rawValue < model.step.rawValue)
          Button {
            model.step = s
          } label: {
            HStack(spacing: 10) {
              Image(systemName: completed ? "checkmark.circle.fill" : s.symbol)
                .font(.system(size: 14, weight: .semibold))
                .foregroundStyle(
                  active ? ULBrand.indigo : (completed ? Color.green : secondaryFg)
                )
                .frame(width: 20)

              Text(s.title)
                .font(.body.weight(active ? .semibold : .regular))
                .foregroundStyle(primaryFg)

              Spacer()

              Text("\(s.rawValue + 1)")
                .font(.system(.caption2, design: .monospaced))
                .foregroundStyle(active ? ULBrand.indigo : secondaryFg)
            }
            .padding(.horizontal, 10)
            .padding(.vertical, 7)
            .background(
              RoundedRectangle(cornerRadius: 9, style: .continuous)
                .fill(active ? ULBrand.indigo.opacity(isDark ? 0.24 : 0.14) : Color.clear)
            )
            .contentShape(Rectangle())
          }
          .buttonStyle(.plain)
        }
      }
      .padding(.horizontal, 10)

      Spacer()

      VStack(alignment: .leading, spacing: 4) {
        Divider()
        HStack {
          Text(model.docType.title)
            .font(.caption.weight(.medium))
            .foregroundStyle(primaryFg)
          Spacer()
          Text(model.language.label)
            .font(.caption)
            .foregroundStyle(secondaryFg)
        }
        Text("v\(String(cString: ulc_version()))")
          .font(.system(.caption2, design: .monospaced))
          .foregroundStyle(secondaryFg)
      }
      .padding(.horizontal, 14)
      .padding(.bottom, 10)
    }
    .environment(\.colorScheme, isDark ? .dark : .light)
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
