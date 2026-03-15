cmake_minimum_required(VERSION 3.10)
project(Shot)

set(CMAKE_CXX_STANDARD 17)

# Find SFML
find_package(SFML 3 REQUIRED COMPONENTS Graphics Window System)

# Add executable
add_executable(shot src/main.cpp src/Game.cpp src/Projectile.cpp src/Target.cpp)

# Link SFML
target_link_libraries(shot SFML::Graphics SFML::Window SFML::System)
