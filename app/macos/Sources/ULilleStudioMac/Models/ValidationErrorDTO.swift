import Foundation

struct ValidationErrorDTO: Codable, Identifiable, Equatable, Sendable {
  let id = UUID()
  var field: String
  var message: String

  enum CodingKeys: String, CodingKey {
    case field, message
  }

  init(field: String, message: String) {
    self.field = field
    self.message = message
  }
}
