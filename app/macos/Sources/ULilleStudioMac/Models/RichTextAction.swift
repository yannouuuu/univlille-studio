enum RichTextAction: String, CaseIterable, Identifiable, Sendable {
  case bold
  case italic
  case highlight
  case accent
  case code
  case bulletList
  case numberedList
  case subheading
  case quote

  var id: String { rawValue }

  var title: String {
    switch self {
    case .bold: "Gras"
    case .italic: "Italique"
    case .highlight: "Surligner"
    case .accent: "Couleur d'accent"
    case .code: "Code"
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
    case .highlight: "highlighter"
    case .accent: "paintbrush.pointed"
    case .code: "chevron.left.forwardslash.chevron.right"
    case .bulletList: "list.bullet"
    case .numberedList: "list.number"
    case .subheading: "textformat.size"
    case .quote: "text.quote"
    }
  }

  var isInlineOnly: Bool {
    switch self {
    case .bold, .italic, .highlight, .accent, .code: true
    case .bulletList, .numberedList, .subheading, .quote: false
    }
  }

  func apply(to text: String) -> String {
    let snippet: String = switch self {
    case .bold: "**texte en gras**"
    case .italic: "*italique*"
    case .highlight: "==élément surligné=="
    case .accent: "!!mise en avant!!"
    case .code: "`code`"
    case .bulletList: "- Élément de liste"
    case .numberedList: "1. Étape clé"
    case .subheading: "### Sous-titre"
    case .quote: "> Citation ou remarque importante"
    }

    if text.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty {
      return snippet
    }
    if isInlineOnly {
      let sep = text.hasSuffix(" ") || text.hasSuffix("\n") ? "" : " "
      return text + sep + snippet
    }
    let sep = text.hasSuffix("\n") ? "" : "\n"
    return text + sep + snippet
  }
}
