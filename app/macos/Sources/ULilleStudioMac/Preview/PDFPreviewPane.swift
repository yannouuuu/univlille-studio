import AppKit
import PDFKit
import SwiftUI

struct PDFPreviewPane: View {
  @Bindable var model: ProjectModel
  @Environment(\.accessibilityReduceMotion) private var reduceMotion

  var body: some View {
    ZStack {
      Color(nsColor: .underPageBackgroundColor)
        .ignoresSafeArea()

      Group {
        if let doc = model.pdfDocument, doc.pageCount > 0 {
          if model.snapshotRasterMode, let img = model.cachedSnapshotImage {
            Image(nsImage: img)
              .resizable()
              .aspectRatio(contentMode: .fit)
              .clipShape(.rect(cornerRadius: 4))
              .shadow(color: .black.opacity(0.16), radius: 18, y: 8)
              .padding(28)
          } else {
            NativePDFKitView(
              document: doc,
              pageIndex: $model.currentPageIndex,
              zoomScale: $model.zoomScale,
              fitToWidth: $model.fitToWidth
            )
          }
        } else {
          SyntheticSheetPreview(model: model)
            .padding(32)
        }
      }
      .scaleEffect(model.isUpdatingPreview && !reduceMotion ? 0.992 : 1.0)
      .opacity(model.isUpdatingPreview ? 0.92 : 1.0)
      .animation(reduceMotion ? nil : .smooth(duration: 0.28), value: model.isUpdatingPreview)
      .animation(reduceMotion ? nil : .smooth(duration: 0.28), value: model.previewRevision)

      PreviewShimmerOverlay(isActive: model.isUpdatingPreview)
    }
    .safeAreaInset(edge: .bottom, spacing: 0) {
      StatusCapsuleView(model: model)
    }
  }
}
