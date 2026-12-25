cmake_minimum_required(VERSION 3.22)
project(sonotank VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Quick QuickControls2 Svg Concurrent Test)
find_package(PkgConfig REQUIRED)
pkg_check_modules(PULSE REQUIRED IMPORTED_TARGET libpulse-simple libpulse)

add_library(sonotank_core STATIC
    src/wave_engine.h
    src/wave_engine.cpp
    src/audio_io.h
    src/audio_io.cpp
    src/tank_canvas.h
    src/tank_canvas.cpp
    src/scope_view.h
    src/scope_view.cpp
    src/controller.h
    src/controller.cpp
)

target_include_directories(sonotank_core PUBLIC src)
target_compile_options(sonotank_core PRIVATE -Wall -Wextra -Wpedantic $<$<CONFIG:Release>:-O3 -ffast-math>)
target_link_libraries(sonotank_core PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Svg
    Qt6::Concurrent
    PkgConfig::PULSE
)

add_executable(sonotank
    src/main.cpp
    src/resources.qrc
)
target_compile_options(sonotank PRIVATE -Wall -Wextra -Wpedantic $<$<CONFIG:Release>:-O3>)
target_link_libraries(sonotank PRIVATE sonotank_core)

install(TARGETS sonotank RUNTIME DESTINATION bin)
install(FILES share/sonotank.desktop DESTINATION share/applications)
install(FILES share/sonotank.svg DESTINATION share/icons/hicolor/scalable/apps)

enable_testing()
add_executable(sonotank_tests tests/wave_engine_tests.cpp)
target_compile_options(sonotank_tests PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(sonotank_tests PRIVATE sonotank_core Qt6::Test)
add_test(NAME sonotank_tests COMMAND sonotank_tests)
set_tests_properties(sonotank_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
