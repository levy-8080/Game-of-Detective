# WebAssembly Embind module (deadair.js + deadair.wasm).
# Included only when configuring with Emscripten (emcmake / wasm-debug preset).

add_executable(deadair_engine
    Bindings.cpp
)

target_link_libraries(deadair_engine
    PRIVATE
        deadair_core
        deadair_warnings
)

set_target_properties(deadair_engine PROPERTIES
    OUTPUT_NAME "deadair"
    SUFFIX ".js"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/web/engine"
)

target_link_options(deadair_engine PRIVATE
    -lembind
    -sMODULARIZE=1
    -sEXPORT_NAME=createDeadAirModule
    -sENVIRONMENT=web,node
    -sALLOW_MEMORY_GROWTH=1
    -sNO_EXIT_RUNTIME=1
    $<$<CONFIG:Debug>:-sASSERTIONS=1>
    $<$<CONFIG:Release>:-sASSERTIONS=0>
    $<$<CONFIG:Release>:-g0>
)
