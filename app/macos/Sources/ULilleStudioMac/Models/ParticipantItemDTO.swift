import Foundation

struct ParticipantItemDTO: Codable, Identifiable, Equatable, Sendable {
  let id = UUID()
  var name: String
  var role: String
  var present: Bool

  enum CodingKeys: String, CodingKey {
    case name, role, present
  }

  init(name: String = "", role: String = "", present: Bool = true) {
    self.name = name
    self.role = role
    self.present = present
  }
}
