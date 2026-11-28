import Foundation

struct SectionItemDTO: Codable, Identifiable, Equatable, Sendable {
  let id = UUID()
  var title: String
  var body: String

  enum CodingKeys: String, CodingKey {
    case title, body
  }

  init(title: String = "", body: String = "") {
    self.title = title
    self.body = body
  }
}
