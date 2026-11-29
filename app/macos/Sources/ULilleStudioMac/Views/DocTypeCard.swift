import SwiftUI

struct DocTypeCard: View {
  let choice: DocTypeChoice
  let selected: Bool
  let onSelect: () -> Void
  let onContinue: () -> Void

  var body: some View {
    Button(action: onSelect) {
      VStack(alignment: .leading, spacing: 14) {
        DocTypeThumbnailView(docType: choice)
          .frame(height: 128)
          .frame(maxWidth: .infinity)
          .clipShape(.rect(cornerRadius: 8))
          .accessibilityHidden(true)

        VStack(alignment: .leading, spacing: 6) {
          HStack(spacing: 8) {
            Image(systemName: choice.symbol)
              .font(.headline)
              .foregroundStyle(selected ? ULBrand.indigo : .secondary)
              .accessibilityHidden(true)

            Text(choice.title)
              .font(.headline)
              .foregroundStyle(.primary)

            Text(choice.formatBadge)
              .font(.caption.monospaced().bold())
              .padding(.horizontal, 7)
              .padding(.vertical, 2)
              .background(.quaternary, in: .capsule)
              .foregroundStyle(.secondary)

            Spacer()

            if selected {
              Image(systemName: "checkmark.circle.fill")
                .font(.title3)
                .foregroundStyle(ULBrand.indigo)
                .accessibilityHidden(true)
            }
          }

          Text(choice.subtitle)
            .font(.callout)
            .foregroundStyle(.secondary)
            .multilineTextAlignment(.leading)
            .fixedSize(horizontal: false, vertical: true)
        }
      }
      .padding(16)
      .background(
        RoundedRectangle(cornerRadius: 14)
          .fill(.quaternary.opacity(selected ? 0.55 : 0.25))
          .stroke(selected ? ULBrand.indigo : Color.primary.opacity(0.10), lineWidth: selected ? 2 : 1)
      )
      .contentShape(.rect)
    }
    .buttonStyle(.plain)
    .simultaneousGesture(
      TapGesture(count: 2).onEnded {
        onContinue()
      }
    )
    .accessibilityLabel("\(choice.title), format \(choice.formatBadge). \(choice.subtitle)")
    .accessibilityAddTraits(selected ? .isSelected : [])
  }
}
