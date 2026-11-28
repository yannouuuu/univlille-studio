enum PresetChoice: String, CaseIterable, Identifiable, Sendable {
  case institutionnel = "institutionnel"
  case sobre = "sobre"
  case contraste = "contraste"
  case personnalise = "personnalise"

  var id: String { rawValue }

  var cIndex: Int32 {
    switch self {
    case .institutionnel: 0
    case .sobre: 1
    case .contraste: 2
    case .personnalise: 3
    }
  }

  var label: String {
    switch self {
    case .institutionnel: "Institutionnel"
    case .sobre: "Sobre"
    case .contraste: "Contrasté"
    case .personnalise: "Personnalisé"
    }
  }
}
