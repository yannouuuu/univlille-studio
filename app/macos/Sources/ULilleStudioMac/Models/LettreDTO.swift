struct LettreDTO: Codable, Equatable, Sendable {
  var direction: String = ""
  var emitter: String = ""
  var address: String = ""
  var recipient: String = ""
  var location_date: String = ""
  var object: String = ""
  var body: String = ""
  var signature: String = ""
}
