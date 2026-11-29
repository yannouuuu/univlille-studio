import SwiftUI

struct DraggableCanvasBlockView: View {
  @Binding var block: CanvasBlock
  let canvasSize: CGSize
  let isSelected: Bool
  let onSelect: () -> Void
  let onDelete: () -> Void

  @State private var dragDelta: CGSize = .zero
  @State private var showColorPopover = false

  private var isDragging: Bool {
    dragDelta != .zero
  }

  private var blockWidth: Double {
    max(120, block.widthPercent * canvasSize.width)
  }

  private var topLeftX: Double {
    let raw = block.xPercent * canvasSize.width + dragDelta.width
    let maxX = max(8, canvasSize.width - blockWidth - 8)
    return min(max(8, raw), maxX)
  }

  private var topLeftY: Double {
    let raw = block.yPercent * canvasSize.height + dragDelta.height
    let maxY = max(8, canvasSize.height - 64)
    return min(max(8, raw), maxY)
  }

  var body: some View {
    let bg = Color(hexString: block.bgHex, fallback: ULBrand.beigeSerein)
    let fg = Color(hexString: block.fgHex, fallback: ULBrand.bleuHorizon)

    VStack(alignment: .leading, spacing: 4) {
      if isSelected || isDragging {
        HStack(spacing: 4) {
          Text("X \(Int((block.xPercent * 100).rounded()))% · Y \(Int((block.yPercent * 100).rounded()))%")
            .font(.caption.monospacedDigit())
            .foregroundStyle(.secondary)

          Spacer(minLength: 4)

          if isSelected {
            Button("Couleurs du bloc", systemImage: "paintpalette") {
              showColorPopover.toggle()
            }
            .labelStyle(.iconOnly)
            .buttonStyle(.borderless)
            .controlSize(.small)
            .popover(isPresented: $showColorPopover, arrowEdge: .top) {
              VStack(alignment: .leading, spacing: 10) {
                Text("Couleurs du bloc")
                  .font(.headline)
                StyleColorRow(label: "Arrière-plan", hex: $block.bgHex)
                StyleColorRow(label: "Texte", hex: $block.fgHex)
              }
              .padding(14)
              .frame(width: 280)
            }

            Button("Réduire la largeur", systemImage: "minus.rectangle") {
              block.widthPercent = max(0.18, block.widthPercent - 0.05)
            }
            .labelStyle(.iconOnly)
            .buttonStyle(.borderless)
            .controlSize(.small)

            Button("Élargir", systemImage: "plus.rectangle") {
              block.widthPercent = min(0.85, block.widthPercent + 0.05)
            }
            .labelStyle(.iconOnly)
            .buttonStyle(.borderless)
            .controlSize(.small)

            Button("Supprimer le bloc", systemImage: "trash", role: .destructive, action: onDelete)
              .labelStyle(.iconOnly)
              .buttonStyle(.borderless)
              .controlSize(.small)
          }
        }
        .padding(.horizontal, 6)
        .padding(.vertical, 3)
        .background(.regularMaterial, in: .capsule)
      }

      TextField("Texte du bloc…", text: $block.text, axis: .vertical)
        .lineLimit(2...6)
        .font(.callout)
        .foregroundStyle(fg)
        .textFieldStyle(.plain)
        .padding(10)
        .frame(width: blockWidth, alignment: .leading)
        .background(
          RoundedRectangle(cornerRadius: 8)
            .fill(bg)
            .stroke(isSelected ? ULBrand.indigo : Color.primary.opacity(0.18), lineWidth: isSelected ? 2 : 1)
        )
        .shadow(color: .black.opacity(0.12), radius: 6, y: 2)
    }
    .position(
      x: topLeftX + blockWidth / 2.0,
      y: topLeftY + 34
    )
    .onTapGesture {
      onSelect()
    }
    .gesture(
      DragGesture(minimumDistance: 2)
        .onChanged { value in
          onSelect()
          dragDelta = value.translation
        }
        .onEnded { value in
          let newX = (block.xPercent * canvasSize.width + value.translation.width) / max(1, canvasSize.width)
          let newY = (block.yPercent * canvasSize.height + value.translation.height) / max(1, canvasSize.height)
          block.xPercent = min(max(0.02, newX), 0.88)
          block.yPercent = min(max(0.02, newY), 0.88)
          dragDelta = .zero
        }
    )
    .accessibilityElement(children: .contain)
    .accessibilityLabel("Bloc mobile : \(block.text)")
  }
}
