struct ULColorSwatch: Identifiable, Equatable, Sendable {
  let name: String
  let hex: String

  var id: String { hex }
}
