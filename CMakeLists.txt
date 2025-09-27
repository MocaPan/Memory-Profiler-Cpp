cmake_minimum_required(VERSION 3.16)
project(MemoryProfilerGUI LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Activar moc/auto uic/autorcc
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Si usas Qt6 (tienes Qt 6.9.2):
find_package(Qt6 COMPONENTS Widgets Network Charts OpenGL OpenGLWidgets REQUIRED)

# Lista TODOS los fuentes y headers que tienes en src
add_executable(${PROJECT_NAME}
        src/main.cpp
        src/MainWindow.cpp
        src/MainWindow.h
        src/DataModel.cpp
        src/DataModel.h
        src/ProfilerServer.cpp
        src/ProfilerServer.h
        src/MemTableModel.cpp
        src/MemTableModel.h
        src/AllocByFileModel.cpp
        src/AllocByFileModel.h
        src/MemoryMapModel.cpp
        src/MemoryMapModel.h
)

target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_link_libraries(${PROJECT_NAME}
        PRIVATE
        Qt6::Widgets
        Qt6::Network
        Qt6::Charts
        Qt6::OpenGL
        Qt6::OpenGLWidgets
)
