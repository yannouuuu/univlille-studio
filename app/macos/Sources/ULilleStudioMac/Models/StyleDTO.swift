struct StyleDTO: Codable, Equatable, Sendable {
  var preset: String = "institutionnel"
  var fond: String = "#FFFFFF"
  var texte: String = "#000000"
  var structure: String = "#5862ED"
  var accent: String = "#FC535C"
  var surligneur: String = "#FFD24B"
  var liens: String = "#000037"
  var cover_fond: String = "#000037"
  var cover_bloc: String = "#FAF0E1"
  var cover_texte: String = "#FFFFFF"
  var logo_variant: Int = 0
  var cover_logo_variant: Int = 0
  var logo_height_cm: Double = 1.6
  var main_font: String = "Spectral"
  var sans_font: String = "Marianne"
  var font_size_pt: Int = 11
  var linespread: Double = 1.25
  var twoside: Bool = false
  var beamer_theme: String = "projet"

  var colorPalette: StyleColorPalette {
    StyleColorPalette(
      fond: fond,
      texte: texte,
      structure: structure,
      accent: accent,
      surligneur: surligneur,
      liens: liens,
      cover_fond: cover_fond,
      cover_bloc: cover_bloc,
      cover_texte: cover_texte
    )
  }
}
