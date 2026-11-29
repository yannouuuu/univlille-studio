import SwiftUI

struct StepNavigationBar: View {
  let model: ProjectModel

  var body: some View {
    HStack(spacing: 4) {
      ForEach(StudioStep.allCases) { step in
        let isCurrent = model.step == step
        let isCompleted = step.rawValue < model.step.rawValue

        Button {
          model.goToStep(step)
        } label: {
          HStack(spacing: 5) {
            if isCompleted {
              Image(systemName: "checkmark.circle.fill")
                .font(.caption.weight(.semibold))
                .foregroundStyle(ULBrand.indigo)
                .accessibilityHidden(true)
            } else {
              Text("\(step.stepNumber)")
                .font(.caption.monospacedDigit().bold())
                .frame(width: 18, height: 18)
                .background(
                  Circle()
                    .fill(isCurrent ? ULBrand.indigo : Color.primary.opacity(0.12))
                )
                .foregroundStyle(isCurrent ? Color.white : Color.secondary)
                .accessibilityHidden(true)
            }

            Text(step.title)
              .font(.callout.weight(isCurrent ? .semibold : .regular))
              .foregroundStyle(isCurrent ? .primary : .secondary)
          }
          .padding(.horizontal, 10)
          .padding(.vertical, 5)
          .background(
            Capsule()
              .fill(isCurrent ? ULBrand.indigo.opacity(0.14) : Color.clear)
          )
          .contentShape(.capsule)
        }
        .buttonStyle(.plain)
        .accessibilityLabel("Étape \(step.stepNumber) : \(step.title)")
        .accessibilityAddTraits(isCurrent ? .isSelected : [])
      }
    }
  }
}
