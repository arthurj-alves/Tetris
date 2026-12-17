set(TEST_SOURCES
    test_scoring_and_lines.cpp
    test_score_manager.cpp
    test_level_manager.cpp
    test_game_state.cpp
    test_gameplay_core.cpp
)

add_executable(tetris_tests
    ${TEST_SOURCES}
)

target_link_libraries(tetris_tests
    PRIVATE 
    tetris_core
    Catch2::Catch2WithMain
)

target_include_directories(tetris_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}     # for catch.hpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

include(Catch)
catch_discover_tests(tetris_tests)

add_test(NAME tetris_tests COMMAND tetris_tests)
