cmake_minimum_required(VERSION 3.10)
project(WormGame)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(glfw3 3.3 REQUIRED)
find_package(glm REQUIRED)
find_package(assimp REQUIRED)

# Add our executable
add_executable(WormGame src/main.cpp)

# Link libraries
target_link_libraries(WormGame
    PRIVATE
    OpenGL::GL
    GLEW::GLEW
    glfw
    glm
    assimp
)

# Include directories
target_include_directories(WormGame
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/includes
    /usr/include # System includes if needed
)