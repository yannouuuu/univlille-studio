import SwiftUI

struct StepStyleView: View {
  @Bindable var model: ProjectModel

  private var presetBinding: Binding<PresetChoice> {
    Binding(
      get: { PresetChoice(rawValue: model.state.style.preset) ?? .institutionnel },
      set: { model.applyPreset($0) }
    )
  }

  private var beamerThemeBinding: Binding<BeamerThemeChoice> {
    Binding(
      get: { BeamerThemeChoice(rawValue: model.state.style.beamer_theme) ?? .projet },
      set: {
        model.state.style.beamer_theme = $0.rawValue
        model.commitChanges()
      }
    )
  }

  var body: some View {
    Form {
      Section("Harmonie visuelle") {
        VStack(alignment: .leading, spacing: 10) {
          Picker("Harmonie", selection: presetBinding) {
            ForEach(PresetChoice.allCases) { preset in
              Text(preset.label).tag(preset)
            }
          }
          .pickerStyle(.segmented)
          .labelsHidden()

          if model.docType == .presentation {
            Picker("Thème Beamer", selection: beamerThemeBinding) {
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
        StyleColorRow(label: "Fond de page", hex: hexBinding(\.fond))
        StyleColorRow(label: "Texte courant", hex: hexBinding(\.texte))
        StyleColorRow(label: "Structure & titres", hex: hexBinding(\.structure))
        StyleColorRow(label: "Couleur d'accent", hex: hexBinding(\.accent))
        StyleColorRow(label: "Surligneur", hex: hexBinding(\.surligneur))
        StyleColorRow(label: "Liens hypertextes", hex: hexBinding(\.liens))
      }

      if model.docType == .rapport {
        Section("Couverture du rapport") {
          StyleColorRow(label: "Fond de couverture", hex: hexBinding(\.cover_fond))
          StyleColorRow(label: "Bloc bas", hex: hexBinding(\.cover_bloc))
          StyleColorRow(label: "Texte couverture", hex: hexBinding(\.cover_texte))

          Picker("Logo de couverture", selection: Binding(
            get: { LogoChoice(rawValue: model.state.style.cover_logo_variant) ?? .noir },
            set: {
              model.state.style.cover_logo_variant = $0.rawValue
              model.commitChanges()
            }
          )) {
            ForEach(LogoChoice.allCases) { v in
              Text(v.label).tag(v)
            }
          }
        }
      }

      Section("Logos et typographie") {
        Picker("Logo principal", selection: Binding(
          get: { LogoChoice(rawValue: model.state.style.logo_variant) ?? .noir },
          set: {
            model.state.style.logo_variant = $0.rawValue
            model.commitChanges()
          }
        )) {
          ForEach(LogoChoice.allCases) { v in
            Text(v.label).tag(v)
          }
        }

        HStack {
          Text("Hauteur du logo")
          Spacer()
          Slider(
            value: Binding(
              get: { model.state.style.logo_height_cm },
              set: {
                model.state.style.logo_height_cm = $0
                model.commitChanges()
              }
            ),
            in: 0.8...3.5,
            step: 0.1
          )
          .frame(width: 140)
          Text(String(format: "%.1f cm", model.state.style.logo_height_cm))
            .font(.system(.caption, design: .monospaced))
            .foregroundStyle(.secondary)
            .frame(width: 52, alignment: .trailing)
        }

        Picker("Police principale", selection: Binding(
          get: { model.state.style.main_font },
          set: {
            model.state.style.main_font = $0
            model.commitChanges()
          }
        )) {
          Text("Spectral (sérif)").tag("Spectral")
          Text("Marianne (sans-sérif)").tag("Marianne")
        }

        Picker("Police de titrage", selection: Binding(
          get: { model.state.style.sans_font },
          set: {
            model.state.style.sans_font = $0
            model.commitChanges()
          }
        )) {
          Text("Marianne").tag("Marianne")
          Text("Spectral").tag("Spectral")
        }

        Stepper(value: Binding(
          get: { model.state.style.font_size_pt },
          set: {
            model.state.style.font_size_pt = $0
            model.commitChanges()
          }
        ), in: 8...12) {
          HStack {
            Text("Corps du texte")
            Spacer()
            Text("\(model.state.style.font_size_pt) pt")
              .font(.system(.caption, design: .monospaced))
              .foregroundStyle(.secondary)
          }
        }

        HStack {
          Text("Interligne")
          Spacer()
          Slider(
            value: Binding(
              get: { model.state.style.linespread },
              set: {
                model.state.style.linespread = $0
                model.commitChanges()
              }
            ),
            in: 1.0...1.8,
            step: 0.05
          )
          .frame(width: 140)
          Text(String(format: "%.2f", model.state.style.linespread))
            .font(.system(.caption, design: .monospaced))
            .foregroundStyle(.secondary)
            .frame(width: 44, alignment: .trailing)
        }

        if model.docType == .rapport || model.docType == .compteRendu {
          Toggle("Mise en page recto-verso (twoside)", isOn: Binding(
            get: { model.state.style.twoside },
            set: {
              model.state.style.twoside = $0
              model.commitChanges()
            }
          ))
        }
      }
    }
    .formStyle(.grouped)
  }

  private func hexBinding(_ keyPath: WritableKeyPath<StyleDTO, String>) -> Binding<String> {
    Binding(
      get: { model.state.style[keyPath: keyPath] },
      set: { newHex in
        model.state.style[keyPath: keyPath] = newHex
        model.state.style.preset = PresetChoice.personnalise.rawValue
        model.commitChanges()
      }
    )
  }
}

private struct StyleColorRow: View {
  let label: String
  @Binding var hex: String

  var body: some View {
    VStack(alignment: .leading, spacing: 8) {
      HStack {
        RoundedRectangle(cornerRadius: 5, style: .continuous)
          .fill(Color(hexString: hex))
          .frame(width: 18, height: 18)
          .overlay(
            RoundedRectangle(cornerRadius: 5, style: .continuous)
              .stroke(Color.primary.opacity(0.18), lineWidth: 1)
          )

        Text(label)
          .font(.body)

        Spacer()

        Text(hex.uppercased())
          .font(.system(.caption, design: .monospaced))
          .foregroundStyle(.secondary)

        ColorPicker("", selection: Binding(
          get: { Color(hexString: hex) },
          set: { picked in
            if let converted = picked.toHexString() {
              hex = converted
            }
          }
        ), supportsOpacity: false)
        .labelsHidden()
      }

      HStack(spacing: 6) {
        ForEach(ULBrand.swatches, id: \.hex) { sw in
          let active = hex.caseInsensitiveCompare(sw.hex) == .orderedSame
          Button {
            hex = sw.hex
          } label: {
            Circle()
              .fill(Color(hexString: sw.hex))
              .frame(width: 16, height: 16)
              .overlay(
                Circle()
                  .stroke(active ? ULBrand.indigo : Color.primary.opacity(0.18),
                          lineWidth: active ? 2 : 1)
              )
          }
          .buttonStyle(.plain)
          .help("\(sw.name) (\(sw.hex))")
        }
        Spacer()
      }
    }
    .padding(.vertical, 2)
  }
}
