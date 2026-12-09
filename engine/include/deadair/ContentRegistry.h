#pragma once

// Builds the game's ContentLibrary from C++ data tables in engine/src/content/.
//
//   * buildDefaultContent()              Empty until finalized canon (M6).
//   * buildPrototypeContent()            Isolated M2 Felix Marr prototype.
//   * buildSyntheticEndingTestContent()  Isolated M3 synthetic test fixture
//                                        with fictional suspects to verify
//                                        accusations, scoring, and all four
//                                        ending slots without inventing canon.

#include "deadair/ContentLibrary.h"

namespace deadair {

ContentLibrary buildDefaultContent();
ContentLibrary buildPrototypeContent();
ContentLibrary buildSyntheticEndingTestContent();

} // namespace deadair
