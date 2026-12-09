# Native debug CLI (deadair_cli).
# Handles terminal output while delegating all game logic to deadair_core.

add_executable(deadair_cli
    main.cpp
    ScriptRunner.cpp
)

target_link_libraries(deadair_cli
    PRIVATE
        deadair_core
        deadair_warnings
)
