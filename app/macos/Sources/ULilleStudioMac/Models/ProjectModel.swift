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
  var pngExportMode: PNGExportMode = .singleLongPage

  // Integrated dynamic editor selections
  var selectedSlideIndex: Int = 0
  var selectedChapterIndex: Int = 0
  var selectedAgendaIndex: Int = 0

  // Protection & structure preferences
  var protectAutoToc: Bool {
    didSet {
      UserDefaults.standard.set(protectAutoToc, forKey: "ulille.protectAutoToc")
      if protectAutoToc {
        enforceProtectedAutoToc()
      }
    }
  }
  var allowAdvancedMetadata: Bool {
    didSet {
      UserDefaults.standard.set(allowAdvancedMetadata, forKey: "ulille.allowAdvancedMetadata")
    }
  }
  var allowExpertStyleSync: Bool {
    didSet {
      UserDefaults.standard.set(allowExpertStyleSync, forKey: "ulille.allowExpertStyleSync")
    }
  }

  // Expert LaTeX mode
  var isExpertMode: Bool = false
  var expertLatexSource: String = ""
  var expertHasCustomEdits: Bool = false
  var expertTocWarning: Bool = false
  private var isUpdatingExpertSource = false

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
    let defaults = UserDefaults.standard
    self.protectAutoToc = (defaults.object(forKey: "ulille.protectAutoToc") as? Bool) ?? true
    self.allowAdvancedMetadata = (defaults.object(forKey: "ulille.allowAdvancedMetadata") as? Bool) ?? false
    self.allowExpertStyleSync = (defaults.object(forKey: "ulille.allowExpertStyleSync") as? Bool) ?? true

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
    if protectAutoToc {
      enforceProtectedAutoToc(triggerCompile: false)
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
    clampSelections()
    if !isExpertMode {
      expertHasCustomEdits = false
    }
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
    selectedSlideIndex = 0
    selectedChapterIndex = 0
    selectedAgendaIndex = 0
    expertHasCustomEdits = false
    expertTocWarning = false
    commitChanges(recompile: false)
    ulc_reset_content(handle, next.cIndex, language.cIndex)
    reloadFromC()
    if protectAutoToc {
      enforceProtectedAutoToc(triggerCompile: false)
    }
    if isExpertMode {
      regenerateExpertLatex()
      return
    }
    schedulePersist()
    scheduleCompile(fast: true)
  }

  func selectLanguage(_ next: LanguageChoice) {
    guard next != language else { return }
    state.language = next.rawValue
    commitChanges(recompile: false)
    ulc_reset_content(handle, docType.cIndex, next.cIndex)
    reloadFromC()
    if protectAutoToc {
      enforceProtectedAutoToc(triggerCompile: false)
    }
    if isExpertMode {
      regenerateExpertLatex()
      return
    }
    schedulePersist()
    scheduleCompile(fast: true)
  }

  func applyPreset(_ preset: PresetChoice) {
    ulc_apply_preset(handle, preset.cIndex)
    reloadFromC()
    if isExpertMode {
      regenerateExpertLatex()
      return
    }
    schedulePersist()
    scheduleCompile(fast: true)
  }

  func resetCurrentContent() {
    ulc_reset_content(handle, docType.cIndex, language.cIndex)
    ulc_apply_preset(handle, PresetChoice.institutionnel.cIndex)
    reloadFromC()
    if protectAutoToc {
      enforceProtectedAutoToc(triggerCompile: false)
    }
    if isExpertMode {
      regenerateExpertLatex()
      return
    }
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

  // MARK: - Collection Mutations & Dynamic Selection

  func clampSelections() {
    if state.rapport.sections.isEmpty {
      selectedChapterIndex = 0
    } else {
      selectedChapterIndex = min(max(0, selectedChapterIndex), state.rapport.sections.count - 1)
    }
    if state.compte_rendu.sections.isEmpty {
      selectedAgendaIndex = 0
    } else {
      selectedAgendaIndex = min(max(0, selectedAgendaIndex), state.compte_rendu.sections.count - 1)
    }
    if state.presentation.slides.isEmpty {
      selectedSlideIndex = 0
    } else {
      selectedSlideIndex = min(max(0, selectedSlideIndex), state.presentation.slides.count - 1)
    }
  }

  func addReportSection() {
    state.rapport.sections.append(
      SectionItemDTO(title: "Nouveau chapitre", body: "Rédigez le contenu ici.")
    )
    selectedChapterIndex = max(0, state.rapport.sections.count - 1)
    commitChanges(fast: true)
  }

  func removeReportSection(id: UUID) {
    guard state.rapport.sections.count > 1 else { return }
    state.rapport.sections.removeAll { $0.id == id }
    clampSelections()
    commitChanges(fast: true)
  }

  func moveReportSection(at index: Int, offset: Int) {
    let target = index + offset
    guard state.rapport.sections.indices.contains(index),
          state.rapport.sections.indices.contains(target) else { return }
    state.rapport.sections.swapAt(index, target)
    selectedChapterIndex = target
    commitChanges(fast: true)
  }

  func reorderReportSection(draggedID: UUID, to targetID: UUID) {
    guard draggedID != targetID,
          let from = state.rapport.sections.firstIndex(where: { $0.id == draggedID }),
          let to = state.rapport.sections.firstIndex(where: { $0.id == targetID }) else { return }
    state.rapport.sections.move(fromOffsets: IndexSet(integer: from), toOffset: to > from ? to + 1 : to)
    selectedChapterIndex = to
    commitChanges(fast: true)
  }

  func addParticipant() {
    state.compte_rendu.participants.append(
      ParticipantItemDTO(name: "Nouvelle personne", role: "Fonction", present: true)
    )
    commitChanges(fast: true)
  }

  func removeParticipant(id: UUID) {
    state.compte_rendu.participants.removeAll { $0.id == id }
    commitChanges(fast: true)
  }

  func addCompteRenduSection() {
    state.compte_rendu.sections.append(
      SectionItemDTO(title: "Nouveau point", body: "Décisions et prochaines étapes.")
    )
    selectedAgendaIndex = max(0, state.compte_rendu.sections.count - 1)
    commitChanges(fast: true)
  }

  func removeCompteRenduSection(id: UUID) {
    guard state.compte_rendu.sections.count > 1 else { return }
    state.compte_rendu.sections.removeAll { $0.id == id }
    clampSelections()
    commitChanges(fast: true)
  }

  func moveCompteRenduSection(at index: Int, offset: Int) {
    let target = index + offset
    guard state.compte_rendu.sections.indices.contains(index),
          state.compte_rendu.sections.indices.contains(target) else { return }
    state.compte_rendu.sections.swapAt(index, target)
    selectedAgendaIndex = target
    commitChanges(fast: true)
  }

  func reorderCompteRenduSection(draggedID: UUID, to targetID: UUID) {
    guard draggedID != targetID,
          let from = state.compte_rendu.sections.firstIndex(where: { $0.id == draggedID }),
          let to = state.compte_rendu.sections.firstIndex(where: { $0.id == targetID }) else { return }
    state.compte_rendu.sections.move(fromOffsets: IndexSet(integer: from), toOffset: to > from ? to + 1 : to)
    selectedAgendaIndex = to
    commitChanges(fast: true)
  }

  func addSlide() {
    let currentSection = state.presentation.slides.indices.contains(selectedSlideIndex)
      ? state.presentation.slides[selectedSlideIndex].section
      : "Section"
    state.presentation.slides.append(
      SlideItemDTO(
        section: currentSection.isEmpty ? "Section" : currentSection,
        title: "Nouvelle diapositive",
        subtitle: "",
        body: "- Point clé 1\n- Point clé 2",
        alert_text: "",
        block_title: "",
        block_body: ""
      )
    )
    selectedSlideIndex = max(0, state.presentation.slides.count - 1)
    commitChanges(fast: true)
  }

  func duplicateSlide(at index: Int) {
    guard state.presentation.slides.indices.contains(index) else { return }
    let src = state.presentation.slides[index]
    let copy = SlideItemDTO(
      section: src.section,
      title: "\(src.title) (copie)",
      subtitle: src.subtitle,
      body: src.body,
      alert_text: src.alert_text,
      block_title: src.block_title,
      block_body: src.block_body
    )
    state.presentation.slides.insert(copy, at: index + 1)
    selectedSlideIndex = index + 1
    commitChanges(fast: true)
  }

  func removeSlide(id: UUID) {
    guard state.presentation.slides.count > 1 else { return }
    state.presentation.slides.removeAll { $0.id == id }
    clampSelections()
    commitChanges(fast: true)
  }

  func moveSlide(at index: Int, offset: Int) {
    let target = index + offset
    guard state.presentation.slides.indices.contains(index),
          state.presentation.slides.indices.contains(target) else { return }
    state.presentation.slides.swapAt(index, target)
    selectedSlideIndex = target
    commitChanges(fast: true)
  }

  func reorderSlide(draggedID: UUID, to targetID: UUID) {
    guard draggedID != targetID,
          let from = state.presentation.slides.firstIndex(where: { $0.id == draggedID }),
          let to = state.presentation.slides.firstIndex(where: { $0.id == targetID }) else { return }
    state.presentation.slides.move(fromOffsets: IndexSet(integer: from), toOffset: to > from ? to + 1 : to)
    selectedSlideIndex = to
    commitChanges(fast: true)
  }

  // MARK: - Protection & Expert LaTeX Mode

  func enforceProtectedAutoToc(triggerCompile: Bool = true) {
    var changed = false
    if !state.rapport.toc {
      state.rapport.toc = true
      changed = true
    }
    if !state.compte_rendu.toc {
      state.compte_rendu.toc = true
      changed = true
    }
    if !state.presentation.toc_sections {
      state.presentation.toc_sections = true
      changed = true
    }
    if changed {
      commitChanges(recompile: triggerCompile, fast: true)
    }
    if isExpertMode {
      expertTocWarning = !LatexStyleParser.hasProtectedToc(in: expertLatexSource, docType: docType)
    }
  }

  func generateMainTexString() -> String {
    guard let raw = ulc_generate_main_tex(handle) else { return "" }
    defer { ulc_free_string(raw) }
    return String(cString: raw)
  }

  func toggleExpertMode() {
    if isExpertMode {
      isExpertMode = false
    } else {
      if !expertHasCustomEdits || expertLatexSource.isEmpty {
        isUpdatingExpertSource = true
        expertLatexSource = generateMainTexString()
        isUpdatingExpertSource = false
      }
      expertTocWarning = protectAutoToc && !LatexStyleParser.hasProtectedToc(in: expertLatexSource, docType: docType)
      isExpertMode = true
    }
  }

  func regenerateExpertLatex() {
    expertHasCustomEdits = false
    expertTocWarning = false
    isUpdatingExpertSource = true
    expertLatexSource = generateMainTexString()
    isUpdatingExpertSource = false
    scheduleCompile(immediate: true)
  }

  func restoreExpertToc() {
    let restored = LatexStyleParser.restoreProtectedToc(in: expertLatexSource, docType: docType)
    expertLatexSource = restored
    expertTocWarning = false
    scheduleCompile(fast: true)
  }

  func handleExpertLatexChange() {
    guard !isUpdatingExpertSource else { return }
    expertHasCustomEdits = true
    expertTocWarning = protectAutoToc && !LatexStyleParser.hasProtectedToc(in: expertLatexSource, docType: docType)

    if allowExpertStyleSync {
      var parsedStyle = state.style
      if LatexStyleParser.apply(from: expertLatexSource, into: &parsedStyle) {
        isSyncingFromC = true
        state.style = parsedStyle
        lastSyncedState.style = parsedStyle
        isSyncingFromC = false
        syncStyleOnlyToC()
      }
    }

    scheduleCompile(fast: true)
  }

  private func syncStyleOnlyToC() {
    var copy = state
    copy.validation = nil
    guard let data = try? JSONEncoder().encode(copy),
          let json = String(data: data, encoding: .utf8) else {
      return
    }
    _ = json.withCString { cstr in
      ulc_set_state_json(handle, cstr)
    }
    lastSyncedState = state
    schedulePersist()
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

    let result: CompileResult
    if isExpertMode && expertHasCustomEdits {
      result = await compiler.compileCustomTex(expertLatexSource, useLuaLaTeX: false)
    } else {
      result = await compiler.compile(useLuaLaTeX: false)
    }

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

  func exportHTMLInteractive() {
    let panel = NSSavePanel()
    panel.allowedContentTypes = [UTType.html]
    panel.nameFieldStringValue = "\(suggestedSlug()).html"
    panel.prompt = "Exporter HTML"
    guard panel.runModal() == .OK, let url = panel.url else { return }

    let html = HTMLExporter.renderHTML(state: state)
    do {
      try html.write(to: url, atomically: true, encoding: .utf8)
      exportBannerIsError = false
      exportBannerMessage = "Document HTML exporté : \(url.lastPathComponent)"
      exportBannerPath = url.path(percentEncoded: false)
    } catch {
      exportBannerIsError = true
      exportBannerMessage = "Impossible d'écrire le fichier HTML."
      exportBannerPath = nil
    }
  }

  func exportPNGInteractive() {
    let isZip = pngExportMode == .zipArchive
    let panel = NSSavePanel()
    panel.allowedContentTypes = [isZip ? UTType.zip : UTType.png]
    panel.nameFieldStringValue = isZip ? "\(suggestedSlug())-pages-png.zip" : "\(suggestedSlug()).png"
    panel.prompt = isZip ? "Exporter PNG (ZIP)" : "Exporter PNG"
    guard panel.runModal() == .OK, let url = panel.url else { return }

    let slug = suggestedSlug()
    Task {
      if pdfDocument == nil {
        await runCompileNow()
      }
      guard let doc = pdfDocument, doc.pageCount > 0 else {
        exportBannerIsError = true
        exportBannerMessage = "Compilation PDF requise pour l'export PNG."
        exportBannerPath = nil
        return
      }
      do {
        if isZip {
          try PNGExporter.exportPagesZIP(from: doc, slug: slug, to: url)
          exportBannerMessage = "Images PNG (\(doc.pageCount) pages) exportées : \(url.lastPathComponent)"
        } else {
          try PNGExporter.exportSingleLongPNG(from: doc, to: url)
          exportBannerMessage = "Image PNG complète exportée : \(url.lastPathComponent)"
        }
        exportBannerIsError = false
        exportBannerPath = url.path(percentEncoded: false)
      } catch {
        exportBannerIsError = true
        exportBannerMessage = "Impossible d'exporter en PNG."
        exportBannerPath = nil
      }
    }
  }

  func copyMainTexToClipboard() {
    let tex = (isExpertMode && expertHasCustomEdits) ? expertLatexSource : generateMainTexString()
    guard !tex.isEmpty else { return }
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
