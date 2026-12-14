cmake_minimum_required(VERSION 3.21)

project(MaxSuPowerAttackControlNG LANGUAGES CXX RC VERSION 0.3.2.0)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE OFF)

# Match vcpkg x64-windows-static and the CommonLibSSE-NG static library build.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")

if(DEFINED ENV{VCPKG_ROOT} AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE STRING "")
endif()

set(COMMONLIBSSE_NG_DIR "C:/ftlib/CommonLibSSE-NG" CACHE PATH "CommonLibSSE-NG source directory")
if(NOT EXISTS "${COMMONLIBSSE_NG_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "CommonLibSSE-NG not found at ${COMMONLIBSSE_NG_DIR}. Set -DCOMMONLIBSSE_NG_DIR=<path>.")
endif()
message(STATUS "CommonLibSSE-NG: ${COMMONLIBSSE_NG_DIR}")
add_subdirectory("${COMMONLIBSSE_NG_DIR}" CommonLibSSE)

add_library(${PROJECT_NAME} SHARED
    src/main.cpp
    src/DataHandler.cpp
    src/Hooks.cpp
    src/LoadGame.cpp
    src/PCH.cpp
    version.rc
)

target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}"
)
target_link_libraries(${PROJECT_NAME} PRIVATE CommonLibSSE::CommonLibSSE)

set_target_properties(${PROJECT_NAME} PROPERTIES OUTPUT_NAME "MaxsuPowerAttackControl")

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE
        /W3 /permissive- /utf-8 /Zc:preprocessor /std:c++latest
        "/FI${CMAKE_CURRENT_SOURCE_DIR}/src/PCH.h"
    )
    set_source_files_properties(version.rc PROPERTIES COMPILE_FLAGS "/I${CMAKE_CURRENT_SOURCE_DIR}")
endif()

option(MAXSU_BUILD_TESTS "Build pure gate unit tests" ON)
if(MAXSU_BUILD_TESTS)
    enable_testing()
    add_executable(gate_state_tests tests/GateStateTests.cpp)
    target_include_directories(gate_state_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_features(gate_state_tests PRIVATE cxx_std_23)
    set_target_properties(gate_state_tests PROPERTIES CXX_STANDARD 23 CXX_STANDARD_REQUIRED ON)
    add_test(NAME gate_state_tests COMMAND gate_state_tests)
endif()
