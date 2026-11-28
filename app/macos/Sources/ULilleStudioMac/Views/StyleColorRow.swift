import SwiftUI

struct StyleColorRow: View {
  let label: String
  @Binding var hex: String

  @Environment(\.self) private var environment
  @Environment(\.accessibilityDifferentiateWithoutColor) private var differentiateWithoutColor
  @State private var pickedColor: Color = .primary

  var body: some View {
    VStack(alignment: .leading, spacing: 8) {
      HStack {
        RoundedRectangle(cornerRadius: 5, style: .continuous)
          .fill(Color(hexString: hex))
          .stroke(.primary.opacity(0.18), lineWidth: 1)
          .frame(width: 18, height: 18)
          .accessibilityHidden(true)

        Text(label)
          .font(.body)

        Spacer()

        Text(hex.uppercased())
          .font(.caption.monospaced())
          .foregroundStyle(.secondary)

        ColorPicker("Couleur pour \(label)", selection: $pickedColor, supportsOpacity: false)
          .labelsHidden()
      }

      HStack(spacing: 6) {
        ForEach(ULBrand.swatches) { swatch in
          let active = hex.caseInsensitiveCompare(swatch.hex) == .orderedSame
          Button {
            hex = swatch.hex
          } label: {
            Circle()
              .fill(Color(hexString: swatch.hex))
              .stroke(active ? ULBrand.indigo : .primary.opacity(0.18), lineWidth: active ? 2 : 1)
              .frame(width: 16, height: 16)
              .overlay {
                if active, differentiateWithoutColor {
                  Circle()
                    .strokeBorder(.background, lineWidth: 2)
                    .padding(2)
                }
              }
          }
          .buttonStyle(.plain)
          .help("\(swatch.name) (\(swatch.hex))")
          .accessibilityLabel("\(swatch.name) pour \(label)")
          .accessibilityAddTraits(active ? .isSelected : [])
        }
        Spacer()
      }
    }
    .padding(.vertical, 2)
    .onAppear {
      pickedColor = Color(hexString: hex)
    }
    .onChange(of: hex) { _, next in
      let nextColor = Color(hexString: next)
      if nextColor.hexString(in: environment).caseInsensitiveCompare(
        pickedColor.hexString(in: environment)
      ) != .orderedSame {
        pickedColor = nextColor
      }
    }
    .onChange(of: pickedColor) { _, next in
      let nextHex = next.hexString(in: environment)
      if nextHex.caseInsensitiveCompare(hex) != .orderedSame {
        hex = nextHex
      }
    }
  }
}
