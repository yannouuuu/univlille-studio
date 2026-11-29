import SwiftUI

struct StepStyleView: View {
  @Bindable var model: ProjectModel

  var body: some View {
    Form {
      Section("Harmonie visuelle") {
        VStack(alignment: .leading, spacing: 10) {
          StylePaletteStrip(style: model.state.style, docType: model.docType)

          Picker("Harmonie", selection: $model.selectedPreset) {
            ForEach(PresetChoice.allCases) { preset in
              Text(preset.label).tag(preset)
            }
          }
          .pickerStyle(.segmented)
          .labelsHidden()

          if model.docType == .presentation {
            Picker("Thème Beamer", selection: $model.selectedBeamerTheme) {
              ForEach(BeamerThemeChoice.allCases) { theme in
                Text(theme.label).tag(theme)
              }
            }
            .pickerStyle(.segmented)
            .labelsHidden()
          }
        }
        .padding(.vertical, 2)
      }

      Section("Palette du document") {
        StyleColorRow(label: "Fond de page", hex: $model.state.style.fond)
        StyleColorRow(label: "Texte courant", hex: $model.state.style.texte)
        StyleColorRow(label: "Structure & titres", hex: $model.state.style.structure)
        StyleColorRow(label: "Couleur d'accent", hex: $model.state.style.accent)
        StyleColorRow(label: "Surligneur", hex: $model.state.style.surligneur)
        StyleColorRow(label: "Liens hypertextes", hex: $model.state.style.liens)
      }

      if model.docType == .rapport {
        Section("Couverture du rapport") {
          StyleColorRow(label: "Fond de couverture", hex: $model.state.style.cover_fond)
          StyleColorRow(label: "Bloc bas", hex: $model.state.style.cover_bloc)
          StyleColorRow(label: "Texte couverture", hex: $model.state.style.cover_texte)

          Picker("Logo de couverture", selection: $model.selectedCoverLogoVariant) {
            ForEach(LogoChoice.allCases) { v in
              Text(v.label).tag(v)
            }
          }
        }
      }

      Section("Logos et typographie") {
        Picker("Logo principal", selection: $model.selectedLogoVariant) {
          ForEach(LogoChoice.allCases) { v in
            Text(v.label).tag(v)
          }
        }

        LabeledContent("Hauteur du logo") {
          HStack(spacing: 8) {
            Slider(value: $model.state.style.logo_height_cm, in: 0.8...3.5, step: 0.1) {
              Text("Hauteur du logo")
            }
            .labelsHidden()
            .frame(width: 112)
            .accessibilityValue("\(model.state.style.logo_height_cm, format: .number.precision(.fractionLength(1))) cm")

            Text("\(model.state.style.logo_height_cm, format: .number.precision(.fractionLength(1))) cm")
              .font(.caption.monospaced())
              .monospacedDigit()
              .foregroundStyle(.secondary)
              .frame(width: 52, alignment: .trailing)
          }
        }

        Picker("Police principale", selection: $model.state.style.main_font) {
          Text("Spectral (sérif)").tag("Spectral")
          Text("Marianne (sans-sérif)").tag("Marianne")
        }

        Picker("Police de titrage", selection: $model.state.style.sans_font) {
          Text("Marianne").tag("Marianne")
          Text("Spectral").tag("Spectral")
        }

        Stepper(value: $model.state.style.font_size_pt, in: 8...12) {
          LabeledContent("Corps du texte") {
            Text("\(model.state.style.font_size_pt) pt")
              .font(.caption.monospaced())
              .monospacedDigit()
              .foregroundStyle(.secondary)
          }
        }

        LabeledContent("Interligne") {
          HStack(spacing: 8) {
            Slider(value: $model.state.style.linespread, in: 1.0...1.8, step: 0.05) {
              Text("Interligne")
            }
            .labelsHidden()
            .frame(width: 112)
            .accessibilityValue(Text(model.state.style.linespread, format: .number.precision(.fractionLength(2))))

            Text(model.state.style.linespread, format: .number.precision(.fractionLength(2)))
              .font(.caption.monospaced())
              .monospacedDigit()
              .foregroundStyle(.secondary)
              .frame(width: 44, alignment: .trailing)
          }
        }

        if model.docType == .rapport || model.docType == .compteRendu {
          Toggle("Mise en page recto-verso (twoside)", isOn: $model.state.style.twoside)
        }
      }
    }
    .formStyle(.grouped)
    .onChange(of: model.state.style) { _, _ in
      model.handleStyleChange()
    }
  }
}
