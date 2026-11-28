import AppKit
import Foundation
import Observation
import PDFKit
import SwiftUI
import UniformTypeIdentifiers

enum StudioStep: Int, CaseIterable, Identifiable, Codable {
  case document = 0
  case style = 1
  case content = 2
  case export = 3

  var id: Int { rawValue }

  var title: String {
    switch self {
    case .document: return "Document"
    case .style: return "Style"
    case .content: return "Contenu"
    case .export: return "Export"
    }
  }

  var symbol: String {
    switch self {
    case .document: return "doc.richtext"
    case .style: return "paintpalette"
    case .content: return "text.alignleft"
    case .export: return "square.and.arrow.up"
    }
  }
}

enum DocTypeChoice: String, CaseIterable, Identifiable {
  case rapport = "rapport"
  case lettre = "lettre"
  case compteRendu = "compte-rendu"
  case presentation = "presentation"

  var id: String { rawValue }

  var cIndex: Int32 {
    switch self {
    case .rapport: return 0
    case .lettre: return 1
    case .compteRendu: return 2
    case .presentation: return 3
    }
  }

  var title: String {
    switch self {
    case .rapport: return "Rapport"
    case .lettre: return "Lettre"
    case .compteRendu: return "Compte-rendu"
    case .presentation: return "Présentation"
    }
  }

  var subtitle: String {
    switch self {
    case .rapport: return "Page de couverture, sommaire et chapitres"
    case .lettre: return "Courrier officiel sur grille institutionnelle"
    case .compteRendu: return "Réunion, liste de présence et ordre du jour"
    case .presentation: return "Diaporama Beamer 16:9 aux couleurs ULille"
    }
  }

  var symbol: String {
    switch self {
    case .rapport: return "book.closed"
    case .lettre: return "envelope"
    case .compteRendu: return "checklist"
    case .presentation: return "play.rectangle"
    }
  }
}

enum LanguageChoice: String, CaseIterable, Identifiable {
  case fr = "fr"
  case en = "en"

  var id: String { rawValue }
  var cIndex: Int32 { self == .fr ? 0 : 1 }
  var label: String { self == .fr ? "Français" : "English" }
}

enum PresetChoice: String, CaseIterable, Identifiable {
  case institutionnel = "institutionnel"
  case sobre = "sobre"
  case contraste = "contraste"
  case personnalise = "personnalise"

  var id: String { rawValue }

  var cIndex: Int32 {
    switch self {
    case .institutionnel: return 0
    case .sobre: return 1
    case .contraste: return 2
    case .personnalise: return 3
    }
  }

  var label: String {
    switch self {
    case .institutionnel: return "Institutionnel"
    case .sobre: return "Sobre"
    case .contraste: return "Contrasté"
    case .personnalise: return "Personnalisé"
    }
  }
}

enum BeamerThemeChoice: String, CaseIterable, Identifiable {
  case projet = "projet"
  case instClair = "institutionnelClair"
  case instFonce = "institutionnelFonce"

  var id: String { rawValue }

  var label: String {
    switch self {
    case .projet: return "Projet"
    case .instClair: return "Inst. clair"
    case .instFonce: return "Inst. foncé"
    }
  }
}

enum LogoChoice: Int, CaseIterable, Identifiable {
  case noir = 0
  case bleuHorizon = 1
  case indigo = 2
  case rougeAction = 3
  case beigeSerein = 4

  var id: Int { rawValue }

  var label: String {
    switch self {
    case .noir: return "Noir"
    case .bleuHorizon: return "Bleu Horizon"
    case .indigo: return "Indigo Inclusif"
    case .rougeAction: return "Rouge Action"
    case .beigeSerein: return "Beige Serein"
    }
  }
}

struct StudioStateDTO: Codable {
  var schema_version: Int = 1
  var university_id: String = "univ-lille"
  var doc_type: String = "rapport"
  var language: String = "fr"
  var ui: UIStateDTO = UIStateDTO()
  var style: StyleDTO = StyleDTO()
  var meta: MetaDTO = MetaDTO()
  var rapport: RapportDTO = RapportDTO()
  var lettre: LettreDTO = LettreDTO()
  var compte_rendu: CompteRenduDTO = CompteRenduDTO()
  var presentation: PresentationDTO = PresentationDTO()
  var validation: ValidationDTO?
}

struct UIStateDTO: Codable {
  var dark_mode: Bool = false
  var sidebar_collapsed: Bool = false
  var step: Int = 0
}

struct StyleDTO: Codable {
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
}

struct MetaDTO: Codable {
  var title: String = ""
  var subtitle: String = ""
  var author: String = ""
  var direction: String = ""
  var date: String = ""
  var slug: String = ""
}

struct SectionItemDTO: Codable, Identifiable {
  var id: UUID = UUID()
  var title: String = ""
  var body: String = ""

  enum CodingKeys: String, CodingKey {
    case title, body
  }
}

struct ParticipantItemDTO: Codable, Identifiable {
  var id: UUID = UUID()
  var name: String = ""
  var role: String = ""
  var present: Bool = true

  enum CodingKeys: String, CodingKey {
    case name, role, present
  }
}

struct SlideItemDTO: Codable, Identifiable {
  var id: UUID = UUID()
  var section: String = ""
  var title: String = ""
  var subtitle: String = ""
  var body: String = ""
  var alert_text: String = ""
  var block_title: String = ""
  var block_body: String = ""

  enum CodingKeys: String, CodingKey {
    case section, title, subtitle, body, alert_text, block_title, block_body
  }
}

struct RapportDTO: Codable {
  var subject: String = ""
  var toc: Bool = true
  var sections: [SectionItemDTO] = []
}

struct LettreDTO: Codable {
  var direction: String = ""
  var emitter: String = ""
  var address: String = ""
  var recipient: String = ""
  var location_date: String = ""
  var object: String = ""
  var body: String = ""
  var signature: String = ""
}

struct CompteRenduDTO: Codable {
  var title: String = ""
  var date: String = ""
  var location: String = ""
  var toc: Bool = true
  var participants: [ParticipantItemDTO] = []
  var sections: [SectionItemDTO] = []
}

struct PresentationDTO: Codable {
  var toc_sections: Bool = true
  var slides: [SlideItemDTO] = []
}

struct ValidationErrorDTO: Codable, Identifiable {
  var id: String { "\(field):\(message)" }
  var field: String
  var message: String
}

struct ValidationDTO: Codable {
  var valid: Bool
  var errors: [ValidationErrorDTO]
}

enum CompileState: Equatable {
  case idle
  case compiling
  case ready(compiler: String, pageCount: Int)
  case error(summary: String)
  case unavailable
}

@Observable
@MainActor
final class ProjectModel {
  var state: StudioStateDTO = StudioStateDTO()
  var compileState: CompileState = .idle
  var compiledPDFPath: String = ""
  var pdfDocument: PDFDocument?
  var currentPageIndex: Int = 0
  var zoomScale: CGFloat = 1.0
  var fitToWidth: Bool = true
  var compileLog: String = ""
  var showAboutSheet: Bool = false
  var showLogSheet: Bool = false
  var showInspector: Bool = true
  var snapshotRasterMode: Bool = false
  var exportBannerMessage: String?
  var exportBannerPath: String?
  var exportBannerIsError: Bool = false

  private let handle: OpaquePointer
  private var compileTask: Task<Void, Never>?
  private var persistTask: Task<Void, Never>?
  private var isSyncingFromC = false

  var assetsRoot: String {
    guard let p = ulc_assets_root(handle) else { return "" }
    return String(cString: p)
  }

  var step: StudioStep {
    get { StudioStep(rawValue: state.ui.step) ?? .document }
    set {
      state.ui.step = newValue.rawValue
      commitChanges(recompile: false)
    }
  }

  var docType: DocTypeChoice {
    DocTypeChoice(rawValue: state.doc_type) ?? .rapport
  }

  var language: LanguageChoice {
    LanguageChoice(rawValue: state.language) ?? .fr
  }

  var validationErrors: [ValidationErrorDTO] {
    state.validation?.errors ?? []
  }

  init(assetsOverride: String? = nil, restorePersisted: Bool = true) {
    let resolved = Self.resolveAssets(assetsOverride)
    self.handle = resolved.withCString { cstr in
      ulc_create(cstr)
    }!
    if restorePersisted {
      _ = ulc_persist_load(handle)
    }
    reloadFromC()
    ULFontLoader.registerBundledFonts(assetsRoot: assetsRoot)
  }

  private static func resolveAssets(_ override: String?) -> String {
    if let override, !override.isEmpty {
      return override
    }
    if let res = Bundle.main.resourcePath {
      let bundled = "\(res)/assets"
      if FileManager.default.fileExists(atPath: "\(bundled)/tex/ulille-config.sty") {
        return bundled
      }
    }
    let cwd = FileManager.default.currentDirectoryPath
    if FileManager.default.fileExists(atPath: "\(cwd)/tex/ulille-config.sty") {
      return cwd
    }
    return cwd
  }

  func reloadFromC() {
    guard let raw = ulc_get_state_json(handle) else { return }
    defer { ulc_free_string(raw) }
    let json = String(cString: raw)
    guard let data = json.data(using: .utf8),
          let decoded = try? JSONDecoder().decode(StudioStateDTO.self, from: data) else {
      return
    }
    isSyncingFromC = true
    state = decoded
    isSyncingFromC = false
  }

  func reloadValidationFromC() {
    guard let raw = ulc_get_state_json(handle) else { return }
    defer { ulc_free_string(raw) }
    let json = String(cString: raw)
    guard let data = json.data(using: .utf8),
          let decoded = try? JSONDecoder().decode(StudioStateDTO.self, from: data) else {
      return
    }
    state.validation = decoded.validation
  }

  func commitChanges(recompile: Bool = true) {
    guard !isSyncingFromC else { return }
    var copy = state
    copy.validation = nil
    guard let data = try? JSONEncoder().encode(copy),
          let json = String(data: data, encoding: .utf8) else {
      return
    }
    _ = json.withCString { cstr in
      ulc_set_state_json(handle, cstr)
    }
    reloadValidationFromC()
    schedulePersist()
    if recompile {
      scheduleCompile()
    }
  }

  func selectDocType(_ next: DocTypeChoice) {
    guard next != docType else { return }
    state.doc_type = next.rawValue
    state.meta.slug = ""
    commitChanges(recompile: false)
    ulc_reset_content(handle, next.cIndex, language.cIndex)
    reloadFromC()
    schedulePersist()
    scheduleCompile()
  }

  func selectLanguage(_ next: LanguageChoice) {
    guard next != language else { return }
    state.language = next.rawValue
    commitChanges(recompile: false)
    ulc_reset_content(handle, docType.cIndex, next.cIndex)
    reloadFromC()
    schedulePersist()
    scheduleCompile()
  }

  func applyPreset(_ preset: PresetChoice) {
    ulc_apply_preset(handle, preset.cIndex)
    reloadFromC()
    schedulePersist()
    scheduleCompile()
  }

  func resetCurrentContent() {
    ulc_reset_content(handle, docType.cIndex, language.cIndex)
    ulc_apply_preset(handle, PresetChoice.institutionnel.cIndex)
    reloadFromC()
    schedulePersist()
    scheduleCompile()
  }

  func toggleDarkMode() {
    state.ui.dark_mode.toggle()
    commitChanges(recompile: false)
  }

  func schedulePersist() {
    persistTask?.cancel()
    persistTask = Task { [weak self] in
      try? await Task.sleep(for: .milliseconds(600))
      guard !Task.isCancelled, let self else { return }
      _ = ulc_persist_save(self.handle)
    }
  }

  func scheduleCompile(immediate: Bool = false) {
    compileTask?.cancel()
    compileTask = Task { [weak self] in
      if !immediate {
        try? await Task.sleep(for: .milliseconds(420))
      }
      guard !Task.isCancelled, let self else { return }
      await self.runCompileNow()
    }
  }

  func runCompileNow() async {
    let compiler = String(cString: ulc_detect_compiler_name(false))
    if compiler == "none" {
      compileState = .unavailable
      return
    }
    compileState = .compiling

    let handleAddr = Int(bitPattern: handle)
    let result = await Task.detached(priority: .userInitiated) {
      () -> (ok: Bool, pdfPath: String, summary: String, log: String, compilerKind: Int32) in
      var pdfBuf = [CChar](repeating: 0, count: 4096)
      var sumBuf = [CChar](repeating: 0, count: 256)
      var logPtr: UnsafeMutablePointer<CChar>? = nil
      var kind: Int32 = 0
      let ptr = OpaquePointer(bitPattern: handleAddr)!
      let ok = ulc_compile_pdf(
        ptr, false,
        &pdfBuf, pdfBuf.count,
        &sumBuf, sumBuf.count,
        &logPtr, &kind
      )
      let pdfStr = String(cString: pdfBuf)
      let sumStr = String(cString: sumBuf)
      let logStr = logPtr.map { String(cString: $0) } ?? ""
      if let logPtr { ulc_free_string(logPtr) }
      return (ok, pdfStr, sumStr, logStr, kind)
    }.value

    guard !Task.isCancelled else { return }
    compileLog = result.log

    if result.ok, !result.pdfPath.isEmpty,
       let doc = PDFDocument(url: URL(fileURLWithPath: result.pdfPath)) {
      compiledPDFPath = result.pdfPath
      pdfDocument = doc
      let count = doc.pageCount
      if currentPageIndex >= count {
        currentPageIndex = max(0, count - 1)
      }
      let cname = result.compilerKind == 2 ? "LuaLaTeX" : "Tectonic"
      compileState = .ready(compiler: cname, pageCount: count)
    } else {
      compileState = .error(summary: result.summary.isEmpty ? "Erreur LaTeX" : result.summary)
    }
  }

  // MARK: - Exports

  func suggestedSlug() -> String {
    let s = state.meta.slug.trimmingCharacters(in: .whitespacesAndNewlines)
    return s.isEmpty ? "document-ulille" : s
  }

  func exportZIPInteractive() {
    let panel = NSSavePanel()
    panel.allowedContentTypes = [UTType.zip]
    panel.nameFieldStringValue = "\(suggestedSlug()).zip"
    panel.prompt = "Exporter"
    guard panel.runModal() == .OK, let url = panel.url else { return }

    let ok = url.path.withCString { ulc_export_zip(handle, $0) }
    if ok {
      exportBannerIsError = false
      exportBannerMessage = "Archive Overleaf exportée : \(url.lastPathComponent)"
      exportBannerPath = url.path
    } else {
      exportBannerIsError = true
      exportBannerMessage = "Impossible d'écrire l'archive ZIP."
      exportBannerPath = nil
    }
  }

  func exportDirectoryInteractive() {
    let panel = NSOpenPanel()
    panel.canChooseDirectories = true
    panel.canChooseFiles = false
    panel.canCreateDirectories = true
    panel.prompt = "Exporter ici"
    guard panel.runModal() == .OK, let url = panel.url else { return }

    let target = url.appendingPathComponent(suggestedSlug(), isDirectory: true)
    let ok = target.path.withCString { ulc_export_dir(handle, $0) }
    if ok {
      exportBannerIsError = false
      exportBannerMessage = "Projet LaTeX exporté dans \(target.lastPathComponent)/"
      exportBannerPath = target.path
    } else {
      exportBannerIsError = true
      exportBannerMessage = "Impossible d'exporter le dossier LaTeX."
      exportBannerPath = nil
    }
  }

  func exportPDFInteractive() {
    let panel = NSSavePanel()
    panel.allowedContentTypes = [UTType.pdf]
    panel.nameFieldStringValue = "\(suggestedSlug()).pdf"
    panel.prompt = "Enregistrer PDF"
    guard panel.runModal() == .OK, let url = panel.url else { return }

    Task {
      if compiledPDFPath.isEmpty || !FileManager.default.fileExists(atPath: compiledPDFPath) {
        await runCompileNow()
      }
      guard !compiledPDFPath.isEmpty else {
        exportBannerIsError = true
        exportBannerMessage = "Compilation PDF impossible (voir le journal)."
        exportBannerPath = nil
        return
      }
      let ok = compiledPDFPath.withCString { src in
        url.path.withCString { dst in
          ulc_copy_file(src, dst)
        }
      }
      if ok {
        exportBannerIsError = false
        exportBannerMessage = "PDF enregistré : \(url.lastPathComponent)"
        exportBannerPath = url.path
      } else {
        exportBannerIsError = true
        exportBannerMessage = "Impossible d'écrire le fichier PDF."
        exportBannerPath = nil
      }
    }
  }

  func copyMainTexToClipboard() {
    guard let raw = ulc_generate_main_tex(handle) else { return }
    defer { ulc_free_string(raw) }
    let tex = String(cString: raw)
    NSPasteboard.general.clearContents()
    NSPasteboard.general.setString(tex, forType: .string)
    exportBannerIsError = false
    exportBannerMessage = "Code LaTeX (main.tex) copié dans le presse-papiers."
    exportBannerPath = nil
  }

  func revealExportedPath() {
    guard let p = exportBannerPath else { return }
    _ = p.withCString { ulc_open_folder($0) }
  }
}
