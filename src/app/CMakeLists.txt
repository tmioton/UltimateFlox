target_sources(
    ${PROJECT_NAME}
    PRIVATE
        Application.cpp
    PRIVATE FILE_SET CXX_MODULES FILES
        Common.cppm
        glfw.cppm

        # CORE
        Core/Input.cppm

        # ALGORITHM
        Algorithm/Algorithm.cppm
        Algorithm/ThreadedAlgorithm.cppm

        # MATH
        Math/Camera.cppm
        Math/Rectangle.cppm

        # RENDER
        Render/Debug/DebugCommon.cppm
        Render/Debug/DebugGeometry.cppm
        Render/Debug/DebugRenderer.cppm
        Render/Debug/DebugWriter.cppm
        Render/Debug/ImmediateWriter.cppm
        Render/Debug/QuadtreeWriter.cppm

        Render/BufferAllocator.cppm
        Render/DrawList.cppm
        Render/FlockRenderer.cppm
        Render/MapGuard.cppm
        Render/WorldBlock.cppm

        # STRUCTURES
        Structures/DoubleBuffer.cppm
        Structures/Quadtree.cppm

        # WORLD
        World/Boid.cppm
        World/Boidtree.cppm
        World/Flock.cppm
)

target_include_directories(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

# Use precompiled headers.
target_precompile_headers(${PROJECT_NAME} PRIVATE pch.hpp pch.cpp)

# Link in glad and glfw libraries
target_link_libraries(${PROJECT_NAME} PRIVATE glad)
target_link_libraries(${PROJECT_NAME} PRIVATE glfw)
target_link_libraries(${PROJECT_NAME} PRIVATE glm)
target_link_libraries(${PROJECT_NAME} PRIVATE thread-pool)

# Link in LWVL
target_link_libraries(${PROJECT_NAME} PRIVATE lwvl)
