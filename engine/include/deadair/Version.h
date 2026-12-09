#pragma once

// Version numbers shared by every host (native CLI, tests, WebAssembly).

namespace deadair {

// Semantic version of the engine code.
constexpr const char* kEngineVersion = "0.1.0";

// Version of the JSON view snapshot returned by GameManager::getView().
// Increase it whenever the snapshot's structure changes in a way that the
// JavaScript frontend must know about.
constexpr int kViewSchemaVersion = 1;

// Version of the opaque C++ save payload produced by SaveSerializer.
constexpr int kSaveFormatVersion = 1;

// Default content compatibility version for production story content.
constexpr const char* kDefaultContentVersion = "deadair-production-1.0";

} // namespace deadair
