import SwiftUI

struct StudioSidebarView: View {
  @Bindable var model: ProjectModel

  var body: some View {
    List(selection: $model.selectedStep) {
      Section("Étapes") {
        ForEach(StudioStep.allCases) { step in
          Label(step.title, systemImage: step.symbol)
            .badge(step == .content ? model.itemCountBadge : 0)
            .tag(step)
        }
      }

      Section("Gabarit") {
        ForEach(DocTypeChoice.allCases) { choice in
          let selected = model.docType == choice
          Button {
            model.selectDocType(choice)
          } label: {
            HStack {
              Label(choice.title, systemImage: choice.symbol)
              Spacer()
              if selected {
                Image(systemName: "checkmark")
                  .font(.caption.weight(.semibold))
                  .foregroundStyle(ULBrand.indigo)
                  .accessibilityHidden(true)
              }
            }
            .frame(maxWidth: .infinity, alignment: .leading)
            .contentShape(.rect)
          }
          .buttonStyle(.plain)
          .accessibilityAddTraits(selected ? .isSelected : [])
        }
      }

      Section("Projet") {
        LabeledContent("Langue", value: model.language.label)

        Button(action: model.openLogSheet) {
          HStack {
            Label("Compilateur", systemImage: "terminal")
            Spacer()
            Text(model.compileState.shortLabel)
              .font(.caption)
              .foregroundStyle(.secondary)
          }
          .frame(maxWidth: .infinity, alignment: .leading)
          .contentShape(.rect)
        }
        .buttonStyle(.plain)

        Button(action: model.resetCurrentContent) {
          Label("Réinitialiser le gabarit", systemImage: "arrow.counterclockwise")
            .frame(maxWidth: .infinity, alignment: .leading)
            .contentShape(.rect)
        }
        .buttonStyle(.plain)

        Button(action: model.openAboutSheet) {
          Label("À propos", systemImage: "info.circle")
            .frame(maxWidth: .infinity, alignment: .leading)
            .contentShape(.rect)
        }
        .buttonStyle(.plain)
      }
    }
    .listStyle(.sidebar)
  }
}
