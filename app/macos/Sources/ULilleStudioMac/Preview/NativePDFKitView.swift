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

    context.coordinator.suppressNotifications = true
    view.document = document

    if document.pageCount > 0 {
      let targetIdx = min(max(0, pageIndex), document.pageCount - 1)
      if let targetPage = document.page(at: targetIdx) {
        view.go(to: targetPage)
      }
    }

    let coordinator = context.coordinator
    Task { @MainActor [weak coordinator] in
      coordinator?.suppressNotifications = false
    }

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
    let documentChanged = view.document !== document

    if documentChanged {
      let scrollView = view.subviews.first(where: { $0 is NSScrollView }) as? NSScrollView
      let savedOrigin = scrollView?.contentView.bounds.origin
      let activeIdx: Int? = view.document.flatMap { oldDoc in
        guard let cur = view.currentPage else { return nil }
        let idx = oldDoc.index(for: cur)
        return idx == NSNotFound ? nil : idx
      }

      let count = document.pageCount
      let targetIdx = count > 0 ? min(max(0, activeIdx ?? pageIndex), count - 1) : 0

      context.coordinator.suppressNotifications = true
      view.document = document
      view.autoScales = fitToWidth
      if !fitToWidth {
        view.scaleFactor = CGFloat(zoomScale)
      }
      if count > 0, let targetPage = document.page(at: targetIdx) {
        view.go(to: targetPage)
      }
      view.layoutSubtreeIfNeeded()

      if let scrollView, let savedOrigin, let docView = scrollView.documentView {
        let clipBounds = scrollView.contentView.bounds
        let maxX = max(0, docView.bounds.width - clipBounds.width)
        let maxY = max(0, docView.bounds.height - clipBounds.height)
        let clampedOrigin = NSPoint(
          x: min(max(0, savedOrigin.x), maxX),
          y: min(max(0, savedOrigin.y), maxY)
        )
        scrollView.contentView.scroll(to: clampedOrigin)
        scrollView.reflectScrolledClipView(scrollView.contentView)
      }

      if targetIdx != pageIndex {
        Task { @MainActor [weak coordinator = context.coordinator] in
          coordinator?.parent.pageIndex = targetIdx
        }
      }

      let coordinator = context.coordinator
      Task { @MainActor [weak coordinator] in
        coordinator?.suppressNotifications = false
      }
      return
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
      context.coordinator.suppressNotifications = true
      view.go(to: target)
      let coordinator = context.coordinator
      Task { @MainActor [weak coordinator] in
        coordinator?.suppressNotifications = false
      }
    }
  }

  static func dismantleNSView(_ nsView: PDFView, coordinator: Coordinator) {
    NotificationCenter.default.removeObserver(coordinator, name: .PDFViewPageChanged, object: nsView)
  }

  @MainActor
  final class Coordinator: NSObject {
    var parent: NativePDFKitView
    var suppressNotifications = false

    init(_ parent: NativePDFKitView) {
      self.parent = parent
    }

    deinit {
      NotificationCenter.default.removeObserver(self)
    }

    @objc func pageChanged(_ note: Notification) {
      guard !suppressNotifications,
            let view = note.object as? PDFView,
            let doc = view.document,
            let current = view.currentPage else { return }
      let idx = doc.index(for: current)
      if idx != NSNotFound, idx != parent.pageIndex {
        Task { @MainActor [weak self] in
          guard let self, !self.suppressNotifications else { return }
          self.parent.pageIndex = idx
        }
      }
    }
  }
}
