import SwiftUI

struct SettingsSheet: View {
  @Bindable var model: ProjectModel
  @Environment(\.dismiss) private var dismiss
  @State private var showLogSheet = false

  var body: some View {
    VStack(spacing: 0) {
      HStack {
        Text("Paramètres")
          .font(.title2.bold())
        Spacer()
        Button("Fermer", action: dismiss.callAsFunction)
          .keyboardShortcut(.cancelAction)
          .buttonStyle(.borderedProminent)
          .tint(ULBrand.indigo)
      }
      .padding(.horizontal, 20)
      .padding(.vertical, 14)

      Divider()

      Form {
        Section("Rédaction") {
          Picker("Langue de rédaction", selection: $model.selectedLanguage) {
            ForEach(LanguageChoice.allCases) { lang in
              Text(lang.label).tag(lang)
            }
          }
          .pickerStyle(.segmented)

          HStack(spacing: 12) {
            ZStack {
              RoundedRectangle(cornerRadius: 8)
                .fill(ULBrand.bleuHorizon)
                .frame(width: 34, height: 34)
              Text("UL")
                .font(.caption)
                .bold()
                .foregroundStyle(ULBrand.beigeSerein)
            }
            .accessibilityHidden(true)

            VStack(alignment: .leading, spacing: 2) {
              Text("Université de Lille")
                .font(.body.weight(.semibold))
              Text("42 rue Paul Duez, 59000 Lille — charte officielle")
                .font(.caption)
                .foregroundStyle(.secondary)
            }

            Spacer()

            Image(systemName: "checkmark.circle.fill")
              .foregroundStyle(ULBrand.indigo)
              .accessibilityHidden(true)
          }
          .padding(.vertical, 2)
        }

        Section("Apparence") {
          Toggle("Apparence sombre", isOn: $model.darkModeEnabled)
        }

        Section {
          Toggle("Protéger les sommaires automatiques", isOn: $model.protectAutoToc)
          Toggle("Autoriser les métadonnées avancées", isOn: $model.allowAdvancedMetadata)
          Toggle("Synchroniser le style depuis le mode Expert", isOn: $model.allowExpertStyleSync)
        } header: {
          Text("Protection et structure")
        } footer: {
          Text("Lorsque les sommaires automatiques sont protégés, la table des matières du document reste verrouillée et préservée.")
        }

        Section("Compilation LaTeX") {
          LabeledContent("Moteur actif", value: model.compileState.shortLabel)

          HStack(spacing: 10) {
            Button("Voir le journal", systemImage: "terminal") {
              showLogSheet = true
            }
            .buttonStyle(.bordered)

            Button("Recompiler maintenant", systemImage: "arrow.clockwise", action: model.recompileNow)
              .buttonStyle(.bordered)
          }
        }

        Section("Projet") {
          Button(
            "Réinitialiser le gabarit actuel",
            systemImage: "arrow.counterclockwise",
            role: .destructive,
            action: model.resetCurrentContent
          )
        }

        Section("À propos") {
          LabeledContent("Application", value: "ULille Studio \(String(cString: ulc_version()))")
          Text(String(cString: ulc_disclaimer()))
            .font(.callout)
            .foregroundStyle(.secondary)
          Text("Styles LaTeX initiaux par Pierre Boulet (Université de Lille), distribués sous licence GNU GPL v3. Interface macOS native SwiftUI pilotée par ulille_core.")
            .font(.caption)
            .foregroundStyle(.secondary)
        }
      }
      .formStyle(.grouped)
    }
    .frame(minWidth: 480, idealWidth: 520, minHeight: 460, idealHeight: 540)
    .sheet(isPresented: $showLogSheet) {
      CompilerLogSheet(logText: model.compileLog, onCopy: model.copyLogToClipboard)
    }
  }
}
