enum LanguageChoice: String, CaseIterable, Identifiable, Sendable {
  case fr = "fr"
  case en = "en"

  var id: String { rawValue }
  var cIndex: Int32 { self == .fr ? 0 : 1 }
  var label: String { self == .fr ? "Français" : "English" }
}
