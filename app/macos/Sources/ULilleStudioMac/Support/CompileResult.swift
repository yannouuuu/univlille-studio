struct CompileResult: Sendable {
  let ok: Bool
  let pdfPath: String
  let summary: String
  let log: String
  let compilerKind: Int32
}
