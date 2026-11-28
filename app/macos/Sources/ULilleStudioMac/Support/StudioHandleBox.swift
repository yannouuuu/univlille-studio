import Foundation

final class StudioHandleBox: @unchecked Sendable {
  let pointer: OpaquePointer

  init(assetsPath: String) {
    guard let ptr = assetsPath.withCString({ ulc_create($0) }) else {
      fatalError("Failed to initialize ulille_capi studio handle at \(assetsPath)")
    }
    self.pointer = ptr
  }

  deinit {
    ulc_destroy(pointer)
  }
}
