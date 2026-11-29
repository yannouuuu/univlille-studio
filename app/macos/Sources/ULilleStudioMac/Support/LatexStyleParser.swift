import Foundation

enum LatexStyleParser {
  @discardableResult
  static func apply(from tex: String, into style: inout StyleDTO) -> Bool {
    let original = style
    let initialPalette = style.colorPalette

    if let configBody = extractOptions(in: tex, packageName: "ulille-config") {
      let opts = parseKeyValues(configBody)
      if let v = normalizedHex(opts["fond"]) { style.fond = v }
      if let v = normalizedHex(opts["texte"]) { style.texte = v }
      if let v = normalizedHex(opts["structure"]) { style.structure = v }
      if let v = normalizedHex(opts["accent"]) { style.accent = v }
      if let v = normalizedHex(opts["surligneur"]) { style.surligneur = v }
      if let v = normalizedHex(opts["liens"]) { style.liens = v }
      if let v = normalizedHex(opts["coverfond"]) { style.cover_fond = v }
      if let v = normalizedHex(opts["coverbloc"]) { style.cover_bloc = v }
      if let v = normalizedHex(opts["covertexte"]) { style.cover_texte = v }

      if let rawH = opts["logoheight"],
         let val = Double(rawH.replacingOccurrences(of: "cm", with: "").trimmingCharacters(in: .whitespaces)) {
        style.logo_height_cm = min(max(val, 0.8), 3.5)
      }
      if let rawL = opts["linespread"], let val = Double(rawL) {
        style.linespread = min(max(val, 1.0), 1.8)
      }
      if let f = opts["mainfont"], f == "Spectral" || f == "Marianne" {
        style.main_font = f
      }
      if let f = opts["sansfont"], f == "Marianne" || f == "Spectral" {
        style.sans_font = f
      }
      if let logo = opts["logo"], let variant = parseLogoVariant(logo) {
        style.logo_variant = variant
      }
      if let clogo = opts["coverlogo"], let variant = parseLogoVariant(clogo) {
        style.cover_logo_variant = variant
      }
    }

    if let docOpts = extractDocumentClassOptions(in: tex) {
      for token in docOpts.split(separator: ",").map({ $0.trimmingCharacters(in: .whitespacesAndNewlines) }) {
        if token == "twoside" {
          style.twoside = true
        } else if token == "oneside" {
          style.twoside = false
        } else if token.hasPrefix("fontsize="), token.hasSuffix("pt") {
          let numStr = token.dropFirst("fontsize=".count).dropLast(2)
          if let pt = Int(numStr) {
            style.font_size_pt = min(max(pt, 8), 12)
          }
        }
      }
    }

    if let beamerOpt = extractOptions(in: tex, packageName: "ulille-beamer") {
      let clean = beamerOpt.trimmingCharacters(in: .whitespacesAndNewlines)
      if let theme = BeamerThemeChoice(rawValue: clean) {
        style.beamer_theme = theme.rawValue
      }
    }

    if style.colorPalette != initialPalette {
      style.preset = PresetChoice.personnalise.rawValue
    }

    return style != original
  }

  static func hasProtectedToc(in tex: String, docType: DocTypeChoice) -> Bool {
    switch docType {
    case .rapport, .compteRendu:
      tex.contains("\\tableofcontents")
    case .presentation:
      tex.contains("\\section{")
    case .lettre:
      true
    }
  }

  static func restoreProtectedToc(in tex: String, docType: DocTypeChoice) -> String {
    switch docType {
    case .rapport:
      guard !tex.contains("\\tableofcontents") else { return tex }
      if let range = tex.range(of: "\\pagecolor{ULilleFond}") {
        var copy = tex
        copy.insert(contentsOf: "\n\n\\tableofcontents", at: range.upperBound)
        return copy
      }
      if let range = tex.range(of: "\\maketitle") {
        var copy = tex
        copy.insert(contentsOf: "\n\n\\tableofcontents", at: range.upperBound)
        return copy
      }
      return tex

    case .compteRendu:
      guard !tex.contains("\\tableofcontents") else { return tex }
      if let range = tex.range(of: "\\section{") {
        var copy = tex
        copy.insert(contentsOf: "\\tableofcontents\n\n", at: range.lowerBound)
        return copy
      }
      return tex

    case .presentation:
      guard !tex.contains("\\section{") else { return tex }
      return tex.replacingOccurrences(of: "\\section*{", with: "\\section{")

    case .lettre:
      return tex
    }
  }

  private static func extractOptions(in tex: String, packageName: String) -> String? {
    let pattern = "\\\\usepackage\\s*\\[([^\\]]*)\\]\\s*\\{\(NSRegularExpression.escapedPattern(for: packageName))\\}"
    guard let regex = try? NSRegularExpression(pattern: pattern, options: [.dotMatchesLineSeparators]) else {
      return nil
    }
    let range = NSRange(tex.startIndex..., in: tex)
    guard let match = regex.firstMatch(in: tex, range: range),
          let optRange = Range(match.range(at: 1), in: tex) else {
      return nil
    }
    return String(tex[optRange])
  }

  private static func extractDocumentClassOptions(in tex: String) -> String? {
    let pattern = "\\\\documentclass\\s*\\[([^\\]]*)\\]"
    guard let regex = try? NSRegularExpression(pattern: pattern, options: [.dotMatchesLineSeparators]) else {
      return nil
    }
    let range = NSRange(tex.startIndex..., in: tex)
    guard let match = regex.firstMatch(in: tex, range: range),
          let optRange = Range(match.range(at: 1), in: tex) else {
      return nil
    }
    return String(tex[optRange])
  }

  private static func parseKeyValues(_ raw: String) -> [String: String] {
    var result: [String: String] = [:]
    for pair in raw.split(separator: ",") {
      let parts = pair.split(separator: "=", maxSplits: 1)
      guard parts.count == 2 else { continue }
      let key = parts[0].trimmingCharacters(in: .whitespacesAndNewlines)
      let val = parts[1].trimmingCharacters(in: .whitespacesAndNewlines)
      if !key.isEmpty {
        result[key] = val
      }
    }
    return result
  }

  private static func normalizedHex(_ raw: String?) -> String? {
    guard let raw else { return nil }
    let clean = raw.trimmingCharacters(in: CharacterSet.alphanumerics.inverted).uppercased()
    guard clean.count == 6, clean.allSatisfy({ $0.isHexDigit }) else { return nil }
    return "#\(clean)"
  }

  private static func parseLogoVariant(_ filename: String) -> Int? {
    let lower = filename.lowercased()
    if lower.contains("bleuhorizon") { return LogoChoice.bleuHorizon.rawValue }
    if lower.contains("indigo") { return LogoChoice.indigo.rawValue }
    if lower.contains("rougeaction") { return LogoChoice.rougeAction.rawValue }
    if lower.contains("beigeserein") { return LogoChoice.beigeSerein.rawValue }
    if lower.contains("noir") { return LogoChoice.noir.rawValue }
    return nil
  }
}
