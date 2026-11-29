import SwiftUI

struct StepDocumentView: View {
  let model: ProjectModel

  private let columns = [
    GridItem(.adaptive(minimum: 270, maximum: 360), spacing: 18),
  ]

  var body: some View {
    ScrollView {
      VStack(alignment: .leading, spacing: 24) {
        VStack(alignment: .leading, spacing: 6) {
          Text("Choisissez votre modèle")
            .font(.largeTitle.bold())
          Text("Sélectionnez un gabarit conforme à la charte Université de Lille pour démarrer votre document.")
            .font(.body)
            .foregroundStyle(.secondary)
        }

        LazyVGrid(columns: columns, spacing: 18) {
          ForEach(DocTypeChoice.allCases) { choice in
            DocTypeCard(
              choice: choice,
              selected: model.docType == choice,
              onSelect: {
                model.selectDocType(choice)
              },
              onContinue: {
                model.selectDocType(choice)
                model.goToStep(.style)
              }
            )
          }
        }
      }
      .frame(maxWidth: 820)
      .padding(.horizontal, 36)
      .padding(.vertical, 32)
      .frame(maxWidth: .infinity)
    }
  }
}
