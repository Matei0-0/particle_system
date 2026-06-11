cmake_minimum_required(VERSION 3.20)
project(ParticleSystem)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SFML 3 COMPONENTS Graphics Window System REQUIRED)

add_executable(ParticleSystem src/main.cpp)

target_link_libraries(ParticleSystem
    SFML::Graphics
    SFML::Window
    SFML::System
)
