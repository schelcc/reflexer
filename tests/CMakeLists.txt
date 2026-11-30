include(FetchContent)

# Prefer an installed Catch2; fall back to fetching a pinned release.
find_package(Catch2 3 QUIET)
if(NOT Catch2_FOUND)
  FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.8.1
    GIT_SHALLOW TRUE
    SYSTEM)
  FetchContent_MakeAvailable(Catch2)
  list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")
endif()

add_executable(reflexer_tests test_reflexer.cpp test_set.cpp test_map.cpp)
target_link_libraries(reflexer_tests PRIVATE Reflexer::reflexer
                                              Catch2::Catch2WithMain)

# The statistics test needs containers built with instrumentation enabled.
add_executable(reflexer_hash_stats_tests test_hash_stats.cpp)
target_link_libraries(reflexer_hash_stats_tests PRIVATE Reflexer::reflexer
                                                          Catch2::Catch2WithMain)
target_compile_definitions(reflexer_hash_stats_tests PRIVATE TRACK_HASH_STATS)

include(Catch)
catch_discover_tests(reflexer_tests)
catch_discover_tests(reflexer_hash_stats_tests TEST_PREFIX "hash-stats.")
