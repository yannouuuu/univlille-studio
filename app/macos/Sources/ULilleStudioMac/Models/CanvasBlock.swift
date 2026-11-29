import Foundation

struct CanvasBlock: Identifiable, Equatable, Sendable {
  let id: UUID
  var xPercent: Double
  var yPercent: Double
  var widthPercent: Double
  var bgHex: String
  var fgHex: String
  var text: String

  init(
    id: UUID = UUID(),
    xPercent: Double = 0.52,
    yPercent: Double = 0.24,
    widthPercent: Double = 0.36,
    bgHex: String = "#FAF0E1",
    fgHex: String = "#000037",
    text: String = "Encadré mobile"
  ) {
    self.id = id
    self.xPercent = xPercent
    self.yPercent = yPercent
    self.widthPercent = widthPercent
    self.bgHex = bgHex
    self.fgHex = fgHex
    self.text = text
  }
}
