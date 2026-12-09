# Shared platform-independent game engine library (deadair_core).
# Compiled identically by native (g++/clang++) and WebAssembly (em++) builds.

add_library(deadair_core STATIC
    src/Types.cpp
    src/JsonWriter.cpp
    src/TextChunker.cpp
    src/ContentLibrary.cpp
    src/GameState.cpp
    src/EvidenceManager.cpp
    src/CharacterManager.cpp
    src/LocationManager.cpp
    src/DecisionManager.cpp
    src/DialogueManager.cpp
    src/StoryManager.cpp
    src/StoryValidator.cpp
    src/EndingManager.cpp
    src/ScoreManager.cpp
    src/SaveSerializer.cpp
    src/GameManager.cpp
    src/content/ContentRegistry.cpp
    src/content/ProductionWorld.cpp
    src/content/ScenesIntroAndNora.cpp
    src/content/ScenesFelixAndSaira.cpp
    src/content/ScenesJonahAndHale.cpp
    src/content/PrototypeContent.cpp
    src/content/SyntheticTestContent.cpp
)

target_include_directories(deadair_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(deadair_core
    PRIVATE
        deadair_warnings
)
