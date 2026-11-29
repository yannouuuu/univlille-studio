enum StudioStep: Int, CaseIterable, Identifiable, Codable, Sendable {
  case document = 0
  case style = 1
  case content = 2
  case export = 3

  var id: Int { rawValue }

  var stepNumber: Int { rawValue + 1 }

  var title: String {
    switch self {
    case .document: "Gabarit"
    case .style: "Style"
    case .content: "Contenu"
    case .export: "Export"
    }
  }

  var headline: String {
    switch self {
    case .document: "Choisir le modèle du document"
    case .style: "Personnaliser la charte visuelle"
    case .content: "Rédiger et structurer le contenu"
    case .export: "Exporter le projet ou le PDF"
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
