import SwiftUI

enum ULBrand {
  static let indigo = Color(red: 0x58 / 255.0, green: 0x62 / 255.0, blue: 0xED / 255.0)
  static let bleuHorizon = Color(red: 0x00 / 255.0, green: 0x00 / 255.0, blue: 0x37 / 255.0)
  static let rougeAction = Color(red: 0xFC / 255.0, green: 0x53 / 255.0, blue: 0x5C / 255.0)
  static let beigeSerein = Color(red: 0xFA / 255.0, green: 0xF0 / 255.0, blue: 0xE1 / 255.0)
  static let jauneSurligneur = Color(red: 0xFF / 255.0, green: 0xD2 / 255.0, blue: 0x4B / 255.0)
  static let grisNeutre = Color(red: 0x63 / 255.0, green: 0x65 / 255.0, blue: 0x6A / 255.0)

  static let swatches: [ULColorSwatch] = [
    ULColorSwatch(name: "Bleu Horizon", hex: "#000037"),
    ULColorSwatch(name: "Indigo Inclusif", hex: "#5862ED"),
    ULColorSwatch(name: "Rouge Action", hex: "#FC535C"),
    ULColorSwatch(name: "Beige Serein", hex: "#FAF0E1"),
    ULColorSwatch(name: "Blanc", hex: "#FFFFFF"),
    ULColorSwatch(name: "Noir", hex: "#000000"),
    ULColorSwatch(name: "Surligneur", hex: "#FFD24B"),
    ULColorSwatch(name: "Gris neutre", hex: "#63656A"),
  ]
}
