# Unit test suite (CTest) for deadair_core.

function(deadair_add_test target_name source_file)
    add_executable(${target_name} ${source_file})
    target_link_libraries(${target_name}
        PRIVATE
            deadair_core
            deadair_warnings
    )
    add_test(NAME ${target_name} COMMAND ${target_name})
endfunction()

# M1 foundation tests
deadair_add_test(test_json_writer     test_json_writer.cpp)
deadair_add_test(test_text_chunker    test_text_chunker.cpp)
deadair_add_test(test_content_library test_content_library.cpp)
deadair_add_test(test_game_manager    test_game_manager.cpp)

# M2 core gameplay manager & integration tests
deadair_add_test(test_evidence_manager      test_evidence_manager.cpp)
deadair_add_test(test_character_manager     test_character_manager.cpp)
deadair_add_test(test_location_manager      test_location_manager.cpp)
deadair_add_test(test_decision_manager      test_decision_manager.cpp)
deadair_add_test(test_dialogue_manager      test_dialogue_manager.cpp)
deadair_add_test(test_story_manager         test_story_manager.cpp)
deadair_add_test(test_story_validator       test_story_validator.cpp)
deadair_add_test(test_prototype_integration test_prototype_integration.cpp)

# M3 endings, accusation, and scoring tests
deadair_add_test(test_ending_manager test_ending_manager.cpp)
deadair_add_test(test_accusation     test_accusation.cpp)
deadair_add_test(test_score_manager  test_score_manager.cpp)

# Smoke test: ensure the native CLI runs and exits cleanly.
add_test(NAME test_cli_smoke COMMAND $<TARGET_FILE:deadair_cli>)

# M3 scripted playthrough tests (four synthetic ending slots + retained Felix prototype)
set(PLAYTHROUGH_DIR "${CMAKE_CURRENT_SOURCE_DIR}/playthroughs")
add_test(NAME playthrough_the_last_broadcast
         COMMAND $<TARGET_FILE:deadair_cli> --script "${PLAYTHROUGH_DIR}/the_last_broadcast.txt")
add_test(NAME playthrough_the_wrong_accusation
         COMMAND $<TARGET_FILE:deadair_cli> --script "${PLAYTHROUGH_DIR}/the_wrong_accusation.txt")
add_test(NAME playthrough_dead_air
         COMMAND $<TARGET_FILE:deadair_cli> --script "${PLAYTHROUGH_DIR}/dead_air.txt")
add_test(NAME playthrough_the_sixth_voice
         COMMAND $<TARGET_FILE:deadair_cli> --script "${PLAYTHROUGH_DIR}/the_sixth_voice.txt")
add_test(NAME playthrough_prototype_felix
         COMMAND $<TARGET_FILE:deadair_cli> --script "${PLAYTHROUGH_DIR}/prototype_felix.txt")

# M6 production story tests (complete canonical case + 4 production ending playthroughs)
deadair_add_test(test_production_story test_production_story.cpp)
deadair_add_test(test_save_serializer  test_save_serializer.cpp)
add_test(NAME playthrough_prod_the_last_broadcast
         COMMAND $<TARGET_FILE:deadair_cli> --script "${PLAYTHROUGH_DIR}/prod_the_last_broadcast.txt")
add_test(NAME playthrough_prod_the_wrong_accusation
         COMMAND $<TARGET_FILE:deadair_cli> --script "${PLAYTHROUGH_DIR}/prod_the_wrong_accusation.txt")
add_test(NAME playthrough_prod_dead_air
         COMMAND $<TARGET_FILE:deadair_cli> --script "${PLAYTHROUGH_DIR}/prod_dead_air.txt")
add_test(NAME playthrough_prod_the_sixth_voice
         COMMAND $<TARGET_FILE:deadair_cli> --script "${PLAYTHROUGH_DIR}/prod_the_sixth_voice.txt")
