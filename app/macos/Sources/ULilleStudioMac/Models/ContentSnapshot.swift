struct ContentSnapshot: Equatable, Sendable {
  let title: String
  let subtitle: String
  let author: String
  let direction: String
  let date: String
  let rapport: RapportDTO
  let lettre: LettreDTO
  let compte_rendu: CompteRenduDTO
  let presentation: PresentationDTO

  init(from state: StudioStateDTO) {
    self.title = state.meta.title
    self.subtitle = state.meta.subtitle
    self.author = state.meta.author
    self.direction = state.meta.direction
    self.date = state.meta.date
    self.rapport = state.rapport
    self.lettre = state.lettre
    self.compte_rendu = state.compte_rendu
    self.presentation = state.presentation
  }
}
