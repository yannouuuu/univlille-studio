import Foundation

struct SlideItemDTO: Codable, Identifiable, Equatable, Sendable {
  let id = UUID()
  var section: String
  var title: String
  var subtitle: String
  var body: String
  var alert_text: String
  var block_title: String
  var block_body: String

  enum CodingKeys: String, CodingKey {
    case section, title, subtitle, body, alert_text, block_title, block_body
  }

  init(
    section: String = "",
    title: String = "",
    subtitle: String = "",
    body: String = "",
    alert_text: String = "",
    block_title: String = "",
    block_body: String = ""
  ) {
    self.section = section
    self.title = title
    self.subtitle = subtitle
    self.body = body
    self.alert_text = alert_text
    self.block_title = block_title
    self.block_body = block_body
  }
}
