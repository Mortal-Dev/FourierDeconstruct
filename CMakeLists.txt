cmake_minimum_required(VERSION 3.28)
project(FourierDeconstruct)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Multimedia Test)

find_package(FFTW3 CONFIG REQUIRED)

add_executable(FourierDeconstruct src/app/main.cpp
        src/ui/MainWindow.cpp
        src/ui/MainWindow.h
        src/ui/widgets/WaveformWidget.cpp
        src/ui/widgets/WaveformWidget.h
        src/dsp/Decomposer.cpp
        src/dsp/Decomposer.h
        src/audio/AudioPlayer.cpp
        src/audio/AudioPlayer.h
        src/audio/AudioPlayer.h
        src/dsp/Session.cpp
        src/dsp/Session.h
        src/ui/widgets/WaveEditorWidget.cpp
        src/ui/widgets/WaveEditorWidget.h
        src/ui/widgets/SpectrumWidget.cpp
        src/ui/widgets/SpectrumWidget.h
        src/io/ProjectData.cpp
        src/io/ProjectData.h
)
target_link_libraries(FourierDeconstruct PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Multimedia)

if (WIN32)
    add_custom_command(TARGET FourierDeconstruct POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:FourierDeconstruct>/platforms"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:Qt6::QWindowsIntegrationPlugin>"
            "$<TARGET_FILE_DIR:FourierDeconstruct>/platforms"
    )
endif ()

find_path(AUDIOFILE_INCLUDE_DIR "AudioFile.h" PATH_SUFFIXES AudioFile REQUIRED)
target_include_directories(FourierDeconstruct PRIVATE ${AUDIOFILE_INCLUDE_DIR})

target_include_directories(FourierDeconstruct PRIVATE src)
target_link_libraries(FourierDeconstruct PRIVATE FFTW3::fftw3)

# ---- Tests ----
enable_testing()

add_executable(tests
        tests/Tests.cpp
        src/dsp/Decomposer.cpp
        src/dsp/Session.cpp
        src/io/ProjectData.cpp)
target_include_directories(tests PRIVATE src)
target_link_libraries(tests PRIVATE Qt6::Core Qt6::Test FFTW3::fftw3)
add_test(NAME tests COMMAND tests)