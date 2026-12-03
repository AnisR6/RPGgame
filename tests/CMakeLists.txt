find_package(Catch2 CONFIG REQUIRED)

file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS unit/*.cpp)

add_executable(tests ${TEST_SOURCES})

target_link_libraries(tests PRIVATE
        game_logic
        Catch2::Catch2WithMain
)

include(Catch)

catch_discover_tests(tests
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)
