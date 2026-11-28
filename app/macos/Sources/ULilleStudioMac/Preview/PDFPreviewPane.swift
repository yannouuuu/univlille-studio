import AppKit
import PDFKit
import SwiftUI

struct PDFPreviewPane: View {
  @Bindable var model: ProjectModel

  var body: some View {
    ZStack {
      Color(nsColor: .underPageBackgroundColor)
        .ignoresSafeArea()

      if let doc = model.pdfDocument, doc.pageCount > 0 {
        if model.snapshotRasterMode, let img = model.cachedSnapshotImage {
          Image(nsImage: img)
            .resizable()
            .aspectRatio(contentMode: .fit)
            .clipShape(.rect(cornerRadius: 4, style: .continuous))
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
    .safeAreaInset(edge: .bottom, spacing: 0) {
      StatusCapsuleView(model: model)
    }
  }
}
