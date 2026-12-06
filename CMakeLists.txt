cmake_minimum_required(VERSION 3.21)
project(MetCode VERSION 3.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets)

qt_add_executable(MetCode WIN32
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/theme.cpp
    src/theme.h
    src/splash.cpp
    src/splash.h
    src/snowoverlay.cpp
    src/snowoverlay.h
    src/workspace.cpp
    src/workspace.h
    src/codeeditor.cpp
    src/codeeditor.h
    src/logo.cpp
    src/logo.h
    src/welcome.cpp
    src/welcome.h
    src/widgets.cpp
    src/widgets.h
    src/meteorrunner.cpp
    src/meteorrunner.h
    src/lang/meteor_error.h
    src/lang/meteor_ast.h
    src/lang/meteor_lexer.cpp
    src/lang/meteor_lexer.h
    src/lang/meteor_parser.cpp
    src/lang/meteor_parser.h
    src/lang/meteor_interpreter.cpp
    src/lang/meteor_interpreter.h
    resources/resources.qrc
    resources/app.rc
)

target_link_libraries(MetCode PRIVATE Qt6::Widgets)
if(WIN32)
    target_link_libraries(MetCode PRIVATE dwmapi)
endif()
target_compile_definitions(MetCode PRIVATE NOMINMAX)
set_target_properties(MetCode PROPERTIES
    WIN32_EXECUTABLE TRUE
    OUTPUT_NAME "MetCode"
)

install(TARGETS MetCode RUNTIME DESTINATION .)
