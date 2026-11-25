# NOTE: The example exercises the full DFA pipeline at compile time. The
# in-progress hashing work currently makes BuildDFA exceed GCC's constexpr
# limits, so examples are opt-in until that work lands:
#
#   cmake -S . -B build -DREFLEXER_BUILD_EXAMPLES=ON
#
add_executable(reflexer_example main.cpp)
target_link_libraries(reflexer_example PRIVATE Reflexer::reflexer)
