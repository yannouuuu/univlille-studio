import SwiftUI

struct CompileToolbarIndicator: View {
  let model: ProjectModel

  var body: some View {
    switch model.compileState {
    case .compiling:
      ProgressView()
        .controlSize(.small)
        .help("Compilation LaTeX en cours…")
    case let .error(summary):
      Button("Erreur LaTeX", systemImage: "exclamationmark.triangle.fill", action: model.openLogSheet)
        .foregroundStyle(.red)
        .help(summary)
    default:
      EmptyView()
    }
  }
}
