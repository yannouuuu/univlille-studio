struct ValidationDTO: Codable, Equatable, Sendable {
  var valid: Bool
  var errors: [ValidationErrorDTO]
}
