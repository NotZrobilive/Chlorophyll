cmake_minimum_required(VERSION 3.10)
project(Chlorophyll_Engine)

set(CMAKE_CXX_STANDARD 17)

# 1. Find Dependencies
find_package(SDL2 REQUIRED)
find_package(OpenGL REQUIRED)

# 2. Include Directories (Where to look for .h files)
# - vendor: for glm
# - vendor/stb_image: for stb_image.h
# - src/Core: for Camera.h (So you can just type #include "Camera.h")
include_directories(${CMAKE_SOURCE_DIR})
include_directories(${CMAKE_SOURCE_DIR}/vendor)
include_directories(${CMAKE_SOURCE_DIR}/vendor/stb_image)
include_directories(${CMAKE_SOURCE_DIR}/src/Core)
include_directories(${CMAKE_SOURCE_DIR}/src/World)
include_directories(${CMAKE_SOURCE_DIR}/src/Physics)
include_directories(${CMAKE_SOURCE_DIR}/vendor)

# 3. Add Source Files (The .cpp files to compile)
add_executable(Chlorophyll_Engine 
    src/main.cpp 
    src/Game.cpp
    src/Shader.cpp
    src/Vendor.cpp
    src/Core/Camera.cpp
      # <--- Crucial! Compile the camera logic
)

# 4. Link Libraries
target_link_libraries(Chlorophyll_Engine 
    ${SDL2_LIBRARIES} 
    SDL2_image
    OpenGL::GL
)