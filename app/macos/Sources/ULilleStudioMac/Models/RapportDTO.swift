struct RapportDTO: Codable, Equatable, Sendable {
  var subject: String = ""
  var toc: Bool = true
  var sections: [SectionItemDTO] = []
}
