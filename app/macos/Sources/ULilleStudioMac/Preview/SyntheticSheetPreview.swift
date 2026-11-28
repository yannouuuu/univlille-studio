import SwiftUI

struct SyntheticSheetPreview: View {
  let model: ProjectModel

  private var aspectRatio: Double {
    model.docType == .presentation ? (16.0 / 9.0) : (210.0 / 297.0)
  }

  var body: some View {
    pageSurface
      .aspectRatio(aspectRatio, contentMode: .fit)
      .frame(maxWidth: 560, maxHeight: .infinity)
      .clipShape(.rect(cornerRadius: 4, style: .continuous))
      .shadow(color: .black.opacity(0.16), radius: 18, y: 8)
  }

  @ViewBuilder
  private var pageSurface: some View {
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
          .padding(.leading, 36)
          .padding(.bottom, 72)

        VStack(alignment: .leading, spacing: 10) {
          Text("Rapport")
            .font(.headline.weight(.semibold))
            .foregroundStyle(coverFg.opacity(0.85))
          Text(model.state.meta.title.isEmpty ? "Rapport d'activité" : model.state.meta.title)
            .font(.title2.bold())
            .foregroundStyle(coverFg)
          if !model.state.meta.author.isEmpty {
            Text(model.state.meta.author)
              .font(.subheadline)
              .foregroundStyle(coverFg.opacity(0.85))
          }
          Spacer()
        }
        .padding(.leading, 64)
        .padding(.top, 72)
        .padding(.trailing, 32)

        Text("Université de Lille")
          .font(.subheadline.weight(.semibold))
          .foregroundStyle(ULBrand.bleuHorizon)
          .padding(.leading, 36)
          .padding(.bottom, 24)
      }

    case .lettre:
      VStack(alignment: .leading, spacing: 12) {
        Rectangle().fill(.black).frame(height: 3)
        Text(model.state.lettre.object.isEmpty ? "Objet du courrier" : model.state.lettre.object)
          .font(.title3.bold())
          .foregroundStyle(texte)
        Rectangle().fill(accent).frame(width: 56, height: 2)
        Text(model.state.lettre.body)
          .font(.callout)
          .foregroundStyle(texte.opacity(0.85))
          .lineLimit(8)
        Spacer()
      }
      .padding(36)
      .background(fond)

    case .compteRendu:
      VStack(alignment: .leading, spacing: 12) {
        Rectangle().fill(accent).frame(height: 4)
        Text(model.state.compte_rendu.title.isEmpty ? "Compte-rendu" : model.state.compte_rendu.title)
          .font(.title3.bold())
          .foregroundStyle(accent)
        Rectangle().fill(accent).frame(width: 56, height: 2)
        if let first = model.state.compte_rendu.sections.first {
          Text(first.title)
            .font(.headline.weight(.semibold))
            .foregroundStyle(structure)
          Text(first.body)
            .font(.callout)
            .foregroundStyle(texte.opacity(0.85))
            .lineLimit(6)
        }
        Spacer()
      }
      .padding(36)
      .background(fond)

    case .presentation:
      HStack(spacing: 0) {
        Rectangle().fill(accent).frame(width: 6)
        VStack(alignment: .leading, spacing: 10) {
          Spacer()
          Text(model.state.meta.title.isEmpty ? "Présentation" : model.state.meta.title)
            .font(.title2.bold())
            .foregroundStyle(structure)
          if !model.state.meta.author.isEmpty {
            Text(model.state.meta.author)
              .font(.subheadline)
              .foregroundStyle(structure.opacity(0.85))
          }
          Spacer()
        }
        .padding(.horizontal, 36)
        Spacer()
      }
      .background(fond)
    }
  }
}
