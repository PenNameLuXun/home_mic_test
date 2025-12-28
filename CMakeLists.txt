cmake_minimum_required(VERSION 3.16)
project(MicWaveformWallpaper LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 COMPONENTS Widgets Multimedia REQUIRED)

add_executable(mic_wallpaper WIN32
  main.cpp
  resources.qrc
)

target_link_libraries(mic_wallpaper PRIVATE Qt6::Widgets Qt6::Multimedia)

# For static builds you may want to set:
# set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static")
# but static linking of Qt requires building Qt statically first.
