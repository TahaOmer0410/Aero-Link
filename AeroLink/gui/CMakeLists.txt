# AeroLink raylib GUI (CMake project).
# Uses the prebuilt raylib in ../external/raylib (raylib 5.5, mingw-w64).
#   cmake -S gui -B build-gui -G "MinGW Makefiles" -DCMAKE_C_COMPILER=D:/w64devkit/bin/gcc.exe -DCMAKE_CXX_COMPILER=D:/w64devkit/bin/g++.exe
#   cmake --build build-gui
# On Linux/macOS, install raylib and pass -DRAYLIB_DIR=<prefix> or rely on find_package(raylib).
cmake_minimum_required(VERSION 3.16)
project(AeroLinkGUI LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CORE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/..)

add_executable(AeroLinkGUI WIN32
    main.cpp
    App.cpp
    Ui.cpp
    ${CORE_DIR}/src/Utils.cpp
    ${CORE_DIR}/src/MinHeap.cpp
    ${CORE_DIR}/src/Trie.cpp
    ${CORE_DIR}/src/Graph.cpp
    ${CORE_DIR}/src/BookingSystem.cpp
    ${CORE_DIR}/src/CSVHandler.cpp
    ${CORE_DIR}/src/Benchmark.cpp
)
target_include_directories(AeroLinkGUI PRIVATE ${CORE_DIR}/include)

if(WIN32 AND EXISTS ${CORE_DIR}/external/raylib/lib/libraylib.a)
    # The prebuilt raylib is 64-bit mingw-w64; the old 32-bit MinGW (GCC 6.3) cannot link it.
    if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8 OR NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        message(FATAL_ERROR
            "external/raylib needs a 64-bit mingw-w64 g++ (e.g. D:/w64devkit/bin/g++.exe), "
            "but CMake is using ${CMAKE_CXX_COMPILER}. Delete the build folder and configure with "
            "-DCMAKE_CXX_COMPILER=D:/w64devkit/bin/g++.exe -DCMAKE_C_COMPILER=D:/w64devkit/bin/gcc.exe")
    endif()
    target_include_directories(AeroLinkGUI PRIVATE ${CORE_DIR}/external/raylib/include)
    target_link_libraries(AeroLinkGUI PRIVATE ${CORE_DIR}/external/raylib/lib/libraylib.a opengl32 gdi32 winmm)
    target_link_options(AeroLinkGUI PRIVATE -static)
else()
    find_package(raylib 5.0 REQUIRED)
    target_link_libraries(AeroLinkGUI PRIVATE raylib)
endif()
