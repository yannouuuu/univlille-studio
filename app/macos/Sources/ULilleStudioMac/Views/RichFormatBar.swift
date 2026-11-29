import SwiftUI

struct RichFormatBar: View {
  @Binding var text: String
  var inlineOnly: Bool = false

  private var actions: [RichTextAction] {
    inlineOnly ? RichTextAction.allCases.filter(\.isInlineOnly) : RichTextAction.allCases
  }

  var body: some View {
    ScrollView(.horizontal, showsIndicators: false) {
      HStack(spacing: 4) {
        ForEach(actions) { action in
          Button(action.title, systemImage: action.symbol) {
            text = action.apply(to: text)
          }
          .labelStyle(.iconOnly)
          .buttonStyle(.bordered)
          .controlSize(.small)
          .help(action.title)
        }
      }
      .padding(.vertical, 2)
    }
  }
}
