enum DocTypeChoice: String, CaseIterable, Identifiable, Sendable {
  case rapport = "rapport"
  case lettre = "lettre"
  case compteRendu = "compte-rendu"
  case presentation = "presentation"

  var id: String { rawValue }

  var cIndex: Int32 {
    switch self {
    case .rapport: 0
    case .lettre: 1
    case .compteRendu: 2
    case .presentation: 3
    }
  }

  var title: String {
    switch self {
    case .rapport: "Rapport"
    case .lettre: "Lettre"
    case .compteRendu: "Compte-rendu"
    case .presentation: "Présentation"
    }
  }

  var subtitle: String {
    switch self {
    case .rapport: "Page de couverture, sommaire et chapitres"
    case .lettre: "Courrier officiel sur grille institutionnelle"
    case .compteRendu: "Réunion, liste de présence et ordre du jour"
    case .presentation: "Diaporama Beamer 16:9 aux couleurs ULille"
    }
  }

  var symbol: String {
    switch self {
    case .rapport: "book.closed"
    case .lettre: "envelope"
    case .compteRendu: "checklist"
    case .presentation: "play.rectangle"
    }
  }

  var formatBadge: String {
    self == .presentation ? "16:9" : "A4"
  }
}
