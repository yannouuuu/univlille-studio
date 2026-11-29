import Foundation

actor LatexCompiler {
  private let handleBox: StudioHandleBox

  init(handleBox: StudioHandleBox) {
    self.handleBox = handleBox
  }

  func compile(useLuaLaTeX: Bool = false) -> CompileResult {
    runCompile(customTex: nil, useLuaLaTeX: useLuaLaTeX)
  }

  func compileCustomTex(_ tex: String, useLuaLaTeX: Bool = false) -> CompileResult {
    runCompile(customTex: tex, useLuaLaTeX: useLuaLaTeX)
  }

  private func runCompile(customTex: String?, useLuaLaTeX: Bool) -> CompileResult {
    var pdfBuf = [CChar](repeating: 0, count: 4096)
    var sumBuf = [CChar](repeating: 0, count: 256)
    var logPtr: UnsafeMutablePointer<CChar>?
    var kind: Int32 = 0

    let ok: Bool
    if let customTex {
      ok = customTex.withCString { texPtr in
        ulc_compile_custom_tex(
          handleBox.pointer,
          texPtr,
          useLuaLaTeX,
          &pdfBuf,
          pdfBuf.count,
          &sumBuf,
          sumBuf.count,
          &logPtr,
          &kind
        )
      }
    } else {
      ok = ulc_compile_pdf(
        handleBox.pointer,
        useLuaLaTeX,
        &pdfBuf,
        pdfBuf.count,
        &sumBuf,
        sumBuf.count,
        &logPtr,
        &kind
      )
    }

    defer {
      if let logPtr {
        ulc_free_string(logPtr)
      }
    }

    let pdfStr = String(cString: pdfBuf)
    let sumStr = String(cString: sumBuf)
    let logStr = logPtr.map { String(cString: $0) } ?? ""
    return CompileResult(
      ok: ok,
      pdfPath: pdfStr,
      summary: sumStr,
      log: logStr,
      compilerKind: kind
    )
  }
}
