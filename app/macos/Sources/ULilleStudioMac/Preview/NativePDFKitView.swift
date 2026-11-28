import AppKit
import PDFKit
import SwiftUI

struct NativePDFKitView: NSViewRepresentable {
  let document: PDFDocument
  @Binding var pageIndex: Int
  @Binding var zoomScale: Double
  @Binding var fitToWidth: Bool

  func makeCoordinator() -> Coordinator {
    Coordinator(self)
  }

  func makeNSView(context: Context) -> PDFView {
    let view = PDFView()
    view.displaysPageBreaks = true
    view.displayMode = .singlePageContinuous
    view.displayDirection = .vertical
    view.displaysAsBook = false
    view.backgroundColor = .clear
    view.autoScales = fitToWidth
    view.document = document

    NotificationCenter.default.addObserver(
      context.coordinator,
      selector: #selector(Coordinator.pageChanged(_:)),
      name: .PDFViewPageChanged,
      object: view
    )
    return view
  }

  func updateNSView(_ view: PDFView, context: Context) {
    context.coordinator.parent = self
    if view.document !== document {
      view.document = document
    }
    if view.autoScales != fitToWidth {
      view.autoScales = fitToWidth
    }
    let scale = CGFloat(zoomScale)
    if !fitToWidth, abs(view.scaleFactor - scale) > 0.02 {
      view.scaleFactor = scale
    }
    if let doc = view.document,
       pageIndex >= 0,
       pageIndex < doc.pageCount,
       let target = doc.page(at: pageIndex),
       view.currentPage != target {
      context.coordinator.ignoreNextNotification = true
      view.go(to: target)
      context.coordinator.ignoreNextNotification = false
    }
  }

  static func dismantleNSView(_ nsView: PDFView, coordinator: Coordinator) {
    NotificationCenter.default.removeObserver(coordinator, name: .PDFViewPageChanged, object: nsView)
  }

  @MainActor
  final class Coordinator: NSObject {
    var parent: NativePDFKitView
    var ignoreNextNotification = false

    init(_ parent: NativePDFKitView) {
      self.parent = parent
    }

    deinit {
      NotificationCenter.default.removeObserver(self)
    }

    @objc func pageChanged(_ note: Notification) {
      guard !ignoreNextNotification,
            let view = note.object as? PDFView,
            let doc = view.document,
            let current = view.currentPage else { return }
      let idx = doc.index(for: current)
      if idx != NSNotFound, idx != parent.pageIndex {
        Task { @MainActor [weak self] in
          self?.parent.pageIndex = idx
        }
      }
    }
  }
}
