cmake_minimum_required(VERSION 3.19.2)

if(NOT DEFINED HJ_VERSION)
    set(HJ_VERSION "1.0.10")
endif()

# set environment param
project(hj 
    VERSION ${HJ_VERSION}
    DESCRIPTION "Modern C++ Library for C++17 and above"
    LANGUAGES C CXX
)

# set options
option(ASAN "Enable AddressSanitizer" OFF)
option(BUILD_TEST "Build the tests and benchmarks" OFF)
option(BUILD_LIB "Build the hj library" OFF)

# Feature options for vcpkg features (manually set by user)
option(HJ_ENABLE_GRPC "Enable gRPC support" OFF)
option(HJ_ENABLE_LIC "Enable license support" OFF)
option(HJ_ENABLE_SINGLETON "Enable singleton support" OFF)
option(HJ_ENABLE_TIMER "Enable timer support" OFF)
option(HJ_ENABLE_HTTP "Enable HTTP support" OFF)
option(HJ_ENABLE_HTTPS "Enable HTTPS support" OFF)
option(HJ_ENABLE_ZMQ "Enable ZMQ support" OFF)
option(HJ_ENABLE_UNIT_TEST "Enable unit test support" OFF)
option(HJ_ENABLE_BENCHMARK "Enable benchmark support" OFF)
option(HJ_ENABLE_CRASH "Enable crash trace support" OFF)
option(HJ_ENABLE_TELEMETRY "Enable telemetry support" OFF)
option(HJ_ENABLE_SYNC "Enable sync module support" OFF)
option(HJ_ENABLE_OPTIONS "Enable param parse support" OFF)
option(HJ_ENABLE_PDF "Enable pdf support" OFF)
option(HJ_ENABLE_FIX "Enable fix protocol support" OFF)
option(HJ_ENABLE_MATH "Enable math module support" OFF)
option(HJ_ENABLE_LOG "Enable log module support" OFF)
option(HJ_ENABLE_USB_BT "Enable usb bluetooth support" OFF)
option(HJ_ENABLE_GPU "Enable GPU support" OFF)
option(HJ_ENABLE_XML "Enable XML support" OFF)
option(HJ_ENABLE_PROTOBUF "Enable Protobuf support" OFF)
option(HJ_ENABLE_YAML "Enable YAML support" OFF)
option(HJ_ENABLE_FLATBUFFER "Enable flatbuffer support" OFF)
option(HJ_ENABLE_SQLITE "Enable SQLite support" OFF)
option(HJ_ENABLE_REDIS "Enable Redis support" OFF)
option(HJ_ENABLE_CK "Enable click house support" OFF)
option(HJ_ENABLE_CRYPTO "Enable crypto support" OFF)
option(HJ_ENABLE_GZIP "Enable gzip support" OFF)
option(HJ_ENABLE_BEHAVIOR_TREE "Enable behavior tree support" OFF)
option(HJ_ENABLE_QRCODE "Enable QR code support" OFF)
option(HJ_ENABLE_VECTOR_INDEX "Enable vector index support" OFF)
option(HJ_ENABLE_LLAMA "Enable llama.cpp support" OFF)
option(HJ_ENABLE_ASR "Enable whisper-cpp support" OFF)

# import vcpkg module
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    if(DEFINED ENV{VCPKG_ROOT})
        set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE STRING "Vcpkg toolchain file")
        message(STATUS "Using vcpkg toolchain: ${CMAKE_TOOLCHAIN_FILE}")
    endif()
endif()

# set c++ version
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# for boost/stacktrace
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DBOOST_STACKTRACE_GNU_SOURCE_NOT_REQUIRED=1")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DBOOST_STACKTRACE_GNU_SOURCE_NOT_REQUIRED=1")

# build type
if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()
if (CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_definitions(-DDEBUG)
endif()

# enable asan check
if (ASAN)
    if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic -Wno-volatile")
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=address -g")
        set(CMAKE_LINKER_FLAGS "${CMAKE_LINKER_FLAGS} -fsanitize=address")
    elseif (CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        if (MSVC_VERSION GREATER_EQUAL 1928)
            set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /W4 /WX")
            set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /fsanitize=address /Zi")
            set(CMAKE_LINKER_FLAGS "${CMAKE_LINKER_FLAGS} /fsanitize=address")
        else()
            message(WARNING "ASAN requires Visual Studio 2019 version 16.9 (MSVC 19.28) or newer. ASAN will be disabled.")
        endif()
    endif()
endif()

# build lib
if (BUILD_LIB)
    # DODO
endif()

# build test
if (BUILD_TEST)
    enable_testing()

    add_subdirectory(tests)
endif()

# build benchmark
if (BUILD_BENCH)
    add_subdirectory(benchs)
endif()

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

set(HJ_VERSION ${HJ_VERSION})

add_library(hj INTERFACE)
target_include_directories(hj INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/hj>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_compile_definitions(hj INTERFACE
    $<$<BOOL:${HJ_ENABLE_GRPC}>:HJ_ENABLE_GRPC>
    $<$<BOOL:${HJ_ENABLE_LIC}>:HJ_ENABLE_LIC>
    $<$<BOOL:${HJ_ENABLE_SINGLETON}>:HJ_ENABLE_SINGLETON>
    $<$<BOOL:${HJ_ENABLE_TIMER}>:HJ_ENABLE_TIMER>
    $<$<BOOL:${HJ_ENABLE_HTTP}>:HJ_ENABLE_HTTP>
    $<$<BOOL:${HJ_ENABLE_HTTPS}>:HJ_ENABLE_HTTPS>
    $<$<BOOL:${HJ_ENABLE_ZMQ}>:HJ_ENABLE_ZMQ>
    $<$<BOOL:${HJ_ENABLE_UNIT_TEST}>:HJ_ENABLE_UNIT_TEST>
    $<$<BOOL:${HJ_ENABLE_BENCHMARK}>:HJ_ENABLE_BENCHMARK>
    $<$<BOOL:${HJ_ENABLE_CRASH}>:HJ_ENABLE_CRASH>
    $<$<BOOL:${HJ_ENABLE_TELEMETRY}>:HJ_ENABLE_TELEMETRY>
    $<$<BOOL:${HJ_ENABLE_SYNC}>:HJ_ENABLE_SYNC>
    $<$<BOOL:${HJ_ENABLE_OPTIONS}>:HJ_ENABLE_OPTIONS>
    $<$<BOOL:${HJ_ENABLE_PDF}>:HJ_ENABLE_PDF>
    $<$<BOOL:${HJ_ENABLE_FIX}>:HJ_ENABLE_FIX>
    $<$<BOOL:${HJ_ENABLE_MATH}>:HJ_ENABLE_MATH>
    $<$<BOOL:${HJ_ENABLE_LOG}>:HJ_ENABLE_LOG>
    $<$<BOOL:${HJ_ENABLE_USB_BT}>:HJ_ENABLE_USB_BT>
    $<$<BOOL:${HJ_ENABLE_GPU}>:HJ_ENABLE_GPU>
    $<$<BOOL:${HJ_ENABLE_XML}>:HJ_ENABLE_XML>
    $<$<BOOL:${HJ_ENABLE_PROTOBUF}>:HJ_ENABLE_PROTOBUF>
    $<$<BOOL:${HJ_ENABLE_YAML}>:HJ_ENABLE_YAML>
    $<$<BOOL:${HJ_ENABLE_FLATBUFFER}>:HJ_ENABLE_FLATBUFFER>
    $<$<BOOL:${HJ_ENABLE_SQLITE}>:HJ_ENABLE_SQLITE>
    $<$<BOOL:${HJ_ENABLE_REDIS}>:HJ_ENABLE_REDIS>
    $<$<BOOL:${HJ_ENABLE_CK}>:HJ_ENABLE_CK>
    $<$<BOOL:${HJ_ENABLE_CRYPTO}>:HJ_ENABLE_CRYPTO>
    $<$<BOOL:${HJ_ENABLE_GZIP}>:HJ_ENABLE_GZIP>
    $<$<BOOL:${HJ_ENABLE_BEHAVIOR_TREE}>:HJ_ENABLE_BEHAVIOR_TREE>
    $<$<BOOL:${HJ_ENABLE_QRCODE}>:HJ_ENABLE_QRCODE>
    $<$<BOOL:${HJ_ENABLE_VECTOR_INDEX}>:HJ_ENABLE_VECTOR_INDEX>
    $<$<BOOL:${HJ_ENABLE_LLAMA}>:HJ_ENABLE_LLAMA>
    $<$<BOOL:${HJ_ENABLE_ASR}>:HJ_ENABLE_ASR>
    $<$<BOOL:${HJ_ENABLE_CV}>:HJ_ENABLE_CV>
)

configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmakes/hjConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/hjConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_DATADIR}/hj
    # Passes the includedir install path
    PATH_VARS CMAKE_INSTALL_FULL_INCLUDEDIR
)
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/hjConfigVersion.cmake
    VERSION ${HJ_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/hjConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/hjConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_DATADIR}/hj
)

install(DIRECTORY hj/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/hj)

install(TARGETS hj
        EXPORT hjTargets
        INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/hj
)

install(EXPORT hjTargets
    FILE hjTargets.cmake
    DESTINATION ${CMAKE_INSTALL_DATADIR}/hj
)