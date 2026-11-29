import SwiftUI

struct RapportEditorView: View {
  @Bindable var model: ProjectModel
  @State private var showCoverMeta = false

  private var sections: [SectionItemDTO] {
    model.state.rapport.sections
  }

  private var activeIndex: Int {
    min(max(0, model.selectedChapterIndex), max(0, sections.count - 1))
  }

  private var activeChapterID: UUID? {
    sections.indices.contains(activeIndex) ? sections[activeIndex].id : nil
  }

  var body: some View {
    let st = model.state.style
    let fond = Color(hexString: st.fond, fallback: .white)
    let structure = Color(hexString: st.structure, fallback: ULBrand.indigo)
    let accent = Color(hexString: st.accent, fallback: ULBrand.rougeAction)
    let texte = Color(hexString: st.texte, fallback: .primary)

    ScrollView {
      VStack(alignment: .leading, spacing: 16) {
        DisclosureGroup("Couverture et informations du rapport", isExpanded: $showCoverMeta) {
          VStack(alignment: .leading, spacing: 10) {
            TextField("Titre du rapport", text: $model.state.meta.title)
              .textFieldStyle(.roundedBorder)
            TextField("Sous-titre", text: $model.state.meta.subtitle)
              .textFieldStyle(.roundedBorder)
            HStack(spacing: 10) {
              TextField("Auteur", text: $model.state.meta.author)
                .textFieldStyle(.roundedBorder)
              TextField("Date", text: $model.state.meta.date)
                .textFieldStyle(.roundedBorder)
            }
            TextField("Direction / UFR", text: $model.state.meta.direction)
              .textFieldStyle(.roundedBorder)

            if model.allowAdvancedMetadata {
              TextField("Sujet (métadonnée PDF)", text: $model.state.rapport.subject)
                .textFieldStyle(.roundedBorder)
            }

            if model.protectAutoToc {
              Label(
                "Table des matières automatique protégée (Paramètres)",
                systemImage: "lock.fill"
              )
              .font(.caption)
              .foregroundStyle(.secondary)
            } else {
              Toggle("Table des matières", isOn: $model.state.rapport.toc)
            }
          }
          .padding(.top, 8)
        }
        .padding(12)
        .background(.quaternary.opacity(0.35), in: .rect(cornerRadius: 12))

        VStack(alignment: .leading, spacing: 10) {
          HStack {
            Text("Chapitre \(sections.isEmpty ? 0 : activeIndex + 1) sur \(sections.count)")
              .font(.headline)
            Spacer()

            Button("Monter le chapitre", systemImage: "chevron.left") {
              model.moveReportSection(at: activeIndex, offset: -1)
            }
            .labelStyle(.iconOnly)
            .buttonStyle(.bordered)
            .controlSize(.small)
            .disabled(activeIndex <= 0)

            Button("Descendre le chapitre", systemImage: "chevron.right") {
              model.moveReportSection(at: activeIndex, offset: 1)
            }
            .labelStyle(.iconOnly)
            .buttonStyle(.bordered)
            .controlSize(.small)
            .disabled(activeIndex + 1 >= sections.count)

            if let id = activeChapterID, sections.count > 1 {
              Button("Supprimer ce chapitre", systemImage: "trash", role: .destructive) {
                model.removeReportSection(id: id)
              }
              .labelStyle(.iconOnly)
              .buttonStyle(.bordered)
              .controlSize(.small)
            }

            Button("Nouveau chapitre", systemImage: "plus", action: model.addReportSection)
              .buttonStyle(.borderedProminent)
              .tint(ULBrand.indigo)
              .controlSize(.small)
          }

          ScrollView(.horizontal, showsIndicators: false) {
            HStack(spacing: 8) {
              ForEach(Array(sections.enumerated()), id: \.element.id) { idx, sec in
                let isCurrent = idx == activeIndex
                Button {
                  model.selectedChapterIndex = idx
                } label: {
                  Text("\(idx + 1). \(sec.title.isEmpty ? "Chapitre" : sec.title)")
                    .font(.callout.weight(isCurrent ? .semibold : .regular))
                    .foregroundStyle(isCurrent ? .primary : .secondary)
                    .lineLimit(1)
                    .padding(.horizontal, 12)
                    .padding(.vertical, 7)
                    .background(
                      Capsule()
                        .fill(isCurrent ? ULBrand.indigo.opacity(0.14) : Color.primary.opacity(0.05))
                        .stroke(isCurrent ? ULBrand.indigo : Color.primary.opacity(0.10), lineWidth: isCurrent ? 1.5 : 1)
                    )
                }
                .buttonStyle(.plain)
                .accessibilityAddTraits(isCurrent ? .isSelected : [])
              }
            }
          }
        }

        ForEach($model.state.rapport.sections) { $sec in
          if sec.id == activeChapterID {
            VStack(alignment: .leading, spacing: 12) {
              TextField("Titre du chapitre", text: $sec.title)
                .font(.title3.bold())
                .foregroundStyle(structure)
                .textFieldStyle(.plain)

              Rectangle()
                .fill(accent)
                .frame(width: 48, height: 2)
                .accessibilityHidden(true)

              RichFormatBar(text: $sec.body)

              TextField("Rédigez le contenu du chapitre…", text: $sec.body, axis: .vertical)
                .lineLimit(10...28)
                .font(.body)
                .foregroundStyle(texte)
                .textFieldStyle(.plain)
                .padding(12)
                .background(Color.primary.opacity(0.04), in: .rect(cornerRadius: 8))
            }
            .padding(18)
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
