import SwiftUI

struct StepContentView: View {
  @Bindable var model: ProjectModel

  var body: some View {
    Form {
      if !model.validationErrors.isEmpty {
        Section {
          VStack(alignment: .leading, spacing: 4) {
            ForEach(model.validationErrors) { err in
              Label(err.message, systemImage: "exclamationmark.triangle.fill")
                .font(.caption)
                .foregroundStyle(.orange)
            }
          }
        } header: {
          Text("Champs requis")
        }
      }

      switch model.docType {
      case .rapport:
        rapportForm
      case .lettre:
        lettreForm
      case .compteRendu:
        compteRenduForm
      case .presentation:
        presentationForm
      }
    }
    .formStyle(.grouped)
  }

  // MARK: - Rapport

  @ViewBuilder
  private var rapportForm: some View {
    Section("Informations du rapport") {
      TextField("Titre", text: metaBinding(\.title))
      TextField("Sous-titre", text: metaBinding(\.subtitle))
      TextField("Auteur", text: metaBinding(\.author))
      TextField("Direction / UFR", text: metaBinding(\.direction))
      TextField("Sujet (métadonnée PDF)", text: binding(\.rapport.subject))
      TextField("Date", text: metaBinding(\.date))
      Toggle("Table des matières", isOn: binding(\.rapport.toc))
    }

    Section {
      ForEach($model.state.rapport.sections) { $sec in
        VStack(alignment: .leading, spacing: 8) {
          HStack {
            TextField("Titre du chapitre", text: Binding(
              get: { sec.title },
              set: { sec.title = $0; model.commitChanges() }
            ))
            .font(.headline)

            if model.state.rapport.sections.count > 1 {
              Button(role: .destructive) {
                model.state.rapport.sections.removeAll { $0.id == sec.id }
                model.commitChanges()
              } label: {
                Image(systemName: "trash")
              }
              .buttonStyle(.borderless)
              .help("Supprimer ce chapitre")
            }
          }

          TextEditor(text: Binding(
            get: { sec.body },
            set: { sec.body = $0; model.commitChanges() }
          ))
          .font(.body)
          .frame(minHeight: 74)
          .scrollContentBackground(.hidden)
          .padding(6)
          .background(Color.primary.opacity(0.04), in: RoundedRectangle(cornerRadius: 8))
        }
        .padding(.vertical, 4)
      }

      Button {
        model.state.rapport.sections.append(
          SectionItemDTO(title: "Nouveau chapitre", body: "Rédigez le contenu ici.")
        )
        model.commitChanges()
      } label: {
        Label("Ajouter un chapitre", systemImage: "plus")
      }
    } header: {
      Text("Chapitres (\(model.state.rapport.sections.count))")
    }
  }

  // MARK: - Lettre

  @ViewBuilder
  private var lettreForm: some View {
    Section("Expéditeur et destinataire") {
      TextField("Direction / service", text: binding(\.lettre.direction))
      TextField("Émetteur", text: binding(\.lettre.emitter))
      TextField("Adresse retour", text: binding(\.lettre.address))
      TextField("Lieu et date", text: binding(\.lettre.location_date))
      TextField("Signature", text: binding(\.lettre.signature))

      VStack(alignment: .leading, spacing: 4) {
        Text("Destinataire")
          .font(.caption)
          .foregroundStyle(.secondary)
        TextEditor(text: binding(\.lettre.recipient))
          .frame(minHeight: 62)
          .scrollContentBackground(.hidden)
          .padding(6)
          .background(Color.primary.opacity(0.04), in: RoundedRectangle(cornerRadius: 8))
      }
    }

    Section("Message") {
      TextField("Objet", text: binding(\.lettre.object))
      TextEditor(text: binding(\.lettre.body))
        .frame(minHeight: 150)
        .scrollContentBackground(.hidden)
        .padding(6)
        .background(Color.primary.opacity(0.04), in: RoundedRectangle(cornerRadius: 8))
    }
  }

  // MARK: - Compte-rendu

  @ViewBuilder
  private var compteRenduForm: some View {
    Section("Informations de la réunion") {
      TextField("Intitulé du compte-rendu", text: binding(\.compte_rendu.title))
      TextField("Date", text: binding(\.compte_rendu.date))
      TextField("Lieu", text: binding(\.compte_rendu.location))
      TextField("Auteur / secrétariat", text: metaBinding(\.author))
      Toggle("Sommaire compact", isOn: binding(\.compte_rendu.toc))
    }

    Section {
      ForEach($model.state.compte_rendu.participants) { $part in
        HStack(spacing: 10) {
          Toggle("", isOn: Binding(
            get: { part.present },
            set: { part.present = $0; model.commitChanges() }
          ))
          .labelsHidden()
          .help("Présent(e)")

          TextField("Nom", text: Binding(
            get: { part.name },
            set: { part.name = $0; model.commitChanges() }
          ))
          TextField("Fonction", text: Binding(
            get: { part.role },
            set: { part.role = $0; model.commitChanges() }
          ))

          Button(role: .destructive) {
            model.state.compte_rendu.participants.removeAll { $0.id == part.id }
            model.commitChanges()
          } label: {
            Image(systemName: "trash")
          }
          .buttonStyle(.borderless)
        }
      }

      Button {
        model.state.compte_rendu.participants.append(
          ParticipantItemDTO(name: "Nouvelle personne", role: "Fonction", present: true)
        )
        model.commitChanges()
      } label: {
        Label("Ajouter un participant", systemImage: "plus")
      }
    } header: {
      Text("Participants (\(model.state.compte_rendu.participants.count))")
    }

    Section {
      ForEach($model.state.compte_rendu.sections) { $sec in
        VStack(alignment: .leading, spacing: 8) {
          HStack {
            TextField("Point de l'ordre du jour", text: Binding(
              get: { sec.title },
              set: { sec.title = $0; model.commitChanges() }
            ))
            .font(.headline)

            if model.state.compte_rendu.sections.count > 1 {
              Button(role: .destructive) {
                model.state.compte_rendu.sections.removeAll { $0.id == sec.id }
                model.commitChanges()
              } label: {
                Image(systemName: "trash")
              }
              .buttonStyle(.borderless)
            }
          }
          TextEditor(text: Binding(
            get: { sec.body },
            set: { sec.body = $0; model.commitChanges() }
          ))
          .frame(minHeight: 70)
          .scrollContentBackground(.hidden)
          .padding(6)
          .background(Color.primary.opacity(0.04), in: RoundedRectangle(cornerRadius: 8))
        }
        .padding(.vertical, 4)
      }

      Button {
        model.state.compte_rendu.sections.append(
          SectionItemDTO(title: "Nouveau point", body: "Décisions et prochaines étapes.")
        )
        model.commitChanges()
      } label: {
        Label("Ajouter un point", systemImage: "plus")
      }
    } header: {
      Text("Ordre du jour (\(model.state.compte_rendu.sections.count))")
    }
  }

  // MARK: - Présentation

  @ViewBuilder
  private var presentationForm: some View {
    Section("Page de titre") {
      TextField("Titre du diaporama", text: metaBinding(\.title))
      TextField("Sous-titre", text: metaBinding(\.subtitle))
      TextField("Intervenant", text: metaBinding(\.author))
      TextField("Institution / faculté", text: metaBinding(\.direction))
      TextField("Date", text: metaBinding(\.date))
      Toggle("Sommaire automatique en début de section", isOn: binding(\.presentation.toc_sections))
    }

    Section {
      ForEach($model.state.presentation.slides) { $slide in
        VStack(alignment: .leading, spacing: 8) {
          HStack {
            TextField("Titre de la diapositive", text: Binding(
              get: { slide.title },
              set: { slide.title = $0; model.commitChanges() }
            ))
            .font(.headline)

            if model.state.presentation.slides.count > 1 {
              Button(role: .destructive) {
                model.state.presentation.slides.removeAll { $0.id == slide.id }
                model.commitChanges()
              } label: {
                Image(systemName: "trash")
              }
              .buttonStyle(.borderless)
            }
          }

          TextField("Section", text: Binding(
            get: { slide.section },
            set: { slide.section = $0; model.commitChanges() }
          ))
          TextField("Sous-titre", text: Binding(
            get: { slide.subtitle },
            set: { slide.subtitle = $0; model.commitChanges() }
          ))

          TextEditor(text: Binding(
            get: { slide.body },
            set: { slide.body = $0; model.commitChanges() }
          ))
          .frame(minHeight: 68)
          .scrollContentBackground(.hidden)
          .padding(6)
          .background(Color.primary.opacity(0.04), in: RoundedRectangle(cornerRadius: 8))

          TextField("Message d'alerte (optionnel)", text: Binding(
            get: { slide.alert_text },
            set: { slide.alert_text = $0; model.commitChanges() }
          ))
          TextField("Titre du bloc (optionnel)", text: Binding(
            get: { slide.block_title },
            set: { slide.block_title = $0; model.commitChanges() }
          ))
          TextField("Contenu du bloc (optionnel)", text: Binding(
            get: { slide.block_body },
            set: { slide.block_body = $0; model.commitChanges() }
          ))
        }
        .padding(.vertical, 6)
      }

      Button {
        model.state.presentation.slides.append(
          SlideItemDTO(
            section: "Section",
            title: "Nouvelle diapositive",
            subtitle: "",
            body: "- Point clé 1\n- Point clé 2",
            alert_text: "",
            block_title: "",
            block_body: ""
          )
        )
        model.commitChanges()
      } label: {
        Label("Ajouter une diapositive", systemImage: "plus")
      }
    } header: {
      Text("Diapositives (\(model.state.presentation.slides.count))")
    }
  }

  private func metaBinding(_ keyPath: WritableKeyPath<MetaDTO, String>) -> Binding<String> {
    Binding(
      get: { model.state.meta[keyPath: keyPath] },
      set: {
        model.state.meta[keyPath: keyPath] = $0
        model.commitChanges()
      }
    )
  }

  private func binding<Value>(_ keyPath: WritableKeyPath<StudioStateDTO, Value>) -> Binding<Value> {
    Binding(
      get: { model.state[keyPath: keyPath] },
      set: {
        model.state[keyPath: keyPath] = $0
        model.commitChanges()
      }
    )
  }
}
