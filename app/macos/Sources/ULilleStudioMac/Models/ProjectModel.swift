import AppKit
import Foundation
import Observation
import PDFKit
import SwiftUI
import UniformTypeIdentifiers

@Observable
@MainActor
final class ProjectModel {
  var state: StudioStateDTO = StudioStateDTO()
  var compileState: CompileState = .idle
  var compiledPDFPath: String = ""
  var pdfDocument: PDFDocument? {
    didSet { refreshSnapshotCache() }
  }
  var currentPageIndex: Int = 0 {
    didSet { refreshSnapshotCache() }
  }
  var zoomScale: Double = 1.0
  var fitToWidth: Bool = true
  var compileLog: String = ""
  var showSettingsSheet: Bool = false
  var showLogSheet: Bool = false
  var transitionForward: Bool = true
  var isUpdatingPreview: Bool = false
  var previewRevision: Int = 0
  var showUpdatedToast: Bool = false
  var hasCompletedInitialCompile: Bool = false
  var snapshotRasterMode: Bool = false {
    didSet { refreshSnapshotCache() }
  }
  var cachedSnapshotImage: NSImage?
  var exportBannerMessage: String?
  var exportBannerPath: String?
  var exportBannerIsError: Bool = false

  private let handleBox: StudioHandleBox
  private let compiler: LatexCompiler
  private var compileTask: Task<Void, Never>?
  private var persistTask: Task<Void, Never>?
  private var toastTask: Task<Void, Never>?
  private var isSyncingFromC = false
  private var lastSyncedState: StudioStateDTO = StudioStateDTO()

  private var handle: OpaquePointer { handleBox.pointer }

  var assetsRoot: String {
    guard let p = ulc_assets_root(handle) else { return "" }
    return String(cString: p)
  }

  var step: StudioStep {
    get { StudioStep(rawValue: state.ui.step) ?? .document }
    set {
      guard newValue != step else { return }
      transitionForward = newValue.rawValue >= step.rawValue
      state.ui.step = newValue.rawValue
      commitChanges(recompile: false)
    }
  }

  var darkModeEnabled: Bool {
    get { state.ui.dark_mode }
    set {
      guard newValue != state.ui.dark_mode else { return }
      state.ui.dark_mode = newValue
      syncWindowAppearance()
      commitChanges(recompile: false)
    }
  }

  var docType: DocTypeChoice {
    DocTypeChoice(rawValue: state.doc_type) ?? .rapport
  }

  var language: LanguageChoice {
    LanguageChoice(rawValue: state.language) ?? .fr
  }

  var selectedLanguage: LanguageChoice {
    get { language }
    set { selectLanguage(newValue) }
  }

  var selectedPreset: PresetChoice {
    get { PresetChoice(rawValue: state.style.preset) ?? .institutionnel }
    set { applyPreset(newValue) }
  }

  var selectedBeamerTheme: BeamerThemeChoice {
    get { BeamerThemeChoice(rawValue: state.style.beamer_theme) ?? .projet }
    set {
      state.style.beamer_theme = newValue.rawValue
      commitChanges()
    }
  }

  var selectedLogoVariant: LogoChoice {
    get { LogoChoice(rawValue: state.style.logo_variant) ?? .noir }
    set {
      state.style.logo_variant = newValue.rawValue
      commitChanges()
    }
  }

  var selectedCoverLogoVariant: LogoChoice {
    get { LogoChoice(rawValue: state.style.cover_logo_variant) ?? .noir }
    set {
      state.style.cover_logo_variant = newValue.rawValue
      commitChanges()
    }
  }

  var pageCount: Int {
    pdfDocument?.pageCount ?? 0
  }

  var contentSnapshot: ContentSnapshot {
    ContentSnapshot(from: state)
  }

  var validationErrors: [ValidationErrorDTO] {
    state.validation?.errors ?? []
  }

  init(assetsOverride: String? = nil, restorePersisted: Bool = true) {
    let resolved = Self.resolveAssets(assetsOverride)
    let box = StudioHandleBox(assetsPath: resolved)
    self.handleBox = box
    self.compiler = LatexCompiler(handleBox: box)
    let loaded = restorePersisted ? ulc_persist_load(handle) : false
    reloadFromC()
    if !loaded && restorePersisted {
      let isSystemDark = NSApplication.shared.effectiveAppearance.bestMatch(from: [.darkAqua, .aqua]) == .darkAqua
      state.ui.dark_mode = isSystemDark
      lastSyncedState.ui.dark_mode = isSystemDark
    }
    if restorePersisted {
      syncWindowAppearance()
    }
    ULFontLoader.registerBundledFonts(assetsRoot: assetsRoot)
  }

  private static func resolveAssets(_ override: String?) -> String {
    if let override, !override.isEmpty {
      return override
    }
    if let res = Bundle.main.resourcePath {
      let bundledURL = URL(filePath: res, directoryHint: .isDirectory)
        .appending(path: "assets", directoryHint: .isDirectory)
      let configURL = bundledURL.appending(path: "tex/ulille-config.sty")
      if FileManager.default.fileExists(atPath: configURL.path(percentEncoded: false)) {
        return bundledURL.path(percentEncoded: false)
      }
    }
    let cwd = FileManager.default.currentDirectoryPath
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
    lastSyncedState = decoded
    state = decoded
    isSyncingFromC = false
    if !snapshotRasterMode {
      syncWindowAppearance()
    }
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
    lastSyncedState.validation = decoded.validation
  }

  func commitChanges(recompile: Bool = true, fast: Bool = false) {
    guard !isSyncingFromC else { return }
    lastSyncedState = state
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
      scheduleCompile(fast: fast)
    }
  }

  func handleStyleChange() {
    guard !isSyncingFromC, state.style != lastSyncedState.style else { return }
    if state.style.colorPalette != lastSyncedState.style.colorPalette,
       state.style.preset != PresetChoice.personnalise.rawValue {
      state.style.preset = PresetChoice.personnalise.rawValue
    }
    commitChanges(recompile: true, fast: true)
  }

  func handleContentChange() {
    guard !isSyncingFromC, contentSnapshot != ContentSnapshot(from: lastSyncedState) else { return }
    commitChanges(recompile: true)
  }

  func handleSlugChange() {
    guard !isSyncingFromC, state.meta.slug != lastSyncedState.meta.slug else { return }
    commitChanges(recompile: false)
  }

  func selectDocType(_ next: DocTypeChoice) {
    guard next != docType else { return }
    state.doc_type = next.rawValue
    state.meta.slug = ""
    currentPageIndex = 0
    commitChanges(recompile: false)
    ulc_reset_content(handle, next.cIndex, language.cIndex)
    reloadFromC()
    schedulePersist()
    scheduleCompile(fast: true)
  }

  func selectLanguage(_ next: LanguageChoice) {
    guard next != language else { return }
    state.language = next.rawValue
    commitChanges(recompile: false)
    ulc_reset_content(handle, docType.cIndex, next.cIndex)
    reloadFromC()
    schedulePersist()
    scheduleCompile(fast: true)
  }

  func applyPreset(_ preset: PresetChoice) {
    ulc_apply_preset(handle, preset.cIndex)
    reloadFromC()
    schedulePersist()
    scheduleCompile(fast: true)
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
    syncWindowAppearance()
    commitChanges(recompile: false)
  }

  func syncWindowAppearance() {
    NSApplication.shared.appearance = NSAppearance(
      named: state.ui.dark_mode ? .darkAqua : .aqua
    )
  }

  // MARK: - Navigation & View Actions

  func goToStep(_ next: StudioStep) {
    guard next != step else { return }
    transitionForward = next.rawValue >= step.rawValue
    step = next
  }

  func goToPreviousStep() {
    if let prev = StudioStep(rawValue: step.rawValue - 1) {
      goToStep(prev)
    }
  }

  func goToNextStep() {
    if let next = StudioStep(rawValue: step.rawValue + 1) {
      goToStep(next)
    }
  }

  func previousPage() {
    if currentPageIndex > 0 {
      currentPageIndex -= 1
    }
  }

  func nextPage() {
    if currentPageIndex + 1 < pageCount {
      currentPageIndex += 1
    }
  }

  func zoomOut() {
    fitToWidth = false
    zoomScale = max(0.5, zoomScale - 0.15)
  }

  func zoomIn() {
    fitToWidth = false
    zoomScale = min(2.4, zoomScale + 0.15)
  }

  func toggleFitToWidth() {
    fitToWidth.toggle()
  }

  func recompileNow() {
    scheduleCompile(immediate: true)
  }

  func compileIfIdle() async {
    if case .idle = compileState {
      await runCompileNow()
    }
  }

  func openSettingsSheet() {
    showSettingsSheet = true
  }

  func openLogSheet() {
    showLogSheet = true
  }

  func copyLogToClipboard() {
    NSPasteboard.general.clearContents()
    NSPasteboard.general.setString(compileLog, forType: .string)
  }

  // MARK: - Collection Mutations

  func addReportSection() {
    state.rapport.sections.append(
      SectionItemDTO(title: "Nouveau chapitre", body: "Rédigez le contenu ici.")
    )
    commitChanges()
  }

  func removeReportSection(id: UUID) {
    guard state.rapport.sections.count > 1 else { return }
    state.rapport.sections.removeAll { $0.id == id }
    commitChanges()
  }

  func addParticipant() {
    state.compte_rendu.participants.append(
      ParticipantItemDTO(name: "Nouvelle personne", role: "Fonction", present: true)
    )
    commitChanges()
  }

  func removeParticipant(id: UUID) {
    state.compte_rendu.participants.removeAll { $0.id == id }
    commitChanges()
  }

  func addCompteRenduSection() {
    state.compte_rendu.sections.append(
      SectionItemDTO(title: "Nouveau point", body: "Décisions et prochaines étapes.")
    )
    commitChanges()
  }

  func removeCompteRenduSection(id: UUID) {
    guard state.compte_rendu.sections.count > 1 else { return }
    state.compte_rendu.sections.removeAll { $0.id == id }
    commitChanges()
  }

  func addSlide() {
    state.presentation.slides.append(
      SlideItemDTO(
        section: "Section",
        title: "Nouvelle diapositive",
        subtitle: "",
        body: "- Point clé 1\n- Point clé 2",
        alert_text: "",
        block_title: "",
        block_body: ""
      )
    )
    commitChanges()
  }

  func removeSlide(id: UUID) {
    guard state.presentation.slides.count > 1 else { return }
    state.presentation.slides.removeAll { $0.id == id }
    commitChanges()
  }

  // MARK: - Persistence & Compilation

  func schedulePersist() {
    persistTask?.cancel()
    persistTask = Task { [weak self] in
      try? await Task.sleep(for: .milliseconds(600))
      guard !Task.isCancelled, let self else { return }
      _ = ulc_persist_save(self.handle)
    }
  }

  func scheduleCompile(immediate: Bool = false, fast: Bool = false) {
    toastTask?.cancel()
    showUpdatedToast = false
    isUpdatingPreview = true
    compileTask?.cancel()
    compileTask = Task { [weak self] in
      if !immediate {
        try? await Task.sleep(for: .milliseconds(fast ? 160 : 320))
      }
      guard !Task.isCancelled, let self else { return }
      await self.runCompileNow()
    }
  }

  func runCompileNow() async {
    let detected = String(cString: ulc_detect_compiler_name(false))
    if detected == "none" {
      isUpdatingPreview = false
      compileState = .unavailable
      return
    }
    compileState = .compiling

    let result = await compiler.compile(useLuaLaTeX: false)

    guard !Task.isCancelled else { return }
    compileLog = result.log

    if result.ok, !result.pdfPath.isEmpty,
       let data = try? Data(contentsOf: URL(filePath: result.pdfPath)),
       let doc = PDFDocument(data: data) {
      compiledPDFPath = result.pdfPath
      let count = doc.pageCount
      if currentPageIndex >= count {
        currentPageIndex = max(0, count - 1)
      }
      pdfDocument = doc
      refreshSnapshotCache()
      isUpdatingPreview = false
      previewRevision += 1
      let cname = result.compilerKind == 2 ? "LuaLaTeX" : "Tectonic"
      compileState = .ready(compiler: cname, pageCount: count)

      if hasCompletedInitialCompile, !snapshotRasterMode {
        flashUpdatedToast()
      }
      hasCompletedInitialCompile = true
    } else {
      isUpdatingPreview = false
      compileState = .error(summary: result.summary.isEmpty ? "Erreur LaTeX" : result.summary)
    }
  }

  private func flashUpdatedToast() {
    toastTask?.cancel()
    showUpdatedToast = true
    toastTask = Task { [weak self] in
      try? await Task.sleep(for: .milliseconds(1200))
      guard !Task.isCancelled, let self else { return }
      self.showUpdatedToast = false
    }
  }

  private func refreshSnapshotCache() {
    guard snapshotRasterMode,
          let doc = pdfDocument,
          doc.pageCount > 0 else {
      cachedSnapshotImage = nil
      return
    }
    let idx = min(max(0, currentPageIndex), doc.pageCount - 1)
    cachedSnapshotImage = doc.page(at: idx)?.thumbnail(
      of: NSSize(width: 1120, height: 1584),
      for: .mediaBox
    )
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

    let path = url.path(percentEncoded: false)
    let ok = path.withCString { ulc_export_zip(handle, $0) }
    if ok {
      exportBannerIsError = false
      exportBannerMessage = "Archive Overleaf exportée : \(url.lastPathComponent)"
      exportBannerPath = path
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

    let target = url.appending(path: suggestedSlug(), directoryHint: .isDirectory)
    let targetPath = target.path(percentEncoded: false)
    let ok = targetPath.withCString { ulc_export_dir(handle, $0) }
    if ok {
      exportBannerIsError = false
      exportBannerMessage = "Projet LaTeX exporté dans \(target.lastPathComponent)/"
      exportBannerPath = targetPath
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
      let dstPath = url.path(percentEncoded: false)
      let ok = compiledPDFPath.withCString { src in
        dstPath.withCString { dst in
          ulc_copy_file(src, dst)
        }
      }
      if ok {
        exportBannerIsError = false
        exportBannerMessage = "PDF enregistré : \(url.lastPathComponent)"
        exportBannerPath = dstPath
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
