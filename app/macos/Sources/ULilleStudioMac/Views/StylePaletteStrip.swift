import SwiftUI

struct StylePaletteStrip: View {
  let style: StyleDTO
  let docType: DocTypeChoice

  private var paletteColors: [(label: String, color: Color)] {
    var items: [(String, Color)] = [
      ("Fond", Color(hexString: style.fond)),
      ("Texte", Color(hexString: style.texte)),
      ("Structure", Color(hexString: style.structure)),
      ("Accent", Color(hexString: style.accent)),
      ("Surligneur", Color(hexString: style.surligneur)),
    ]
    if docType == .rapport {
      items.append(("Couverture", Color(hexString: style.cover_fond)))
    }
    return items
  }

  var body: some View {
    HStack(spacing: 12) {
      ZStack {
        RoundedRectangle(cornerRadius: 8)
          .fill(Color(hexString: style.fond))
          .stroke(Color.primary.opacity(0.16), lineWidth: 1)
          .frame(width: 44, height: 34)
        Text("Aa")
          .font(.headline.bold())
          .foregroundStyle(Color(hexString: style.structure))
      }
      .accessibilityHidden(true)

      VStack(alignment: .leading, spacing: 5) {
        HStack(spacing: 6) {
          ForEach(paletteColors, id: \.label) { item in
            Circle()
              .fill(item.color)
              .stroke(Color.primary.opacity(0.18), lineWidth: 1)
              .frame(width: 14, height: 14)
              .help(item.label)
          }
        }

        Text("\(style.sans_font) · \(style.main_font) · \(style.font_size_pt) pt")
          .font(.caption)
          .foregroundStyle(.secondary)
      }

      Spacer()
    }
    .padding(.vertical, 4)
    .accessibilityElement(children: .combine)
    .accessibilityLabel("Aperçu instantané : \(style.sans_font), \(style.main_font), \(style.font_size_pt) points")
  }
}
