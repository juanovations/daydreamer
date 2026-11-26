cmake_minimum_required(VERSION 3.16)
project(Daydreamer CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(third_party/link/AbletonLinkConfig.cmake)
find_package(Threads REQUIRED)

add_library(miniaudio STATIC src/miniaudio.cpp)
target_include_directories(miniaudio PUBLIC third_party/miniaudio)
target_link_libraries(miniaudio PUBLIC Threads::Threads ${CMAKE_DL_LIBS})
if(UNIX AND NOT APPLE)
  target_link_libraries(miniaudio PUBLIC m)
endif()

add_executable(daydreamer src/main.cpp)
target_link_libraries(daydreamer Ableton::Link miniaudio)

enable_testing()
add_executable(phase_bar_test tests/phase_bar_test.cpp)
add_test(NAME phase_bar_test COMMAND phase_bar_test)
add_executable(loop_test tests/loop_test.cpp)
add_test(NAME loop_test COMMAND loop_test)
