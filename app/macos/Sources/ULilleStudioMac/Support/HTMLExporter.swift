import Foundation

enum HTMLExporter {
  static func renderHTML(state: StudioStateDTO) -> String {
    let st = state.style
    let docType = DocTypeChoice(rawValue: state.doc_type) ?? .rapport
    let isEnglish = state.language == "en"
    let langAttr = isEnglish ? "en" : "fr"
    let pageTitle = escapeHTML(effectiveTitle(state: state, docType: docType))
    let mainFontStack = st.main_font == "Spectral"
      ? "'Spectral', Georgia, 'Times New Roman', serif"
      : "'Marianne', -apple-system, BlinkMacSystemFont, 'Helvetica Neue', sans-serif"
    let sansFontStack = st.sans_font == "Marianne"
      ? "'Marianne', -apple-system, BlinkMacSystemFont, 'Helvetica Neue', sans-serif"
      : "'Spectral', Georgia, serif"

    var body = ""
    switch docType {
    case .rapport:
      body = renderRapport(state: state, isEnglish: isEnglish)
    case .lettre:
      body = renderLettre(state: state, isEnglish: isEnglish)
    case .compteRendu:
      body = renderCompteRendu(state: state, isEnglish: isEnglish)
    case .presentation:
      body = renderPresentation(state: state, isEnglish: isEnglish)
    }

    return """
    <!DOCTYPE html>
    <html lang="\(langAttr)">
    <head>
      <meta charset="utf-8">
      <meta name="viewport" content="width=device-width, initial-scale=1">
      <title>\(pageTitle)</title>
      <style>
        :root {
          --fond: \(st.fond);
          --texte: \(st.texte);
          --structure: \(st.structure);
          --accent: \(st.accent);
          --surligneur: \(st.surligneur);
          --liens: \(st.liens);
          --cover-fond: \(st.cover_fond);
          --cover-bloc: \(st.cover_bloc);
          --cover-texte: \(st.cover_texte);
        }
        * { box-sizing: border-box; }
        body {
          margin: 0;
          padding: 40px 20px;
          background: #eceef2;
          color: var(--texte);
          font-family: \(mainFontStack);
          font-size: \(st.font_size_pt)pt;
          line-height: \(st.linespread);
        }
        h1, h2, h3, .sans { font-family: \(sansFontStack); }
        a { color: var(--liens); }
        mark { background: var(--surligneur); padding: 0.08em 0.25em; border-radius: 3px; }
        .accent { color: var(--accent); font-weight: 600; }
        code {
          font-family: ui-monospace, SFMono-Regular, Menlo, monospace;
          font-size: 0.9em;
          background: rgba(0, 0, 0, 0.06);
          padding: 0.1em 0.35em;
          border-radius: 4px;
        }
        blockquote {
          margin: 1em 0;
          padding: 0.6em 1em;
          border-left: 3px solid var(--structure);
          background: rgba(88, 98, 237, 0.06);
        }
        .sheet {
          position: relative;
          max-width: 820px;
          margin: 0 auto 28px;
          background: var(--fond);
          border-radius: 6px;
          box-shadow: 0 12px 32px rgba(0, 0, 0, 0.12);
          padding: 48px 56px;
        }
        .canvas-block {
          position: absolute;
          padding: 10px 12px;
          border-radius: 6px;
          box-shadow: 0 2px 8px rgba(0, 0, 0, 0.10);
          font-size: 0.92em;
        }
        .cover {
          padding: 0;
          overflow: hidden;
          background: var(--cover-bloc);
        }
        .cover-main {
          margin-left: 56px;
          margin-bottom: 72px;
          padding: 64px 48px 72px;
          background: var(--cover-fond);
          color: var(--cover-texte);
        }
        .cover-main h1 { margin: 0.25em 0; font-size: 2.1em; }
        .cover-footer {
          padding: 18px 56px;
          font-family: \(sansFontStack);
          font-weight: 700;
          color: #000037;
        }
        .toc {
          padding: 16px 20px;
          border-left: 3px solid var(--structure);
          background: rgba(0, 0, 0, 0.025);
          margin-bottom: 24px;
        }
        .toc h2 { margin-top: 0; color: var(--structure); font-size: 1.15em; }
        .chapter-title {
          color: var(--structure);
          border-bottom: 2px solid var(--accent);
          padding-bottom: 6px;
          margin-top: 1.4em;
        }
        .rule { height: 4px; background: var(--accent); margin-bottom: 18px; }
        .slide {
          max-width: 900px;
          aspect-ratio: 16 / 9;
          display: flex;
          flex-direction: column;
          justify-content: center;
          border-left: 8px solid var(--accent);
        }
        .slide h2 { color: var(--structure); margin: 0 0 8px; }
        .slide-alert { color: var(--accent); font-weight: 600; }
        .slide-block {
          margin-top: 14px;
          padding: 12px 16px;
          border-left: 4px solid var(--structure);
          background: rgba(88, 98, 237, 0.08);
        }
        table { width: 100%; border-collapse: collapse; margin: 12px 0; }
        td, th { text-align: left; padding: 6px 8px; border-bottom: 1px solid rgba(0,0,0,0.1); }
        @media print {
          body { background: none; padding: 0; }
          .sheet { box-shadow: none; margin: 0 0 16px; page-break-after: always; }
        }
      </style>
    </head>
    <body>
    \(body)
    </body>
    </html>
    """
  }

  private static func effectiveTitle(state: StudioStateDTO, docType: DocTypeChoice) -> String {
    switch docType {
    case .rapport, .presentation:
      state.meta.title.isEmpty ? docType.title : state.meta.title
    case .lettre:
      state.lettre.object.isEmpty ? docType.title : state.lettre.object
    case .compteRendu:
      state.compte_rendu.title.isEmpty ? docType.title : state.compte_rendu.title
    }
  }

  private static func renderRapport(state: StudioStateDTO, isEnglish: Bool) -> String {
    var html = """
    <section class="sheet cover">
      <div class="cover-main">
        <div class="sans">\(escapeHTML(state.rapport.subject))</div>
        <h1>\(escapeHTML(state.meta.title.isEmpty ? "Rapport" : state.meta.title))</h1>
        <p>\(escapeHTML(state.meta.subtitle))</p>
        <p>\(escapeHTML(state.meta.author))\(state.meta.direction.isEmpty ? "" : " — \(escapeHTML(state.meta.direction))")</p>
        <p>\(escapeHTML(state.meta.date))</p>
      </div>
      <div class="cover-footer">Université de Lille</div>
    </section>
    <article class="sheet">
    """

    if state.rapport.toc {
      html += "<nav class=\"toc\"><h2>\(isEnglish ? "Table of contents" : "Sommaire")</h2><ol>"
      for sec in state.rapport.sections {
        html += "<li>\(escapeHTML(sec.title))</li>"
      }
      html += "</ol></nav>"
    }

    for (idx, sec) in state.rapport.sections.enumerated() {
      html += "<h2 class=\"chapter-title\">\(idx + 1). \(escapeHTML(sec.title))</h2>"
      html += renderRichBody(sec.body)
    }

    html += "</article>"
    return html
  }

  private static func renderLettre(state: StudioStateDTO, isEnglish: Bool) -> String {
    let objLabel = isEnglish ? "Subject:" : "Objet :"
    return """
    <article class="sheet">
      <div class="rule"></div>
      <p class="sans"><strong>\(escapeHTML(state.lettre.direction))</strong><br>\(escapeHTML(state.lettre.emitter))<br>\(escapeHTML(state.lettre.address))</p>
      <p style="text-align:right">\(escapeHTML(state.lettre.location_date))</p>
      <p style="margin: 18px 0"><strong>\(escapeHTML(state.lettre.recipient).replacingOccurrences(of: "\n", with: "<br>"))</strong></p>
      <h2 class="chapter-title">\(objLabel) \(escapeHTML(state.lettre.object))</h2>
      \(renderRichBody(state.lettre.body))
      <p style="margin-top: 32px; text-align:right">\(escapeHTML(state.lettre.signature).replacingOccurrences(of: "\n", with: "<br>"))</p>
    </article>
    """
  }

  private static func renderCompteRendu(state: StudioStateDTO, isEnglish: Bool) -> String {
    var html = """
    <article class="sheet">
      <div class="rule"></div>
      <h1 style="color: var(--accent)">\(escapeHTML(state.compte_rendu.title))</h1>
      <p><strong>\(isEnglish ? "Date" : "Date") :</strong> \(escapeHTML(state.compte_rendu.date))<br>
      <strong>\(isEnglish ? "Location" : "Lieu") :</strong> \(escapeHTML(state.compte_rendu.location))</p>
    """

    if state.compte_rendu.toc {
      html += "<nav class=\"toc\"><h2>\(isEnglish ? "Agenda" : "Sommaire")</h2><ol>"
      for sec in state.compte_rendu.sections {
        html += "<li>\(escapeHTML(sec.title))</li>"
      }
      html += "</ol></nav>"
    }

    if !state.compte_rendu.participants.isEmpty {
      html += "<h2 class=\"chapter-title\">\(isEnglish ? "Participants" : "Participants et participantes")</h2><table>"
      for part in state.compte_rendu.participants {
        let badge = part.present ? "✓" : "—"
        html += "<tr><td>\(badge)</td><td>\(escapeHTML(part.name))</td><td><em>\(escapeHTML(part.role))</em></td></tr>"
      }
      html += "</table>"
    }

    for (idx, sec) in state.compte_rendu.sections.enumerated() {
      html += "<h2 class=\"chapter-title\">\(idx + 1). \(escapeHTML(sec.title))</h2>"
      html += renderRichBody(sec.body)
    }

    html += "</article>"
    return html
  }

  private static func renderPresentation(state: StudioStateDTO, isEnglish: Bool) -> String {
    var html = """
    <section class="sheet slide">
      <div class="sans">\(escapeHTML(state.meta.direction))</div>
      <h1 style="color: var(--structure)">\(escapeHTML(state.meta.title.isEmpty ? "Présentation" : state.meta.title))</h1>
      <p>\(escapeHTML(state.meta.subtitle))</p>
      <p>\(escapeHTML(state.meta.author)) · \(escapeHTML(state.meta.date))</p>
    </section>
    """

    if state.presentation.toc_sections {
      let sections = uniqueOrderedSections(state.presentation.slides)
      if !sections.isEmpty {
        html += "<section class=\"sheet slide\"><h2>\(isEnglish ? "Outline" : "Sommaire")</h2><ol>"
        for sec in sections {
          html += "<li>\(escapeHTML(sec))</li>"
        }
        html += "</ol></section>"
      }
    }

    for slide in state.presentation.slides {
      html += "<section class=\"sheet slide\">"
      if !slide.section.isEmpty {
        html += "<div class=\"sans accent\">\(escapeHTML(slide.section))</div>"
      }
      html += "<h2>\(escapeHTML(slide.title))</h2>"
      if !slide.subtitle.isEmpty {
        html += "<p><em>\(escapeHTML(slide.subtitle))</em></p>"
      }
      let decoded = CanvasBlockCodec.decode(slide.body)
      let lines = decoded.prose
        .split(separator: "\n", omittingEmptySubsequences: true)
        .map { line -> String in
          let trimmed = line.trimmingCharacters(in: .whitespaces)
          if trimmed.hasPrefix("- ") || trimmed.hasPrefix("* ") {
            return String(trimmed.dropFirst(2))
          }
          if trimmed.hasPrefix("::center ") {
            return String(trimmed.dropFirst("::center ".count))
          }
          if trimmed.hasPrefix("::right ") {
            return String(trimmed.dropFirst("::right ".count))
          }
          return trimmed
        }
      if !lines.isEmpty || !slide.alert_text.isEmpty {
        html += "<ul>"
        for line in lines {
          html += "<li>\(renderRichInline(line))</li>"
        }
        if !slide.alert_text.isEmpty {
          html += "<li class=\"slide-alert\">\(renderRichInline(slide.alert_text))</li>"
        }
        html += "</ul>"
      }
      if !slide.block_title.isEmpty {
        html += "<div class=\"slide-block\"><strong>\(escapeHTML(slide.block_title))</strong>\(renderRichBody(slide.block_body))</div>"
      }
      for blk in decoded.blocks {
        html += renderCanvasBlockHTML(blk)
      }
      html += "</section>"
    }
    return html
  }

  private static func uniqueOrderedSections(_ slides: [SlideItemDTO]) -> [String] {
    var seen = Set<String>()
    var out: [String] = []
    for s in slides where !s.section.isEmpty && !seen.contains(s.section) {
      seen.insert(s.section)
      out.append(s.section)
    }
    return out
  }

  private static func renderRichBody(_ input: String) -> String {
    var out = ""
    enum Block { case none, ul, ol, quote }
    var block: Block = .none

    func closeBlock() {
      switch block {
      case .none: break
      case .ul: out += "</ul>"
      case .ol: out += "</ol>"
      case .quote: out += "</blockquote>"
      }
      block = .none
    }

    let lines = input.replacingOccurrences(of: "\r", with: "").components(separatedBy: "\n")
    for line in lines {
      let trimmed = line.trimmingCharacters(in: .whitespaces)
      if let blk = CanvasBlockCodec.parseLine(trimmed) {
        closeBlock()
        out += renderCanvasBlockHTML(blk)
      } else if trimmed.isEmpty {
        closeBlock()
      } else if line.hasPrefix("::center ") {
        closeBlock()
        out += "<p style=\"text-align:center\">\(renderRichInline(String(line.dropFirst("::center ".count))))</p>"
      } else if line.hasPrefix("::right ") {
        closeBlock()
        out += "<p style=\"text-align:right\">\(renderRichInline(String(line.dropFirst("::right ".count))))</p>"
      } else if line.hasPrefix("### ") {
        closeBlock()
        out += "<h3>\(renderRichInline(String(line.dropFirst(4))))</h3>"
      } else if line.hasPrefix("- ") || line.hasPrefix("* ") {
        if block != .ul {
          closeBlock()
          out += "<ul>"
          block = .ul
        }
        out += "<li>\(renderRichInline(String(line.dropFirst(2))))</li>"
      } else if let ordContent = matchOrdered(line) {
        if block != .ol {
          closeBlock()
          out += "<ol>"
          block = .ol
        }
        out += "<li>\(renderRichInline(ordContent))</li>"
      } else if line.hasPrefix("> ") {
        if block != .quote {
          closeBlock()
          out += "<blockquote>"
          block = .quote
        } else {
          out += "<br>"
        }
        out += renderRichInline(String(line.dropFirst(2)))
      } else {
        closeBlock()
        out += "<p>\(renderRichInline(line))</p>"
      }
    }
    closeBlock()
    return out
  }

  private static func matchOrdered(_ line: String) -> String? {
    var idx = line.startIndex
    while idx < line.endIndex, line[idx].isASCII, line[idx].isNumber {
      idx = line.index(after: idx)
    }
    guard idx > line.startIndex, idx < line.endIndex, line[idx] == "." else { return nil }
    let next = line.index(after: idx)
    guard next < line.endIndex, line[next] == " " else { return nil }
    return String(line[line.index(after: next)...])
  }

  private static func renderRichInline(_ text: String) -> String {
    var out = ""
    var idx = text.startIndex
    while idx < text.endIndex {
      let rem = text[idx...]
      if rem.hasPrefix("[color=#"),
         text.distance(from: idx, to: text.endIndex) >= 16,
         let openEnd = text.index(idx, offsetBy: 14, limitedBy: text.endIndex),
         text[openEnd] == "]" {
        let hexStart = text.index(idx, offsetBy: 7)
        let hexCode = String(text[hexStart..<openEnd])
        let contentStart = text.index(after: openEnd)
        if hexCode.dropFirst().allSatisfy(\.isHexDigit),
           let close = text[contentStart...].range(of: "[/color]"),
           close.lowerBound > contentStart {
          let inner = String(text[contentStart..<close.lowerBound])
          out += "<span style=\"color:\(hexCode.uppercased())\">\(renderRichInline(inner))</span>"
          idx = close.upperBound
          continue
        }
      }
      if rem.hasPrefix("**"),
         let close = text[text.index(idx, offsetBy: 2)...].range(of: "**"),
         close.lowerBound > text.index(idx, offsetBy: 2) {
        let inner = String(text[text.index(idx, offsetBy: 2)..<close.lowerBound])
        out += "<strong>\(renderRichInline(inner))</strong>"
        idx = close.upperBound
        continue
      }
      if rem.hasPrefix("__"),
         let close = text[text.index(idx, offsetBy: 2)...].range(of: "__"),
         close.lowerBound > text.index(idx, offsetBy: 2) {
        let inner = String(text[text.index(idx, offsetBy: 2)..<close.lowerBound])
        out += "<u>\(renderRichInline(inner))</u>"
        idx = close.upperBound
        continue
      }
      if rem.hasPrefix("=="),
         let close = text[text.index(idx, offsetBy: 2)...].range(of: "=="),
         close.lowerBound > text.index(idx, offsetBy: 2) {
        let inner = String(text[text.index(idx, offsetBy: 2)..<close.lowerBound])
        out += "<mark>\(renderRichInline(inner))</mark>"
        idx = close.upperBound
        continue
      }
      if rem.hasPrefix("!!"),
         let close = text[text.index(idx, offsetBy: 2)...].range(of: "!!"),
         close.lowerBound > text.index(idx, offsetBy: 2) {
        let inner = String(text[text.index(idx, offsetBy: 2)..<close.lowerBound])
        out += "<span class=\"accent\">\(renderRichInline(inner))</span>"
        idx = close.upperBound
        continue
      }
      if rem.hasPrefix("*"),
         let close = text[text.index(after: idx)...].range(of: "*"),
         close.lowerBound > text.index(after: idx) {
        let inner = String(text[text.index(after: idx)..<close.lowerBound])
        out += "<em>\(renderRichInline(inner))</em>"
        idx = close.upperBound
        continue
      }
      if rem.hasPrefix("`"),
         let close = text[text.index(after: idx)...].range(of: "`"),
         close.lowerBound > text.index(after: idx) {
        let inner = String(text[text.index(after: idx)..<close.lowerBound])
        out += "<code>\(escapeHTML(inner))</code>"
        idx = close.upperBound
        continue
      }
      out += escapeHTML(String(text[idx]))
      idx = text.index(after: idx)
    }
    return out
  }

  private static func renderCanvasBlockHTML(_ block: CanvasBlock) -> String {
    let left = Int((block.xPercent * 100.0).rounded())
    let top = Int((block.yPercent * 100.0).rounded())
    let width = Int((block.widthPercent * 100.0).rounded())
    return "<div class=\"canvas-block\" style=\"left:\(left)%;top:\(top)%;width:\(width)%;background:\(escapeHTML(block.bgHex));color:\(escapeHTML(block.fgHex));\">\(renderRichInline(block.text))</div>"
  }

  private static func escapeHTML(_ text: String) -> String {
    text
      .replacingOccurrences(of: "&", with: "&amp;")
      .replacingOccurrences(of: "<", with: "&lt;")
      .replacingOccurrences(of: ">", with: "&gt;")
      .replacingOccurrences(of: "\"", with: "&quot;")
  }
}
