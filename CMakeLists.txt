cmake_minimum_required(VERSION 3.16)
project(RhythmDash VERSION 0.1.0)


set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
add_compile_options(/utf-8)  # MSVC: 源码用 UTF-8 编码
set(CMAKE_PREFIX_PATH "C:/Qt/6.11.1/msvc2022_64")

find_package(Qt6 REQUIRED COMPONENTS
    Widgets
    Multimedia
    Svg
)

add_executable(RhythmDash
    src/main.cpp
    src/MainWindow.h src/MainWindow.cpp
    src/Player.h src/Player.cpp
    src/ScrollingBackground.h src/ScrollingBackground.cpp
    src/GameEntity.h src/GameEntity.cpp
    src/GameScene.h src/GameScene.cpp
    src/AudioPlayer.h src/AudioPlayer.cpp
    src/PauseOverlay.h src/PauseOverlay.cpp
    src/PixelArt.h src/PixelArt.cpp
    src/GameParticle.h src/GameParticle.cpp
    src/MenuParticles.h src/MenuParticles.cpp
    src/ChartGenerator.h src/ChartGenerator.cpp
    src/ImportProgressDialog.h src/ImportProgressDialog.cpp
    src/ResultScreen.h src/ResultScreen.cpp
)

target_link_libraries(RhythmDash PRIVATE
    Qt6::Widgets
    Qt6::Multimedia
    Qt6::Svg
)
