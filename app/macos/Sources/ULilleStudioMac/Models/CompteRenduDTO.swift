struct CompteRenduDTO: Codable, Equatable, Sendable {
  var title: String = ""
  var date: String = ""
  var location: String = ""
  var toc: Bool = true
  var participants: [ParticipantItemDTO] = []
  var sections: [SectionItemDTO] = []
}
