#pragma once

// Internal helper declarations used by buildDefaultContent() to assemble the
// complete DEAD AIR production story across modular, maintainable source files.

#include "deadair/ContentLibrary.h"

namespace deadair {
namespace content {

void registerProductionWorld(ContentLibrary& content);
void registerIntroAndNoraScenes(ContentLibrary& content);
void registerFelixAndSairaScenes(ContentLibrary& content);
void registerJonahAndHaleScenes(ContentLibrary& content);

} // namespace content
} // namespace deadair
