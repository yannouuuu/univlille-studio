import AppKit
import SwiftUI

@main
struct ULilleStudioApp: App {
  @State private var model: ProjectModel

  init() {
    let args = CommandLine.arguments
    var assetsOverride: String?
    var captureDir: String?
    var i = 1
    while i < args.count {
      if args[i] == "--assets", i + 1 < args.count {
        assetsOverride = args[i + 1]
        i += 2
      } else if args[i] == "--capture-demo", i + 1 < args.count {
        captureDir = args[i + 1]
        i += 2
      } else {
        i += 1
      }
    }

    if let captureDir {
      let m = ProjectModel(assetsOverride: assetsOverride, restorePersisted: false)
      m.snapshotRasterMode = true
      Self.runDemoCaptureAndExit(model: m, outDir: captureDir)
    }

    _model = State(initialValue: ProjectModel(assetsOverride: assetsOverride, restorePersisted: true))
  }

  var body: some Scene {
    WindowGroup("ULille Studio") {
      ContentView(model: model)
        .frame(minWidth: 1020, minHeight: 680)
    }
    .windowStyle(.titleBar)
    .windowToolbarStyle(.unified)
    .defaultSize(width: 1280, height: 800)
    .commands {
      CommandGroup(replacing: .newItem) {}
      CommandGroup(replacing: .appSettings) {
        Button("Paramètres…", action: model.openSettingsSheet)
          .keyboardShortcut(",", modifiers: .command)
      }
      CommandMenu("Navigation") {
        Button("1. Gabarit") { model.goToStep(.document) }
          .keyboardShortcut("1", modifiers: .command)
        Button("2. Style") { model.goToStep(.style) }
          .keyboardShortcut("2", modifiers: .command)
        Button("3. Contenu") { model.goToStep(.content) }
          .keyboardShortcut("3", modifiers: .command)
        Button("4. Export") { model.goToStep(.export) }
          .keyboardShortcut("4", modifiers: .command)
        Divider()
        Button(
          model.isExpertMode ? "Quitter le mode Expert" : "Mode Expert LaTeX",
          action: model.toggleExpertMode
        )
        .keyboardShortcut("e", modifiers: [.command, .option])
        Button("Recompiler le PDF", action: model.recompileNow)
          .keyboardShortcut("r", modifiers: .command)
        Button("Exporter en PDF", action: model.exportPDFInteractive)
          .keyboardShortcut("e", modifiers: .command)
        Button("Basculer clair / sombre", action: model.toggleDarkMode)
          .keyboardShortcut("d", modifiers: [.command, .shift])
      }
    }
  }

  @MainActor
  private static func runDemoCaptureAndExit(model: ProjectModel, outDir: String) -> Never {
    let app = NSApplication.shared
    app.setActivationPolicy(.accessory)

    let outURL = URL(filePath: outDir, directoryHint: .isDirectory)
    do {
      try FileManager.default.createDirectory(at: outURL, withIntermediateDirectories: true)
    } catch {
      fputs("ULilleStudio: failed to create capture directory \(outDir): \(error)\n", stderr)
    }

    let rect = NSRect(x: 0, y: 0, width: 1280, height: 800)
    let win = NSWindow(
      contentRect: rect,
      styleMask: [.titled, .closable, .miniaturizable, .resizable, .fullSizeContentView],
      backing: .buffered,
      defer: false
    )
    win.title = "ULille Studio"
    win.toolbarStyle = .unified

    let rootView = ContentView(model: model)
      .frame(width: 1280, height: 800)
    let hosting = NSHostingView(rootView: rootView)
    hosting.frame = rect
    hosting.wantsLayer = true
    win.contentView = hosting
    win.orderFront(nil)

    func pump(_ seconds: TimeInterval) {
      let deadline = Date.now.addingTimeInterval(seconds)
      while Date.now < deadline {
        RunLoop.current.run(mode: .default, before: Date.now.addingTimeInterval(0.02))
      }
    }

    func snap(_ name: String) {
      let targetView = win.contentView?.superview ?? hosting
      targetView.layoutSubtreeIfNeeded()
      pump(0.3)
      let bounds = targetView.bounds
      let scale = win.backingScaleFactor > 0 ? win.backingScaleFactor : 2.0
      let pw = Int(bounds.width * scale)
      let ph = Int(bounds.height * scale)
      guard let rep = NSBitmapImageRep(
        bitmapDataPlanes: nil,
        pixelsWide: pw,
        pixelsHigh: ph,
        bitsPerSample: 8,
        samplesPerPixel: 4,
        hasAlpha: true,
        isPlanar: false,
        colorSpaceName: .deviceRGB,
        bytesPerRow: pw * 4,
        bitsPerPixel: 32
      ), let ctx = NSGraphicsContext(bitmapImageRep: rep) else { return }

      NSGraphicsContext.saveGraphicsState()
      NSGraphicsContext.current = ctx
      ctx.cgContext.scaleBy(x: scale, y: scale)
      if let layer = targetView.layer {
        layer.render(in: ctx.cgContext)
      } else {
        targetView.cacheDisplay(in: bounds, to: rep)
      }
      NSGraphicsContext.restoreGraphicsState()

      if let png = rep.representation(using: .png, properties: [:]) {
        let destURL = outURL.appending(path: "\(name).png")
        do {
          try png.write(to: destURL)
          print("macOS Snapshot: \(destURL.path(percentEncoded: false))")
        } catch {
          fputs("ULilleStudio: failed to write PNG \(destURL.path(percentEncoded: false)): \(error)\n", stderr)
        }
      }
    }

    let compileTask = Task { await model.runCompileNow() }
    let deadline = Date.now.addingTimeInterval(20.0)
    while !compileTask.isCancelled && (model.compileState == .idle || model.compileState == .compiling) {
      if Date.now > deadline { break }
      RunLoop.current.run(mode: .default, before: Date.now.addingTimeInterval(0.05))
    }
    pump(0.4)

    win.appearance = NSAppearance(named: .aqua)
    hosting.appearance = win.appearance
    model.state.ui.dark_mode = false
    model.goToStep(.document)
    snap("macos-document-pdf")

    model.goToStep(.style)
    snap("macos-style")

    model.goToStep(.content)
    snap("macos-content")

    model.goToStep(.export)
    snap("macos-export")

    win.appearance = NSAppearance(named: .darkAqua)
    hosting.appearance = win.appearance
    model.state.ui.dark_mode = true
    model.goToStep(.style)
    snap("macos-dark-style")

    exit(0)
  }
}
