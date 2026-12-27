cmake_minimum_required(VERSION 3.20)
project(chip8-emu LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
find_package(SFML 3 REQUIRED COMPONENTS System Window Graphics Audio Network)
add_executable(demo main.cpp)
target_link_libraries(demo PRIVATE
SFML::System SFML::Window SFML::Graphics SFML::Audio SFML::Network)
