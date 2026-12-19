cmake_minimum_required(VERSION 3.24)
project(night_tales VERSION 1.4.1 LANGUAGES CXX)

# Opción desactivada por defecto para usuarios finales
option(BUILD_TESTS "Compilar pruebas internas de desarrollo" OFF)

# ============================================
# Estándar C++17 y utilidades
# ============================================
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ============================================
# MSVC: runtime estático + modo estándar estricto
# ============================================
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    add_compile_options(/permissive-)
endif()

# ============================================
# SFML 3: buscar en el sistema o descargar automáticamente
# ============================================
include(FetchContent)

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_DOC OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.0.0
    GIT_SHALLOW ON
    FIND_PACKAGE_ARGS 3.0 COMPONENTS Graphics Window System
)

FetchContent_MakeAvailable(SFML)

# ============================================
# Ejecutable principal: night_tales
# ============================================
file(GLOB GAME_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/*.cpp")

add_executable(night_tales ${GAME_SOURCES})

# Binario en la raíz del proyecto (para que encuentre assets/ al ejecutarse)
set_target_properties(night_tales PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

target_include_directories(night_tales PRIVATE
    "${CMAKE_SOURCE_DIR}/lib/DeSiGNAR/include"
    "${CMAKE_SOURCE_DIR}/include"
)

target_link_libraries(night_tales PRIVATE
    SFML::Graphics
    SFML::Window
    SFML::System
)

if(NOT MSVC)
    target_compile_options(night_tales PRIVATE
        $<$<CONFIG:Release>:-O3>
    )
    if(NOT APPLE)
        target_compile_options(night_tales PRIVATE
            $<$<CONFIG:Release>:-march=native>
        )
    endif()
else()
    target_compile_options(night_tales PRIVATE
        $<$<CONFIG:Release>:/O2>
    )
endif()

# ============================================
# Tests opcionales (solo si BUILD_TESTS=ON)
# ============================================
if(BUILD_TESTS)
    enable_testing()

    file(GLOB TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/tests/*.cpp")
    set(TEST_LIB_SOURCES
        "${CMAKE_SOURCE_DIR}/src/geometry.cpp"
        "${CMAKE_SOURCE_DIR}/src/item.cpp"
        "${CMAKE_SOURCE_DIR}/src/inventory.cpp"
        "${CMAKE_SOURCE_DIR}/src/crafting.cpp"
        "${CMAKE_SOURCE_DIR}/src/difficulty.cpp"
        "${CMAKE_SOURCE_DIR}/src/creature.cpp"
        "${CMAKE_SOURCE_DIR}/src/creature_ai.cpp"
        "${CMAKE_SOURCE_DIR}/src/height_map.cpp"
    )

    if(TEST_SOURCES)
        add_executable(tests_runner ${TEST_SOURCES} ${TEST_LIB_SOURCES})

        set_target_properties(tests_runner PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}"
        )

        target_include_directories(tests_runner PRIVATE
            "${CMAKE_SOURCE_DIR}/lib/DeSiGNAR/include"
            "${CMAKE_SOURCE_DIR}/include"
            "${CMAKE_SOURCE_DIR}/tests"
        )

        target_link_libraries(tests_runner PRIVATE
            SFML::Graphics
            SFML::Window
            SFML::System
        )

        if(NOT MSVC)
            target_compile_options(tests_runner PRIVATE -O1 -g -Wall -Wextra)
        else()
            target_compile_options(tests_runner PRIVATE /Od /Zi /W4)
        endif()

        add_test(NAME NightTalesTests COMMAND tests_runner)
    endif()
endif()