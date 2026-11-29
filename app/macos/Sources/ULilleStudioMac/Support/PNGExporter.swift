import AppKit
import Foundation
import PDFKit

enum PNGExporter {
  enum ExportError: Error {
    case emptyDocument
    case graphicsContextFailed
    case encodingFailed
    case zipFailed
  }

  static func exportSingleLongPNG(from document: PDFDocument, to url: URL) throws {
    let count = document.pageCount
    guard count > 0 else { throw ExportError.emptyDocument }

    let targetWidth = 1600.0
    let gap = 24.0
    var pageSizes: [CGSize] = []
    var totalHeight = 0.0

    for i in 0..<count {
      guard let page = document.page(at: i) else { continue }
      let box = page.bounds(for: .mediaBox)
      let scale = box.width > 0 ? targetWidth / box.width : 1.0
      let h = max(1, (box.height * scale).rounded())
      pageSizes.append(CGSize(width: targetWidth, height: h))
      totalHeight += h
      if i + 1 < count {
        totalHeight += gap
      }
    }

    guard !pageSizes.isEmpty, totalHeight > 0 else { throw ExportError.emptyDocument }

    let intW = Int(targetWidth)
    let intH = Int(totalHeight.rounded())
    guard let rep = NSBitmapImageRep(
      bitmapDataPlanes: nil,
      pixelsWide: intW,
      pixelsHigh: intH,
      bitsPerSample: 8,
      samplesPerPixel: 4,
      hasAlpha: true,
      isPlanar: false,
      colorSpaceName: .deviceRGB,
      bytesPerRow: intW * 4,
      bitsPerPixel: 32
    ), let nsCtx = NSGraphicsContext(bitmapImageRep: rep) else {
      throw ExportError.graphicsContextFailed
    }

    let cg = nsCtx.cgContext
    cg.setFillColor(NSColor.underPageBackgroundColor.cgColor)
    cg.fill(CGRect(x: 0, y: 0, width: intW, height: intH))

    var cursorTop = Double(intH)
    var pageIdx = 0
    for i in 0..<count {
      guard let page = document.page(at: i), pageIdx < pageSizes.count else { continue }
      let sz = pageSizes[pageIdx]
      pageIdx += 1
      cursorTop -= sz.height

      let box = page.bounds(for: .mediaBox)
      let scale = box.width > 0 ? sz.width / box.width : 1.0

      cg.saveGState()
      cg.setFillColor(NSColor.white.cgColor)
      cg.fill(CGRect(x: 0, y: cursorTop, width: sz.width, height: sz.height))
      cg.translateBy(x: 0, y: cursorTop)
      cg.scaleBy(x: scale, y: scale)
      cg.translateBy(x: -box.origin.x, y: -box.origin.y)
      page.draw(with: .mediaBox, to: cg)
      cg.restoreGState()

      cursorTop -= gap
    }

    guard let png = rep.representation(using: .png, properties: [:]) else {
      throw ExportError.encodingFailed
    }
    try png.write(to: url)
  }

  static func exportPagesZIP(from document: PDFDocument, slug: String, to zipURL: URL) throws {
    let count = document.pageCount
    guard count > 0 else { throw ExportError.emptyDocument }

    let fm = FileManager.default
    let tempDir = fm.temporaryDirectory.appending(path: "ulille-png-\(UUID().uuidString)", directoryHint: .isDirectory)
    try fm.createDirectory(at: tempDir, withIntermediateDirectories: true)
    defer { try? fm.removeItem(at: tempDir) }

    for i in 0..<count {
      guard let page = document.page(at: i) else { continue }
      let data = try renderPagePNG(page: page, targetWidth: 1600)
      let idxStr = String(i + 1)
      let padded = idxStr.count == 1 ? "0\(idxStr)" : idxStr
      let fileURL = tempDir.appending(path: "\(slug)-page-\(padded).png")
      try data.write(to: fileURL)
    }

    if fm.fileExists(atPath: zipURL.path(percentEncoded: false)) {
      try? fm.removeItem(at: zipURL)
    }

    let proc = Process()
    proc.executableURL = URL(filePath: "/usr/bin/ditto")
    proc.arguments = [
      "-c", "-k", "--norsrc",
      tempDir.path(percentEncoded: false),
      zipURL.path(percentEncoded: false),
    ]
    try proc.run()
    proc.waitUntilExit()
    guard proc.terminationStatus == 0 else {
      throw ExportError.zipFailed
    }
  }

  private static func renderPagePNG(page: PDFPage, targetWidth: Double) throws -> Data {
    let box = page.bounds(for: .mediaBox)
    let scale = box.width > 0 ? targetWidth / box.width : 1.0
    let intW = Int(targetWidth)
    let intH = max(1, Int((box.height * scale).rounded()))

    guard let rep = NSBitmapImageRep(
      bitmapDataPlanes: nil,
      pixelsWide: intW,
      pixelsHigh: intH,
      bitsPerSample: 8,
      samplesPerPixel: 4,
      hasAlpha: true,
      isPlanar: false,
      colorSpaceName: .deviceRGB,
      bytesPerRow: intW * 4,
      bitsPerPixel: 32
    ), let nsCtx = NSGraphicsContext(bitmapImageRep: rep) else {
      throw ExportError.graphicsContextFailed
    }

    let cg = nsCtx.cgContext
    cg.setFillColor(NSColor.white.cgColor)
    cg.fill(CGRect(x: 0, y: 0, width: intW, height: intH))
    cg.scaleBy(x: scale, y: scale)
    cg.translateBy(x: -box.origin.x, y: -box.origin.y)
    page.draw(with: .mediaBox, to: cg)

    guard let png = rep.representation(using: .png, properties: [:]) else {
      throw ExportError.encodingFailed
    }
    return png
  }
}
