import Foundation

enum CanvasBlockCodec {
  static func decode(_ body: String) -> (prose: String, blocks: [CanvasBlock]) {
    let lines = body.replacingOccurrences(of: "\r", with: "").components(separatedBy: "\n")
    var proseLines: [String] = []
    var blocks: [CanvasBlock] = []

    for line in lines {
      let trimmed = line.trimmingCharacters(in: .whitespaces)
      if let block = parseLine(trimmed) {
        blocks.append(block)
      } else {
        proseLines.append(line)
      }
    }

    while let last = proseLines.last, last.trimmingCharacters(in: .whitespaces).isEmpty {
      proseLines.removeLast()
    }

    return (proseLines.joined(separator: "\n"), blocks)
  }

  static func encode(prose: String, blocks: [CanvasBlock]) -> String {
    let cleanProse = prose
      .replacingOccurrences(of: "\r", with: "")
      .trimmingCharacters(in: .newlines)

    guard !blocks.isEmpty else {
      return cleanProse
    }

    var lines: [String] = []
    if !cleanProse.isEmpty {
      lines.append(cleanProse)
    }
    for block in blocks {
      lines.append(encodeBlock(block))
    }
    return lines.joined(separator: "\n")
  }

  static func parseLine(_ line: String) -> CanvasBlock? {
    guard line.hasPrefix("@@block("),
          let parenClose = line.firstIndex(of: ")") else {
      return nil
    }
    let optsStart = line.index(line.startIndex, offsetBy: "@@block(".count)
    guard optsStart <= parenClose else { return nil }

    let optSlice = String(line[optsStart..<parenClose])
    var x = 0.52
    var y = 0.24
    var w = 0.36
    var bg = "#FAF0E1"
    var fg = "#000037"

    for item in optSlice.split(separator: ",") {
      let kv = item.split(separator: "=", maxSplits: 1)
      guard kv.count == 2 else { continue }
      let key = kv[0].trimmingCharacters(in: .whitespaces)
      let val = kv[1].trimmingCharacters(in: .whitespaces)
      switch key {
      case "x":
        if let d = Double(val) { x = clamp(d, min: 0.02, max: 0.92) }
      case "y":
        if let d = Double(val) { y = clamp(d, min: 0.02, max: 0.92) }
      case "w":
        if let d = Double(val) { w = clamp(d, min: 0.15, max: 0.90) }
      case "bg":
        if let h = normalizedHex(val) { bg = h }
      case "fg":
        if let h = normalizedHex(val) { fg = h }
      default:
        break
      }
    }

    var bodyText = String(line[line.index(after: parenClose)...]).trimmingCharacters(in: .whitespaces)
    if bodyText.hasSuffix("@@") {
      bodyText = String(bodyText.dropLast(2)).trimmingCharacters(in: .whitespaces)
    }

    return CanvasBlock(
      xPercent: x,
      yPercent: y,
      widthPercent: w,
      bgHex: bg,
      fgHex: fg,
      text: bodyText
    )
  }

  private static func encodeBlock(_ block: CanvasBlock) -> String {
    let x = formatHundredths(clamp(block.xPercent, min: 0.02, max: 0.92))
    let y = formatHundredths(clamp(block.yPercent, min: 0.02, max: 0.92))
    let w = formatHundredths(clamp(block.widthPercent, min: 0.15, max: 0.90))
    let bg = normalizedHex(block.bgHex) ?? "#FAF0E1"
    let fg = normalizedHex(block.fgHex) ?? "#000037"
    let cleanText = block.text
      .replacingOccurrences(of: "\r", with: " ")
      .replacingOccurrences(of: "\n", with: " ")
      .replacingOccurrences(of: "@@", with: "")
      .trimmingCharacters(in: .whitespaces)
    return "@@block(x=\(x),y=\(y),w=\(w),bg=\(bg),fg=\(fg)) \(cleanText)@@"
  }

  private static func clamp(_ v: Double, min lo: Double, max hi: Double) -> Double {
    Swift.min(Swift.max(v, lo), hi)
  }

  private static func formatHundredths(_ value: Double) -> String {
    let scaled = Int((clamp(value, min: 0, max: 9.99) * 100.0).rounded())
    let whole = scaled / 100
    let frac = scaled % 100
    let fracStr = frac < 10 ? "0\(frac)" : "\(frac)"
    return "\(whole).\(fracStr)"
  }

  private static func normalizedHex(_ raw: String) -> String? {
    let clean = raw.trimmingCharacters(in: CharacterSet.alphanumerics.inverted).uppercased()
    guard clean.count == 6, clean.allSatisfy(\.isHexDigit) else { return nil }
    return "#\(clean)"
  }
}
