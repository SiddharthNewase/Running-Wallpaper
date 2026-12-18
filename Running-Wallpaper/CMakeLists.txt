cmake_minimum_required(VERSION 3.20)

project(RunningWallpaper
    VERSION 0.1.0
    LANGUAGES C
)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(RunningWallpaper WIN32
    src/main.c
    src/video/video_player.c
    src/video/d3d_renderer.c
)
target_compile_options(RunningWallpaper PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

target_link_libraries(RunningWallpaper PRIVATE
    user32
    gdi32
    comdlg32
    ole32
    mfplat
    mfreadwrite
    mfuuid
    d3d11
    dxgi
    d3dcompiler
)
