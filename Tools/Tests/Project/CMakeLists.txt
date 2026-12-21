cmake_minimum_required(VERSION 3.28)

project(Smoke LANGUAGES CXX)

add_executable(Smoke Main.cpp)
target_link_libraries(Smoke PRIVATE SmokeApp)

enable_testing()
add_test(NAME Smoke COMMAND Smoke)
