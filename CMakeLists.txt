cmake_minimum_required(VERSION 3.16)
cmake_policy(SET CMP0048 NEW)
project(DarwinianSimulation C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
    add_link_options(-static-libgcc -static-libstdc++)
endif()

option(BUILD_APP "Build the Raylib application" ON)
include(CTest)

if(BUILD_APP)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

    include(FetchContent)
    FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG        5.5
    )
    set(CMAKE_SKIP_INSTALL_RULES ON)
    FetchContent_MakeAvailable(raylib)
    set(CMAKE_SKIP_INSTALL_RULES OFF)

    add_executable(darwinian_sim main.cpp)
    if(MSVC)
        set_property(TARGET darwinian_sim PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
        set_property(TARGET raylib PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
        target_link_options(darwinian_sim PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
    target_link_libraries(darwinian_sim PRIVATE raylib)
    install(TARGETS darwinian_sim
            RUNTIME DESTINATION bin)
    install(FILES "${raylib_SOURCE_DIR}/LICENSE"
            DESTINATION licenses/raylib
            RENAME LICENSE.txt)
endif()

if(BUILD_TESTING)
    add_executable(simulation_tests tests/simulation_tests.cpp)
    target_include_directories(simulation_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME simulation_tests COMMAND simulation_tests)
endif()

add_executable(evolution_experiment experiments/EvolutionExperiment.cpp)
target_include_directories(evolution_experiment PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

if(BUILD_APP)
    add_custom_target(portable_zip
        COMMAND "${CMAKE_COMMAND}"
                "-DEXECUTABLE=$<TARGET_FILE:darwinian_sim>"
                "-DRAYLIB_LICENSE=${raylib_SOURCE_DIR}/LICENSE"
                "-DBINARY_DIR=${CMAKE_BINARY_DIR}"
                "-DSOURCE_DIR=${CMAKE_SOURCE_DIR}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/PackageWindows.cmake"
        DEPENDS darwinian_sim
        COMMENT "Creating portable Windows ZIP"
        VERBATIM)
endif()