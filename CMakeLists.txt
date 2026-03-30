cmake_minimum_required(VERSION 3.16)
project(PianoHammer VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Find Qt5
find_package(Qt5 REQUIRED COMPONENTS Core Widgets Gui)

# Find required packages
find_package(PkgConfig REQUIRED)
pkg_check_modules(SNDFILE REQUIRED sndfile)
pkg_check_modules(PORTAUDIO REQUIRED portaudio-2.0)
pkg_check_modules(AUBIO REQUIRED aubio)

# FFmpeg libraries for MP3/other format support
pkg_check_modules(AVFORMAT REQUIRED libavformat)
pkg_check_modules(AVCODEC REQUIRED libavcodec)
pkg_check_modules(SWRESAMPLE REQUIRED libswresample)
pkg_check_modules(AVUTIL REQUIRED libavutil)

# Source files
set(SOURCES
    main.cpp
    MainWindow.cpp
    AudioEngine.cpp
    WaveformWidget.cpp
    SpectrumWidget.cpp
)

set(HEADERS
    MainWindow.h
    AudioEngine.h
    WaveformWidget.h
    SpectrumWidget.h
)

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE
    ${SNDFILE_INCLUDE_DIRS}
    ${PORTAUDIO_INCLUDE_DIRS}
    ${AUBIO_INCLUDE_DIRS}
    ${AVFORMAT_INCLUDE_DIRS}
    ${AVCODEC_INCLUDE_DIRS}
    ${SWRESAMPLE_INCLUDE_DIRS}
    ${AVUTIL_INCLUDE_DIRS}
)

# Link libraries
target_link_libraries(${PROJECT_NAME}
    Qt5::Core
    Qt5::Widgets
    Qt5::Gui
    ${SNDFILE_LIBRARIES}
    ${PORTAUDIO_LIBRARIES}
    ${AUBIO_LIBRARIES}
    ${AVFORMAT_LIBRARIES}
    ${AVCODEC_LIBRARIES}
    ${SWRESAMPLE_LIBRARIES}
    ${AVUTIL_LIBRARIES}
    m
)

# Installation
install(TARGETS ${PROJECT_NAME} DESTINATION bin)
