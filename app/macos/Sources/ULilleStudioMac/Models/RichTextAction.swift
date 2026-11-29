enum RichTextAction: String, CaseIterable, Identifiable, Sendable {
  case bold
  case italic
  case underline
  case highlight
  case accent
  case code
  case alignCenter
  case alignRight
  case bulletList
  case numberedList
  case subheading
  case quote

  var id: String { rawValue }

  var title: String {
    switch self {
    case .bold: "Gras"
    case .italic: "Italique"
    case .underline: "Souligner"
    case .highlight: "Surligner"
    case .accent: "Couleur d'accent"
    case .code: "Code"
    case .alignCenter: "Centrer"
    case .alignRight: "Aligner à droite"
    case .bulletList: "Liste à puces"
    case .numberedList: "Liste numérotée"
    case .subheading: "Sous-titre"
    case .quote: "Citation"
    }
  }

  var symbol: String {
    switch self {
    case .bold: "bold"
    case .italic: "italic"
    case .underline: "underline"
    case .highlight: "highlighter"
    case .accent: "paintbrush.pointed"
    case .code: "chevron.left.forwardslash.chevron.right"
    case .alignCenter: "text.aligncenter"
    case .alignRight: "text.alignright"
    case .bulletList: "list.bullet"
    case .numberedList: "list.number"
    case .subheading: "textformat.size"
    case .quote: "text.quote"
    }
  }

  var isInlineOnly: Bool {
    switch self {
    case .bold, .italic, .underline, .highlight, .accent, .code: true
    case .alignCenter, .alignRight, .bulletList, .numberedList, .subheading, .quote: false
    }
  }

  func apply(to text: String) -> String {
    let snippet: String = switch self {
    case .bold: "**texte en gras**"
    case .italic: "*italique*"
    case .underline: "__texte souligné__"
    case .highlight: "==élément surligné=="
    case .accent: "!!mise en avant!!"
    case .code: "`code`"
    case .alignCenter: "::center Texte centré"
    case .alignRight: "::right Texte aligné à droite"
    case .bulletList: "- Élément de liste"
    case .numberedList: "1. Étape clé"
    case .subheading: "### Sous-titre"
    case .quote: "> Citation ou remarque importante"
    }
    return Self.appendSnippet(snippet, to: text, inline: isInlineOnly)
  }

  static func insertColorSpan(hex: String, into text: String) -> String {
    appendSnippet("[color=\(hex.uppercased())]texte coloré[/color]", to: text, inline: true)
  }

  private static func appendSnippet(_ snippet: String, to text: String, inline: Bool) -> String {
    if text.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty {
      return snippet
    }
    if inline {
      let sep = text.hasSuffix(" ") || text.hasSuffix("\n") ? "" : " "
      return text + sep + snippet
    }
    let sep = text.hasSuffix("\n") ? "" : "\n"
    return text + sep + snippet
  }
}
