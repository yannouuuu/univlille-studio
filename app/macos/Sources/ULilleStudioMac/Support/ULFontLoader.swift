import CoreText
import Foundation

enum ULFontLoader {
  @MainActor
  private static var registered = false

  @MainActor
  static func registerBundledFonts(assetsRoot: String) {
    guard !registered, !assetsRoot.isEmpty else { return }
    let rootURL = URL(filePath: assetsRoot, directoryHint: .isDirectory)
    let relativePaths = [
      "fonts/Marianne/fontes desktop/Marianne-Bold.otf",
      "fonts/Marianne/fontes desktop/Marianne-Regular.otf",
      "fonts/Spectral/Spectral-Regular.ttf",
    ]
    for relPath in relativePaths {
      let url = rootURL.appending(path: relPath)
      if FileManager.default.fileExists(atPath: url.path(percentEncoded: false)) {
        CTFontManagerRegisterFontsForURL(url as CFURL, .process, nil)
      }
    }
    registered = true
  }
}
