cmake_minimum_required(VERSION 3.10)
project(PoolShotPredictor)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find OpenCV
find_package(OpenCV REQUIRED)

# Include directories
include_directories(${OpenCV_INCLUDE_DIRS})

# Add executable
add_executable(${PROJECT_NAME}
    main.cpp
    pool_shot_predictor.cpp
    pool_shot_processor.cpp
    utils.cpp
)

# Link libraries
target_link_libraries(${PROJECT_NAME} ${OpenCV_LIBS})

# Set compiler flags for debug and release
set(CMAKE_CXX_FLAGS_DEBUG "-g -O0 -Wall -Wextra")
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")

# For better GDB stack traces in optimized/non-debug builds
set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-O2 -g -DNDEBUG -fno-omit-frame-pointer")

# Print some information
message(STATUS "OpenCV version: ${OpenCV_VERSION}")
message(STATUS "OpenCV libraries: ${OpenCV_LIBS}")
message(STATUS "OpenCV include directories: ${OpenCV_INCLUDE_DIRS}")

# Create output directory for videos/images
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/output)

# Copy sample video to build directory if it exists
if(EXISTS "${CMAKE_SOURCE_DIR}/video")
    file(COPY "${CMAKE_SOURCE_DIR}/video" DESTINATION "${CMAKE_BINARY_DIR}")
endif()

# Installation
install(TARGETS ${PROJECT_NAME} 
        RUNTIME DESTINATION bin)

# Set a default build type only when it wasn't provided by the user.
# This keeps `-DCMAKE_BUILD_TYPE=...` working as expected for GDB workflows.
if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")

# Platform specific configurations
if(WIN32)
    # Windows specific settings
    set_property(TARGET ${PROJECT_NAME} PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_BINARY_DIR}")
elseif(UNIX AND NOT APPLE)
    # Linux specific settings
    target_link_libraries(${PROJECT_NAME} pthread)
endif()

# Add uninstall target (optional)
if(NOT TARGET uninstall AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/cmake_uninstall.cmake.in")
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake_uninstall.cmake.in"
        "${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake"
        IMMEDIATE @ONLY)

    add_custom_target(uninstall
        COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake)
endif()