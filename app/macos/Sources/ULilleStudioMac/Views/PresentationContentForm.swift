import SwiftUI

struct PresentationContentForm: View {
  @Bindable var model: ProjectModel

  var body: some View {
    Section("Page de titre") {
      TextField("Titre du diaporama", text: $model.state.meta.title)
      TextField("Sous-titre", text: $model.state.meta.subtitle)
      TextField("Intervenant", text: $model.state.meta.author)
      TextField("Institution / faculté", text: $model.state.meta.direction)
      TextField("Date", text: $model.state.meta.date)
      Toggle("Sommaire automatique en début de section", isOn: $model.state.presentation.toc_sections)
    }

    Section("Diapositives (\(model.state.presentation.slides.count))") {
      ForEach($model.state.presentation.slides) { $slide in
        VStack(alignment: .leading, spacing: 8) {
          HStack {
            TextField("Titre de la diapositive", text: $slide.title)
              .font(.headline)

            if model.state.presentation.slides.count > 1 {
              Button("Supprimer cette diapositive", systemImage: "trash", role: .destructive) {
                model.removeSlide(id: slide.id)
              }
              .labelStyle(.iconOnly)
              .buttonStyle(.borderless)
              .help("Supprimer cette diapositive")
            }
          }

          TextField("Section", text: $slide.section)
          TextField("Sous-titre", text: $slide.subtitle)

          TextField("Contenu de la diapositive", text: $slide.body, axis: .vertical)
            .lineLimit(4...10)
            .padding(6)
            .background(.primary.opacity(0.04), in: .rect(cornerRadius: 8, style: .continuous))

          TextField("Message d'alerte (optionnel)", text: $slide.alert_text)
          TextField("Titre du bloc (optionnel)", text: $slide.block_title)
          TextField("Contenu du bloc (optionnel)", text: $slide.block_body)
        }
        .padding(.vertical, 6)
      }

      Button("Ajouter une diapositive", systemImage: "plus", action: model.addSlide)
    }
  }
}
