struct PresentationDTO: Codable, Equatable, Sendable {
  var toc_sections: Bool = true
  var slides: [SlideItemDTO] = []
}
