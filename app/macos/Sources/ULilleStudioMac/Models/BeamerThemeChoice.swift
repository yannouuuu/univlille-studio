enum BeamerThemeChoice: String, CaseIterable, Identifiable, Sendable {
  case projet = "projet"
  case instClair = "institutionnelClair"
  case instFonce = "institutionnelFonce"

  var id: String { rawValue }

  var label: String {
    switch self {
    case .projet: "Projet"
    case .instClair: "Inst. clair"
    case .instFonce: "Inst. foncé"
    }
  }
}
