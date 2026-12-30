cmake_minimum_required(VERSION 3.20)
project(macos_runtime_cpp VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

option(BUILD_TESTING "Build MacOSShimQtTest helper library" ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Network DBus)

add_library(MacOSShimQt SHARED
    src/MacOSShim.cpp
    src/MacChrome.hpp
)

target_include_directories(MacOSShimQt PUBLIC src)
target_compile_options(MacOSShimQt PRIVATE -g -O1)
target_link_libraries(MacOSShimQt PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets Qt6::DBus)

if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_library(MacOSShimQtTest SHARED
        src/MacOSShimTest.cpp
    )
    target_include_directories(MacOSShimQtTest PUBLIC src)
    target_compile_options(MacOSShimQtTest PRIVATE -g -O1)
    target_link_libraries(MacOSShimQtTest PRIVATE MacOSShimQt Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Test)
endif()

add_executable(macos-runtime-cpp
    src/main.cpp
    src/MacChrome.hpp
    src/XcodeConsoleWindow.hpp
)

target_include_directories(macos-runtime-cpp PRIVATE src)
target_link_libraries(macos-runtime-cpp PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Network)

install(TARGETS macos-runtime-cpp RUNTIME DESTINATION bin)
install(TARGETS MacOSShimQt LIBRARY DESTINATION lib)
install(FILES src/MacOSShim.h src/MacOSShimTest.h src/module.modulemap DESTINATION include/MacOSShimC)
