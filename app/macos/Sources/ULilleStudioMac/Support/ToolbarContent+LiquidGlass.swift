import SwiftUI

extension ToolbarContent {
  @ToolbarContentBuilder
  func ulHiddenSharedBackground() -> some ToolbarContent {
    #if compiler(>=6.2)
    if #available(macOS 26.0, *) {
      self.sharedBackgroundVisibility(.hidden)
    } else {
      self
    }
    #else
    self
    #endif
  }
}
