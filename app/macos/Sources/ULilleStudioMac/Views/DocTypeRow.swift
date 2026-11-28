import SwiftUI

struct DocTypeRow: View {
  let choice: DocTypeChoice
  let selected: Bool
  let action: () -> Void

  var body: some View {
    Button(action: action) {
      HStack(spacing: 12) {
        Image(systemName: choice.symbol)
          .font(.body.weight(.medium))
          .foregroundStyle(selected ? ULBrand.indigo : .secondary)
          .frame(width: 24)
          .accessibilityHidden(true)

        VStack(alignment: .leading, spacing: 2) {
          Text(choice.title)
            .font(.body.weight(selected ? .semibold : .regular))
            .foregroundStyle(.primary)
          Text(choice.subtitle)
            .font(.caption)
            .foregroundStyle(.secondary)
        }

        Spacer()

        if selected {
          Image(systemName: "checkmark.circle.fill")
            .font(.body)
            .foregroundStyle(ULBrand.indigo)
            .accessibilityHidden(true)
        }
      }
      .padding(.horizontal, 8)
      .padding(.vertical, 6)
      .background(
        RoundedRectangle(cornerRadius: 8, style: .continuous)
          .fill(selected ? ULBrand.indigo.opacity(0.10) : Color.clear)
      )
      .contentShape(.rect)
    }
    .buttonStyle(.plain)
    .accessibilityAddTraits(selected ? .isSelected : [])
  }
}
