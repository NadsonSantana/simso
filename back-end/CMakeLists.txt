cmake_minimum_required(VERSION 3.20)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# bibliotecas antigas (doctest) declaram versões mínimas que o CMake 4 recusa
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

project(simso CXX)

# C++20, como no trabalho-so-2026.1 (inicializadores designados, std::clamp, ranges...)
set(SIMSO_CXX_STANDARD 20 CACHE STRING "C++ standard used to build simso")
set(CMAKE_CXX_STANDARD ${SIMSO_CXX_STANDARD})
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

include(FetchContent)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG        v3.12.0
    GIT_SHALLOW    TRUE
)

FetchContent_Declare(
    cli11
    GIT_REPOSITORY https://github.com/CLIUtils/CLI11.git
    GIT_TAG        v2.4.2
    GIT_SHALLOW    TRUE
)

FetchContent_Declare(
    doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG        v2.4.11
    GIT_SHALLOW    TRUE
)

FetchContent_Declare(
    httplib
    GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
    GIT_TAG        v0.48.0
    GIT_SHALLOW    TRUE
)

# stb não tem CMakeLists: só baixamos os headers (stb_image_write e stb_easy_font)
FetchContent_Declare(
    stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG        master
    GIT_SHALLOW    TRUE
)

set(CLI11_PRECOMPILED OFF CACHE BOOL "" FORCE)

# o servidor só precisa de HTTP simples: sem compressão nem TLS
set(HTTPLIB_USE_OPENSSL_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
set(HTTPLIB_USE_ZLIB_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
set(HTTPLIB_USE_BROTLI_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
set(HTTPLIB_USE_ZSTD_IF_AVAILABLE OFF CACHE BOOL "" FORCE)

# o build com MinGW não expõe GetAddrInfoExCancel de forma confiável
if(MINGW)
    set(HTTPLIB_USE_NON_BLOCKING_GETADDRINFO OFF CACHE BOOL "" FORCE)
endif()

FetchContent_MakeAvailable(nlohmann_json cli11 doctest httplib stb)

add_library(stb INTERFACE)
target_include_directories(stb SYSTEM INTERFACE ${stb_SOURCE_DIR})

# núcleo: motor, políticas e saídas (usado pelo simso e pelos testes)
file(GLOB CORE_SOURCES CONFIGURE_DEPENDS
    internals/*.h
    internals/*.cc
    schedulers/*.h
    schedulers/*.cc
    output/*.h
    output/*.cc
)

add_library(simso_core STATIC ${CORE_SOURCES})
target_include_directories(simso_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(simso_core
    PUBLIC  nlohmann_json::nlohmann_json
    PRIVATE stb
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(simso_core PRIVATE -Wall -Wextra)
endif()

add_executable(simso cli.cc)
target_link_libraries(simso PRIVATE simso_core CLI11::CLI11)
set_target_properties(simso PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

# servidor HTTP usado pela interface web (POST /simulate)
find_package(Threads REQUIRED)
add_executable(server server.cc)
target_link_libraries(server PRIVATE simso_core httplib::httplib Threads::Threads)
set_target_properties(server PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

option(SIMSO_BUILD_TESTS "compila os testes automáticos" ON)
if(SIMSO_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
