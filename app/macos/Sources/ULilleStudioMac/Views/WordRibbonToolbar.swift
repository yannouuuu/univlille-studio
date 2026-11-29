import SwiftUI

struct WordRibbonToolbar: View {
  @Bindable var model: ProjectModel
  @Binding var text: String
  let inlineOnly: Bool
  let onAddBlock: () -> Void

  @Environment(\.self) private var environment
  @State private var showTextColorPopover = false
  @State private var showCanvasColorsPopover = false
  @State private var customInlineColor: Color = ULBrand.indigo

  private var formatActions: [RichTextAction] {
    let base = inlineOnly ? RichTextAction.allCases.filter(\.isInlineOnly) : RichTextAction.allCases
    return base
  }

  var body: some View {
    ScrollView(.horizontal, showsIndicators: false) {
      HStack(spacing: 6) {
        ForEach(formatActions) { action in
          Button(action.title, systemImage: action.symbol) {
            text = action.apply(to: text)
          }
          .labelStyle(.iconOnly)
          .buttonStyle(.bordered)
          .controlSize(.small)
          .help(action.title)
        }

        Divider()
          .frame(height: 18)

        Button("Couleur du texte", systemImage: "textformat.alt") {
          showTextColorPopover.toggle()
        }
        .buttonStyle(.bordered)
        .controlSize(.small)
        .help("Insérer du texte coloré dans le document LaTeX")
        .popover(isPresented: $showTextColorPopover, arrowEdge: .bottom) {
          VStack(alignment: .leading, spacing: 10) {
            Text("Couleur du texte")
              .font(.headline)

            HStack(spacing: 8) {
              ForEach(ULBrand.swatches) { swatch in
                Button {
                  text = RichTextAction.insertColorSpan(hex: swatch.hex, into: text)
                  showTextColorPopover = false
                } label: {
                  Circle()
                    .fill(Color(hexString: swatch.hex))
                    .stroke(Color.primary.opacity(0.22), lineWidth: 1)
                    .frame(width: 20, height: 20)
                }
                .buttonStyle(.plain)
                .help("\(swatch.name) (\(swatch.hex))")
                .accessibilityLabel("Couleur \(swatch.name)")
              }
            }

            Divider()

            HStack {
              ColorPicker("Autre couleur", selection: $customInlineColor, supportsOpacity: false)
              Spacer()
              Button("Appliquer") {
                let hex = customInlineColor.hexString(in: environment)
                text = RichTextAction.insertColorSpan(hex: hex, into: text)
                showTextColorPopover = false
              }
              .buttonStyle(.borderedProminent)
              .tint(ULBrand.indigo)
              .controlSize(.small)
            }
          }
          .padding(14)
          .frame(width: 270)
        }

        Button("Couleurs du canevas", systemImage: "paintpalette") {
          showCanvasColorsPopover.toggle()
        }
        .buttonStyle(.bordered)
        .controlSize(.small)
        .help("Modifier les couleurs de la page (transcrites en LaTeX)")
        .popover(isPresented: $showCanvasColorsPopover, arrowEdge: .bottom) {
          VStack(alignment: .leading, spacing: 10) {
            Text("Couleurs du canevas")
              .font(.headline)

            StyleColorRow(label: "Fond de page", hex: $model.state.style.fond)
            StyleColorRow(label: "Titres & structure", hex: $model.state.style.structure)
            StyleColorRow(label: "Accent", hex: $model.state.style.accent)
          }
          .padding(14)
          .frame(width: 300)
        }

        Divider()
          .frame(height: 18)

        Button("Bloc mobile", systemImage: "plus.rectangle.on.rectangle", action: onAddBlock)
          .buttonStyle(.borderedProminent)
          .tint(ULBrand.indigo)
          .controlSize(.small)
          .help("Ajouter un encadré coloré déplaçable sur la page (transcrit en LaTeX)")
      }
      .padding(.horizontal, 12)
      .padding(.vertical, 8)
    }
    .background(.bar)
  }
}
