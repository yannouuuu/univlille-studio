enum StudioStep: Int, CaseIterable, Identifiable, Codable, Sendable {
  case document = 0
  case style = 1
  case content = 2
  case export = 3

  var id: Int { rawValue }

  var title: String {
    switch self {
    case .document: "Document"
    case .style: "Style"
    case .content: "Contenu"
    case .export: "Export"
    }
  }

  var symbol: String {
    switch self {
    case .document: "doc.richtext"
    case .style: "paintpalette"
    case .content: "text.alignleft"
    case .export: "square.and.arrow.up"
    }
  }
}
