// DEAD AIR — Default production ContentLibrary assembly (Milestone M6).
//
// Keeps buildDefaultContent() strictly separate from buildPrototypeContent()
// (M2 Felix prototype) and buildSyntheticEndingTestContent() (M3 test fixture).

#include "deadair/ContentRegistry.h"

#include "ProductionContentInternal.h"

namespace deadair {

ContentLibrary buildDefaultContent() {
    ContentLibrary content;
    content.setContentVersion(kDefaultContentVersion);
    content::registerProductionWorld(content);
    content::registerIntroAndNoraScenes(content);
    content::registerFelixAndSairaScenes(content);
    content::registerJonahAndHaleScenes(content);
    return content;
}

} // namespace deadair
