cmake_minimum_required(VERSION 3.31.6)

# ---- config ----

set(ENGINE_NAME DTEngine)

project(${ENGINE_NAME} 
    LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD			20)
set(CMAKE_CXX_STANDARD_REQUIRED	ON)

# ---- sources ----

set(ENGINE_HEADERS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/utils/InputUtils.hpp

    ${CMAKE_CURRENT_SOURCE_DIR}/src/system/InternalSystem.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/system/ApplicationSystem.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/system/PathSystem.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/system/RenderingSystem.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/system/SystemRegistry.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/system/TimeSystem.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/system/WorldSystem.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/system/InputSystem.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/system/PhysicsSystem.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/system/PoolSystem.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/system/UISystem.hpp

    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/Font.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/GUIContext.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/NineSlice.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/UIDrawList.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/UILayout.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/UIRenderer.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/Utf8.hpp
)

set(ENGINE_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/ApplicationManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/Component.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/Engine.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/Entity.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/GameObject.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/TimeManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/Utils.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/World.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/WorldManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/InputManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/Transform.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/src/external/stb_image.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/external/stb_truetype.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/src/rendering/RenderingManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/rendering/ScreenManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/rendering/Shader.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/rendering/Sprite.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/rendering/SpriteRenderer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/rendering/Window.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/rendering/Animator.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/rendering/AnimationClip.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/rendering/Camera.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/src/physics/Rigidbody.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/physics/BoxCollider.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/physics/PhysicsManager.cpp
    
    ${CMAKE_CURRENT_SOURCE_DIR}/src/system/SystemRegistry.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/system/ApplicationSystem.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/system/PathSystem.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/system/RenderingSystem.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/system/TimeSystem.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/system/WorldSystem.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/system/InputSystem.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/system/PhysicsSystem.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/system/PoolSystem.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/system/UISystem.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/Font.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/GUI.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/GUIContext.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/GUILayout.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/UIDrawList.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/UILayout.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/UIRenderer.cpp
)

# ---- library ----

add_library(${ENGINE_NAME} STATIC ${ENGINE_HEADERS} ${ENGINE_SOURCES})

# ---- find libraries ----

find_package(glfw3 CONFIG REQUIRED)
find_package(glad CONFIG REQUIRED)
find_package(Stb REQUIRED)

# ---- directories ----

target_include_directories(${ENGINE_NAME}
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/include/DTEngine"
        "${Stb_INCLUDE_DIR}"
)

# ---- definitions ----

# <windows.h> (included by InputSystem.hpp) defines min/max macros that
# break std::min/std::max in every file that includes it
target_compile_definitions(${ENGINE_NAME}
    PRIVATE
        NOMINMAX
)

# ---- linking ----

target_link_libraries(${ENGINE_NAME}
    PRIVATE
        glad::glad
        glfw
        # ShellExecuteW (ApplicationManager::OpenURL)
        $<$<PLATFORM_ID:Windows>:shell32>
)

# ---- consumer helpers ----

# Defines dtengine_setup_target(<target> [ASSETS <dir>]) for the consumer
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/DTEngine.cmake")