enum LogoChoice: Int, CaseIterable, Identifiable, Sendable {
  case noir = 0
  case bleuHorizon = 1
  case indigo = 2
  case rougeAction = 3
  case beigeSerein = 4

  var id: Int { rawValue }

  var label: String {
    switch self {
    case .noir: "Noir"
    case .bleuHorizon: "Bleu Horizon"
    case .indigo: "Indigo Inclusif"
    case .rougeAction: "Rouge Action"
    case .beigeSerein: "Beige Serein"
    }
  }
}
