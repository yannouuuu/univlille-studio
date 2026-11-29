import SwiftUI

struct WordPageCanvasView<Header: View, Footer: View>: View {
  @Bindable var model: ProjectModel
  let itemID: UUID
  let aspectRatio: Double
  let inlineOnly: Bool
  @Binding var bodyText: String
  @ViewBuilder let header: () -> Header
  @ViewBuilder let footer: () -> Footer

  @State private var prose: String = ""
  @State private var blocks: [CanvasBlock] = []
  @State private var selectedBlockID: UUID?

  var body: some View {
    let st = model.state.style
    let fond = Color(hexString: st.fond, fallback: .white)
    let texte = Color(hexString: st.texte, fallback: .primary)
    let bodyFont: Font = st.main_font == "Spectral" ? .body : .callout

    VStack(spacing: 0) {
      WordRibbonToolbar(
        model: model,
        text: $prose,
        inlineOnly: inlineOnly,
        onAddBlock: addBlock
      )

      Divider()

      ScrollView(.vertical) {
        pageSheet(fond: fond, texte: texte, bodyFont: bodyFont)
          .padding(24)
          .frame(maxWidth: .infinity)
      }
      .background(Color(nsColor: .underPageBackgroundColor))
    }
    .onAppear(perform: syncFromBody)
    .onChange(of: itemID) { _, _ in
      selectedBlockID = nil
      syncFromBody()
    }
    .onChange(of: bodyText) { _, newValue in
      let currentEncoded = CanvasBlockCodec.encode(prose: prose, blocks: blocks)
      if currentEncoded != newValue {
        syncFromBody()
      }
    }
    .onChange(of: prose) { _, _ in syncToBody() }
    .onChange(of: blocks) { _, _ in syncToBody() }
    .onChange(of: model.state.style) { _, _ in
      model.handleStyleChange()
    }
  }

  private func pageSheet(fond: Color, texte: Color, bodyFont: Font) -> some View {
    VStack(alignment: .leading, spacing: 12) {
      header()

      TextField(
        inlineOnly ? "Rédigez vos points clés…" : "Rédigez votre contenu sur la page…",
        text: $prose,
        axis: .vertical
      )
      .lineLimit(inlineOnly ? 6...16 : 12...40)
      .font(bodyFont)
      .foregroundStyle(texte)
      .textFieldStyle(.plain)
      .padding(8)
      .background(Color.primary.opacity(0.03), in: .rect(cornerRadius: 6))

      footer()

      Spacer(minLength: 0)
    }
    .padding(aspectRatio > 1.2 ? 24 : 28)
    .frame(maxWidth: .infinity, maxHeight: .infinity, alignment: .topLeading)
    .aspectRatio(aspectRatio, contentMode: .fit)
    .background(fond)
    .overlay {
      GeometryReader { geo in
        ZStack(alignment: .topLeading) {
          Color.clear
            .contentShape(.rect)
            .onTapGesture {
              selectedBlockID = nil
            }

          ForEach($blocks) { $block in
            DraggableCanvasBlockView(
              block: $block,
              canvasSize: geo.size,
              isSelected: selectedBlockID == block.id,
              onSelect: { selectedBlockID = block.id },
              onDelete: {
                let targetID = block.id
                blocks.removeAll { $0.id == targetID }
                if selectedBlockID == targetID {
                  selectedBlockID = nil
                }
              }
            )
          }
        }
      }
    }
    .clipShape(.rect(cornerRadius: 6))
    .shadow(color: .black.opacity(0.16), radius: 14, y: 6)
    .frame(maxWidth: aspectRatio > 1.2 ? 640 : 540)
  }

  private func syncFromBody() {
    let decoded = CanvasBlockCodec.decode(bodyText)
    prose = decoded.prose
    blocks = decoded.blocks
  }

  private func syncToBody() {
    let encoded = CanvasBlockCodec.encode(prose: prose, blocks: blocks)
    if encoded != bodyText {
      bodyText = encoded
    }
  }

  private func addBlock() {
    let offset = Double(blocks.count % 4) * 0.06
    let newBlock = CanvasBlock(
      xPercent: min(0.48 + offset, 0.72),
      yPercent: min(0.22 + offset, 0.72),
      widthPercent: 0.36,
      bgHex: model.state.style.cover_bloc,
      fgHex: model.state.style.liens,
      text: "Note déplaçable"
    )
    blocks.append(newBlock)
    selectedBlockID = newBlock.id
  }
}
