cmake_minimum_required(VERSION 3.21)
project(RadialLauncher LANGUAGES CXX)

add_executable(RadialLauncher WIN32
    src/main.cpp
)

target_compile_features(RadialLauncher PRIVATE cxx_std_17)
target_compile_definitions(RadialLauncher PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN)
target_link_libraries(RadialLauncher PRIVATE d2d1 dwrite dwmapi ole32 shell32 windowscodecs)

# Automatically copy the icons folder to the build output directory
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/icons DESTINATION ${CMAKE_CURRENT_BINARY_DIR})