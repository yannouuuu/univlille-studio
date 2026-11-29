import SwiftUI

struct StepEditorView: View {
  @Bindable var model: ProjectModel

  var body: some View {
    switch model.step {
    case .document:
      EmptyView()
    case .style:
      StepStyleView(model: model)
    case .content:
      StepContentView(model: model)
    case .export:
      StepExportView(model: model)
    }
  }
}
