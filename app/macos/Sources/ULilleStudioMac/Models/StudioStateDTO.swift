struct StudioStateDTO: Codable, Equatable, Sendable {
  var schema_version: Int = 1
  var university_id: String = "univ-lille"
  var doc_type: String = "rapport"
  var language: String = "fr"
  var ui: UIStateDTO = UIStateDTO()
  var style: StyleDTO = StyleDTO()
  var meta: MetaDTO = MetaDTO()
  var rapport: RapportDTO = RapportDTO()
  var lettre: LettreDTO = LettreDTO()
  var compte_rendu: CompteRenduDTO = CompteRenduDTO()
  var presentation: PresentationDTO = PresentationDTO()
  var validation: ValidationDTO?
}
