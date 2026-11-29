enum PNGExportMode: String, CaseIterable, Identifiable, Sendable {
  case singleLongPage
  case zipArchive

  var id: String { rawValue }

  var title: String {
    switch self {
    case .singleLongPage: "Page entière"
    case .zipArchive: "ZIP (page par page)"
    }
  }
}
