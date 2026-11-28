enum CompileState: Equatable, Sendable {
  case idle
  case compiling
  case ready(compiler: String, pageCount: Int)
  case error(summary: String)
  case unavailable

  var shortLabel: String {
    switch self {
    case let .ready(compiler, _): compiler
    case .compiling: "Compilation…"
    case .error: "Erreur"
    case .unavailable: "Absent"
    case .idle: "Prêt"
    }
  }
}
