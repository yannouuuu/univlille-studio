import SwiftUI

struct CompteRenduEditorView: View {
  @Bindable var model: ProjectModel
  @State private var showMeetingMeta = false

  private var sections: [SectionItemDTO] {
    model.state.compte_rendu.sections
  }

  private var activeIndex: Int {
    min(max(0, model.selectedAgendaIndex), max(0, sections.count - 1))
  }

  private var activeSectionID: UUID? {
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
        DisclosureGroup(
          "Réunion et participants (\(model.state.compte_rendu.participants.count))",
          isExpanded: $showMeetingMeta
        ) {
          VStack(alignment: .leading, spacing: 10) {
            TextField("Intitulé du compte-rendu", text: $model.state.compte_rendu.title)
              .textFieldStyle(.roundedBorder)
            HStack(spacing: 10) {
              TextField("Date", text: $model.state.compte_rendu.date)
                .textFieldStyle(.roundedBorder)
              TextField("Lieu", text: $model.state.compte_rendu.location)
                .textFieldStyle(.roundedBorder)
            }
            TextField("Auteur / secrétariat", text: $model.state.meta.author)
              .textFieldStyle(.roundedBorder)

            if model.protectAutoToc {
              Label("Sommaire compact automatique protégé (Paramètres)", systemImage: "lock.fill")
                .font(.caption)
                .foregroundStyle(.secondary)
            } else {
              Toggle("Sommaire compact", isOn: $model.state.compte_rendu.toc)
            }

            Divider()

            HStack {
              Text("Participants")
                .font(.subheadline.weight(.semibold))
              Spacer()
              Button("Ajouter un participant", systemImage: "plus", action: model.addParticipant)
                .buttonStyle(.bordered)
                .controlSize(.small)
            }

            ForEach($model.state.compte_rendu.participants) { $part in
              HStack(spacing: 8) {
                Toggle("Présent(e)", isOn: $part.present)
                  .labelsHidden()
                  .help("Présent(e)")
                TextField("Nom", text: $part.name)
                  .textFieldStyle(.roundedBorder)
                TextField("Fonction", text: $part.role)
                  .textFieldStyle(.roundedBorder)
                Button("Supprimer ce participant", systemImage: "trash", role: .destructive) {
                  model.removeParticipant(id: part.id)
                }
                .labelStyle(.iconOnly)
                .buttonStyle(.borderless)
              }
            }
          }
          .padding(.top, 8)
        }
        .padding(12)
        .background(.quaternary.opacity(0.35), in: .rect(cornerRadius: 12))

        VStack(alignment: .leading, spacing: 10) {
          HStack {
            Text("Point \(sections.isEmpty ? 0 : activeIndex + 1) sur \(sections.count)")
              .font(.headline)
            Spacer()

            Button("Déplacer avant", systemImage: "chevron.left") {
              model.moveCompteRenduSection(at: activeIndex, offset: -1)
            }
            .labelStyle(.iconOnly)
            .buttonStyle(.bordered)
            .controlSize(.small)
            .disabled(activeIndex <= 0)

            Button("Déplacer après", systemImage: "chevron.right") {
              model.moveCompteRenduSection(at: activeIndex, offset: 1)
            }
            .labelStyle(.iconOnly)
            .buttonStyle(.bordered)
            .controlSize(.small)
            .disabled(activeIndex + 1 >= sections.count)

            if let id = activeSectionID, sections.count > 1 {
              Button("Supprimer ce point", systemImage: "trash", role: .destructive) {
                model.removeCompteRenduSection(id: id)
              }
              .labelStyle(.iconOnly)
              .buttonStyle(.bordered)
              .controlSize(.small)
            }

            Button("Nouveau point", systemImage: "plus", action: model.addCompteRenduSection)
              .buttonStyle(.borderedProminent)
              .tint(ULBrand.indigo)
              .controlSize(.small)
          }

          ScrollView(.horizontal, showsIndicators: false) {
            HStack(spacing: 8) {
              ForEach(Array(sections.enumerated()), id: \.element.id) { idx, sec in
                let isCurrent = idx == activeIndex
                Button {
                  model.selectedAgendaIndex = idx
                } label: {
                  Text("\(idx + 1). \(sec.title.isEmpty ? "Point" : sec.title)")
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

        ForEach($model.state.compte_rendu.sections) { $sec in
          if sec.id == activeSectionID {
            VStack(alignment: .leading, spacing: 12) {
              TextField("Point de l'ordre du jour", text: $sec.title)
                .font(.title3.bold())
                .foregroundStyle(structure)
                .textFieldStyle(.plain)

              Rectangle()
                .fill(accent)
                .frame(width: 48, height: 2)
                .accessibilityHidden(true)

              RichFormatBar(text: $sec.body)

              TextField("Rédigez les notes et décisions…", text: $sec.body, axis: .vertical)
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
