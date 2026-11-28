import AppKit
import PDFKit
import SwiftUI

struct PDFPreviewPane: View {
  @Bindable var model: ProjectModel

  var body: some View {
    ZStack(alignment: .bottom) {
      Color(nsColor: .underPageBackgroundColor)
        .ignoresSafeArea()

      if let doc = model.pdfDocument, doc.pageCount > 0 {
        if model.snapshotRasterMode,
           let page = doc.page(at: min(max(0, model.currentPageIndex), doc.pageCount - 1)) {
          let img = page.thumbnail(of: NSSize(width: 1120, height: 1584), for: .mediaBox)
          Image(nsImage: img)
            .resizable()
            .aspectRatio(contentMode: .fit)
            .clipShape(RoundedRectangle(cornerRadius: 4, style: .continuous))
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

      if case .compiling = model.compileState {
        statusCapsule {
          HStack(spacing: 8) {
            ProgressView().controlSize(.small)
            Text("Compilation LaTeX…")
              .font(.caption.weight(.medium))
          }
        }
      } else if case let .error(summary) = model.compileState {
        statusCapsule {
          Button {
            model.showLogSheet = true
          } label: {
            HStack(spacing: 6) {
              Image(systemName: "exclamationmark.triangle.fill")
                .foregroundStyle(.red)
              Text(summary)
                .font(.caption.weight(.medium))
                .lineLimit(1)
              Text("Journal")
                .font(.caption.weight(.semibold))
                .foregroundStyle(ULBrand.indigo)
            }
          }
          .buttonStyle(.plain)
        }
      }
    }
  }

  private func statusCapsule<Content: View>(@ViewBuilder content: () -> Content) -> some View {
    ULGlassContainer(spacing: 8) {
      content()
        .padding(.horizontal, 14)
        .padding(.vertical, 8)
        .ulGlassCapsule(interactive: true)
        .shadow(color: .black.opacity(0.14), radius: 12, y: 5)
    }
    .padding(.bottom, 18)
  }
}

private struct NativePDFKitView: NSViewRepresentable {
  let document: PDFDocument
  @Binding var pageIndex: Int
  @Binding var zoomScale: CGFloat
  @Binding var fitToWidth: Bool

  func makeCoordinator() -> Coordinator {
    Coordinator(self)
  }

  func makeNSView(context: Context) -> PDFView {
    let v = PDFView()
    v.displaysPageBreaks = true
    v.displayMode = .singlePageContinuous
    v.displayDirection = .vertical
    v.displaysAsBook = false
    v.backgroundColor = .clear
    v.autoScales = fitToWidth
    v.document = document

    NotificationCenter.default.addObserver(
      context.coordinator,
      selector: #selector(Coordinator.pageChanged(_:)),
      name: .PDFViewPageChanged,
      object: v
    )
    return v
  }

  func updateNSView(_ v: PDFView, context: Context) {
    context.coordinator.parent = self
    if v.document !== document {
      v.document = document
    }
    if v.autoScales != fitToWidth {
      v.autoScales = fitToWidth
    }
    if !fitToWidth && abs(v.scaleFactor - zoomScale) > 0.02 {
      v.scaleFactor = zoomScale
    }
    if let doc = v.document, pageIndex >= 0, pageIndex < doc.pageCount,
       let target = doc.page(at: pageIndex), v.currentPage != target {
      context.coordinator.ignoreNextNotification = true
      v.go(to: target)
      context.coordinator.ignoreNextNotification = false
    }
  }

  final class Coordinator: NSObject {
    var parent: NativePDFKitView
    var ignoreNextNotification = false

    init(_ parent: NativePDFKitView) {
      self.parent = parent
    }

    @objc func pageChanged(_ note: Notification) {
      guard !ignoreNextNotification,
            let v = note.object as? PDFView,
            let doc = v.document,
            let cur = v.currentPage else { return }
      let idx = doc.index(for: cur)
      if idx != NSNotFound && idx != parent.pageIndex {
        DispatchQueue.main.async {
          self.parent.pageIndex = idx
        }
      }
    }
  }
}

private struct SyntheticSheetPreview: View {
  @Bindable var model: ProjectModel

  var body: some View {
    let ratio: CGFloat = model.docType == .presentation ? (16.0 / 9.0) : (210.0 / 297.0)
    GeometryReader { geo in
      let maxW = max(240, geo.size.width - 12)
      let maxH = max(220, geo.size.height - 12)
      let w = min(maxW, maxH * ratio)
      let h = w / ratio

      ZStack {
        pageSurface(width: w, height: h)
          .frame(width: w, height: h)
          .clipShape(RoundedRectangle(cornerRadius: 4, style: .continuous))
          .shadow(color: .black.opacity(0.16), radius: 18, y: 8)
      }
      .frame(width: geo.size.width, height: geo.size.height)
    }
  }

  @ViewBuilder
  private func pageSurface(width w: CGFloat, height h: CGFloat) -> some View {
    let st = model.state.style
    let coverBg = Color(hexString: st.cover_fond, fallback: ULBrand.bleuHorizon)
    let coverBloc = Color(hexString: st.cover_bloc, fallback: ULBrand.beigeSerein)
    let coverFg = Color(hexString: st.cover_texte, fallback: .white)
    let fond = Color(hexString: st.fond, fallback: .white)
    let texte = Color(hexString: st.texte, fallback: .black)
    let structure = Color(hexString: st.structure, fallback: ULBrand.indigo)
    let accent = Color(hexString: st.accent, fallback: ULBrand.rougeAction)

    switch model.docType {
    case .rapport:
      ZStack(alignment: .bottomLeading) {
        coverBloc
        coverBg
          .padding(.leading, w * 0.08)
          .padding(.bottom, h * 0.14)
        VStack(alignment: .leading, spacing: 8) {
          Text("Rapport")
            .font(.system(size: max(11, w * 0.036), weight: .semibold))
            .foregroundStyle(coverFg.opacity(0.85))
          Text(model.state.meta.title.isEmpty ? "Rapport d'activité" : model.state.meta.title)
            .font(.system(size: max(14, w * 0.05), weight: .bold))
            .foregroundStyle(coverFg)
          if !model.state.meta.author.isEmpty {
            Text(model.state.meta.author)
              .font(.system(size: max(10, w * 0.028)))
              .foregroundStyle(coverFg.opacity(0.85))
          }
          Spacer()
        }
        .padding(.leading, w * 0.14)
        .padding(.top, h * 0.14)
        .padding(.trailing, w * 0.08)

        Text("Université de Lille")
          .font(.system(size: max(10, w * 0.028), weight: .semibold))
          .foregroundStyle(ULBrand.bleuHorizon)
          .padding(.leading, w * 0.08)
          .padding(.bottom, h * 0.05)
      }
    case .lettre:
      VStack(alignment: .leading, spacing: 10) {
        Rectangle().fill(Color.black).frame(height: 3)
        Text(model.state.lettre.object.isEmpty ? "Objet du courrier" : model.state.lettre.object)
          .font(.system(size: max(12, w * 0.038), weight: .bold))
          .foregroundStyle(texte)
        Rectangle().fill(accent).frame(width: w * 0.12, height: 2)
        Text(model.state.lettre.body)
          .font(.system(size: max(9, w * 0.026)))
          .foregroundStyle(texte.opacity(0.85))
          .lineLimit(6)
        Spacer()
      }
      .padding(w * 0.08)
      .background(fond)
    case .compteRendu:
      VStack(alignment: .leading, spacing: 10) {
        Rectangle().fill(accent).frame(height: 4)
        Text(model.state.compte_rendu.title.isEmpty ? "Compte-rendu" : model.state.compte_rendu.title)
          .font(.system(size: max(12, w * 0.038), weight: .bold))
          .foregroundStyle(accent)
        Rectangle().fill(accent).frame(width: w * 0.12, height: 2)
        if let first = model.state.compte_rendu.sections.first {
          Text(first.title)
            .font(.system(size: max(10, w * 0.03), weight: .semibold))
            .foregroundStyle(structure)
          Text(first.body)
            .font(.system(size: max(9, w * 0.025)))
            .foregroundStyle(texte.opacity(0.85))
            .lineLimit(5)
        }
        Spacer()
      }
      .padding(w * 0.08)
      .background(fond)
    case .presentation:
      HStack(spacing: 0) {
        Rectangle().fill(accent).frame(width: 6)
        VStack(alignment: .leading, spacing: 10) {
          Spacer()
          Text(model.state.meta.title.isEmpty ? "Présentation" : model.state.meta.title)
            .font(.system(size: max(14, w * 0.044), weight: .bold))
            .foregroundStyle(structure)
          if !model.state.meta.author.isEmpty {
            Text(model.state.meta.author)
              .font(.system(size: max(10, w * 0.028)))
              .foregroundStyle(structure.opacity(0.85))
          }
          Spacer()
        }
        .padding(.horizontal, w * 0.08)
        Spacer()
      }
      .background(fond)
    }
  }
}
