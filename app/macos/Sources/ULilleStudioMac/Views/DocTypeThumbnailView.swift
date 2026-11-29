import SwiftUI

struct DocTypeThumbnailView: View {
  let docType: DocTypeChoice

  var body: some View {
    ZStack {
      Color(nsColor: .underPageBackgroundColor)

      switch docType {
      case .rapport:
        ZStack(alignment: .bottomLeading) {
          ULBrand.beigeSerein
          ULBrand.bleuHorizon
            .padding(.leading, 12)
            .padding(.bottom, 16)
          VStack(alignment: .leading, spacing: 3) {
            RoundedRectangle(cornerRadius: 1)
              .fill(.white.opacity(0.9))
              .frame(width: 42, height: 4)
            RoundedRectangle(cornerRadius: 1)
              .fill(.white.opacity(0.55))
              .frame(width: 28, height: 3)
            Spacer()
          }
          .padding(.leading, 18)
          .padding(.top, 14)
        }
        .aspectRatio(210.0 / 297.0, contentMode: .fit)
        .padding(.vertical, 10)
        .shadow(color: .black.opacity(0.12), radius: 5, y: 2)

      case .lettre:
        VStack(alignment: .leading, spacing: 5) {
          Rectangle().fill(ULBrand.bleuHorizon).frame(height: 2)
          RoundedRectangle(cornerRadius: 1).fill(Color.primary.opacity(0.7)).frame(width: 42, height: 3)
          Rectangle().fill(ULBrand.rougeAction).frame(width: 14, height: 1.5)
          VStack(alignment: .leading, spacing: 2.5) {
            RoundedRectangle(cornerRadius: 1).fill(Color.secondary.opacity(0.35)).frame(height: 2)
            RoundedRectangle(cornerRadius: 1).fill(Color.secondary.opacity(0.35)).frame(width: 48, height: 2)
            RoundedRectangle(cornerRadius: 1).fill(Color.secondary.opacity(0.35)).frame(width: 38, height: 2)
          }
          Spacer()
        }
        .padding(8)
        .background(.white)
        .aspectRatio(210.0 / 297.0, contentMode: .fit)
        .padding(.vertical, 10)
        .shadow(color: .black.opacity(0.12), radius: 5, y: 2)

      case .compteRendu:
        VStack(alignment: .leading, spacing: 5) {
          Rectangle().fill(ULBrand.rougeAction).frame(height: 3)
          RoundedRectangle(cornerRadius: 1).fill(ULBrand.indigo).frame(width: 46, height: 3)
          HStack(spacing: 3) {
            Circle().fill(ULBrand.indigo.opacity(0.6)).frame(width: 4, height: 4)
            RoundedRectangle(cornerRadius: 1).fill(Color.secondary.opacity(0.4)).frame(width: 34, height: 2)
          }
          HStack(spacing: 3) {
            Circle().fill(ULBrand.indigo.opacity(0.6)).frame(width: 4, height: 4)
            RoundedRectangle(cornerRadius: 1).fill(Color.secondary.opacity(0.4)).frame(width: 28, height: 2)
          }
          Spacer()
        }
        .padding(8)
        .background(.white)
        .aspectRatio(210.0 / 297.0, contentMode: .fit)
        .padding(.vertical, 10)
        .shadow(color: .black.opacity(0.12), radius: 5, y: 2)

      case .presentation:
        HStack(spacing: 0) {
          Rectangle().fill(ULBrand.rougeAction).frame(width: 4)
          VStack(alignment: .leading, spacing: 4) {
            Spacer()
            RoundedRectangle(cornerRadius: 1).fill(ULBrand.indigo).frame(width: 78, height: 5)
            RoundedRectangle(cornerRadius: 1).fill(Color.secondary.opacity(0.5)).frame(width: 48, height: 3)
            Spacer()
          }
          .padding(.horizontal, 12)
          Spacer()
        }
        .background(.white)
        .aspectRatio(16.0 / 9.0, contentMode: .fit)
        .padding(14)
        .shadow(color: .black.opacity(0.12), radius: 5, y: 2)
      }
    }
  }
}
