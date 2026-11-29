import SwiftUI

struct PresentationEditorView: View {
  @Bindable var model: ProjectModel
  @State private var showDeckMeta = false

  private var slides: [SlideItemDTO] {
    model.state.presentation.slides
  }

  private var activeIndex: Int {
    min(max(0, model.selectedSlideIndex), max(0, slides.count - 1))
  }

  private var activeSlideID: UUID? {
    slides.indices.contains(activeIndex) ? slides[activeIndex].id : nil
  }

  var body: some View {
    let st = model.state.style
    let fond = Color(hexString: st.fond, fallback: .white)
    let structure = Color(hexString: st.structure, fallback: ULBrand.indigo)
    let accent = Color(hexString: st.accent, fallback: ULBrand.rougeAction)
    let texte = Color(hexString: st.texte, fallback: .primary)

    ScrollView {
      VStack(alignment: .leading, spacing: 16) {
        DisclosureGroup("Page de titre et structure", isExpanded: $showDeckMeta) {
          VStack(alignment: .leading, spacing: 10) {
            TextField("Titre du diaporama", text: $model.state.meta.title)
              .textFieldStyle(.roundedBorder)
            TextField("Sous-titre", text: $model.state.meta.subtitle)
              .textFieldStyle(.roundedBorder)
            HStack(spacing: 10) {
              TextField("Intervenant", text: $model.state.meta.author)
                .textFieldStyle(.roundedBorder)
              TextField("Date", text: $model.state.meta.date)
                .textFieldStyle(.roundedBorder)
            }
            TextField("Institution / faculté", text: $model.state.meta.direction)
              .textFieldStyle(.roundedBorder)

            if model.protectAutoToc {
              Label(
                "Sommaire automatique en début de section protégé (Paramètres)",
                systemImage: "lock.fill"
              )
              .font(.caption)
              .foregroundStyle(.secondary)
            } else {
              Toggle("Sommaire automatique en début de section", isOn: $model.state.presentation.toc_sections)
            }
          }
          .padding(.top, 8)
        }
        .padding(12)
        .background(.quaternary.opacity(0.35), in: .rect(cornerRadius: 12))

        VStack(alignment: .leading, spacing: 10) {
          HStack {
            Text("Diapositive \(slides.isEmpty ? 0 : activeIndex + 1) sur \(slides.count)")
              .font(.headline)
            Spacer()
            Button("Déplacer à gauche", systemImage: "chevron.left") {
              model.moveSlide(at: activeIndex, offset: -1)
            }
            .labelStyle(.iconOnly)
            .buttonStyle(.bordered)
            .controlSize(.small)
            .disabled(activeIndex <= 0)

            Button("Déplacer à droite", systemImage: "chevron.right") {
              model.moveSlide(at: activeIndex, offset: 1)
            }
            .labelStyle(.iconOnly)
            .buttonStyle(.bordered)
            .controlSize(.small)
            .disabled(activeIndex + 1 >= slides.count)

            Button("Dupliquer la diapositive", systemImage: "doc.on.doc") {
              model.duplicateSlide(at: activeIndex)
            }
            .labelStyle(.iconOnly)
            .buttonStyle(.bordered)
            .controlSize(.small)
            .disabled(slides.isEmpty)

            if let id = activeSlideID, slides.count > 1 {
              Button("Supprimer la diapositive", systemImage: "trash", role: .destructive) {
                model.removeSlide(id: id)
              }
              .labelStyle(.iconOnly)
              .buttonStyle(.bordered)
              .controlSize(.small)
            }

            Button("Nouvelle diapositive", systemImage: "plus", action: model.addSlide)
              .buttonStyle(.borderedProminent)
              .tint(ULBrand.indigo)
              .controlSize(.small)
          }

          ScrollView(.horizontal, showsIndicators: false) {
            HStack(spacing: 8) {
              ForEach(Array(slides.enumerated()), id: \.element.id) { idx, slide in
                let isCurrent = idx == activeIndex
                Button {
                  model.selectedSlideIndex = idx
                } label: {
                  VStack(alignment: .leading, spacing: 3) {
                    Text("\(idx + 1). \(slide.section.isEmpty ? "Sans section" : slide.section)")
                      .font(.caption.monospacedDigit())
                      .foregroundStyle(isCurrent ? ULBrand.indigo : .secondary)
                      .lineLimit(1)
                    Text(slide.title.isEmpty ? "Diapositive" : slide.title)
                      .font(.callout.weight(isCurrent ? .semibold : .regular))
                      .foregroundStyle(.primary)
                      .lineLimit(1)
                  }
                  .frame(width: 136, alignment: .leading)
                  .padding(.horizontal, 10)
                  .padding(.vertical, 8)
                  .background(
                    RoundedRectangle(cornerRadius: 10)
                      .fill(isCurrent ? ULBrand.indigo.opacity(0.14) : Color.primary.opacity(0.05))
                      .stroke(isCurrent ? ULBrand.indigo : Color.primary.opacity(0.10), lineWidth: isCurrent ? 1.5 : 1)
                  )
                }
                .buttonStyle(.plain)
                .accessibilityLabel("Diapositive \(idx + 1) : \(slide.title)")
                .accessibilityAddTraits(isCurrent ? .isSelected : [])
              }
            }
          }
        }

        ForEach($model.state.presentation.slides) { $slide in
          if slide.id == activeSlideID {
            HStack(spacing: 0) {
              Rectangle()
                .fill(accent)
                .frame(width: 6)

              VStack(alignment: .leading, spacing: 12) {
                TextField("Section (ex. Contexte)", text: $slide.section)
                  .font(.caption.weight(.semibold))
                  .foregroundStyle(accent)
                  .textFieldStyle(.plain)
                  .padding(.horizontal, 8)
                  .padding(.vertical, 4)
                  .background(accent.opacity(0.10), in: .capsule)

                TextField("Titre de la diapositive", text: $slide.title)
                  .font(.title3.bold())
                  .foregroundStyle(structure)
                  .textFieldStyle(.plain)

                TextField("Sous-titre (optionnel)", text: $slide.subtitle)
                  .font(.subheadline)
                  .foregroundStyle(texte.opacity(0.75))
                  .textFieldStyle(.plain)

                Divider()

                RichFormatBar(text: $slide.body, inlineOnly: true)

                TextField(
                  "Rédigez vos points clés (un par ligne)…",
                  text: $slide.body,
                  axis: .vertical
                )
                .lineLimit(5...12)
                .font(.body)
                .foregroundStyle(texte)
                .textFieldStyle(.plain)
                .padding(10)
                .background(Color.primary.opacity(0.04), in: .rect(cornerRadius: 8))

                VStack(alignment: .leading, spacing: 8) {
                  TextField("Mise en avant / alerte (optionnel)", text: $slide.alert_text)
                    .textFieldStyle(.roundedBorder)

                  HStack(spacing: 8) {
                    TextField("Titre d'encadré (optionnel)", text: $slide.block_title)
                      .textFieldStyle(.roundedBorder)
                    TextField("Contenu de l'encadré", text: $slide.block_body)
                      .textFieldStyle(.roundedBorder)
                  }
                }
                .padding(10)
                .background(structure.opacity(0.06), in: .rect(cornerRadius: 8))
              }
              .padding(18)
            }
            .background(fond, in: .rect(cornerRadius: 12))
            .overlay {
              RoundedRectangle(cornerRadius: 12)
                .stroke(Color.primary.opacity(0.12), lineWidth: 1)
            }
          }
        }
      }
      .padding(16)
    }
  }
}
