cmake_minimum_required(VERSION 3.16)
project(Daydreamer CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(third_party/link/AbletonLinkConfig.cmake)

add_executable(daydreamer src/main.cpp)
target_link_libraries(daydreamer Ableton::Link)

enable_testing()
add_executable(phase_bar_test tests/phase_bar_test.cpp)
add_test(NAME phase_bar_test COMMAND phase_bar_test)
