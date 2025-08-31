# Versión mínima de CMake y definición del proyecto.
cmake_minimum_required(VERSION 3.21)
project(MemoryProfiler LANGUAGES CXX)

# --- Configuración del Compilador ---
# Se establece C++20 como el estándar requerido para el proyecto.
# CMAKE_CXX_EXTENSIONS OFF asegura que se use C++ estándar (ej. c++20)
# en lugar de extensiones del compilador (ej. gnu++20).
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# --- Definición de la Librería ---
# Se crea una librería estática llamada "MemProf".
# Una librería estática se compila y se incrusta directamente en el ejecutable final.
add_library(MemProf STATIC
        src/registry.cpp
        src/alloc_hooks.cpp
)

# --- Visibilidad de Headers ---
# Se especifica que el directorio "include" contiene los headers públicos de la librería.
# PUBLIC significa que cualquier ejecutable que enlace contra "MemProf"
# automáticamente tendrá acceso a este directorio de headers.
target_include_directories(MemProf PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# --- Ejecutables de Ejemplo ---
# Se define un ejecutable para probar el caso sin fugas.
add_executable(example_ok examples/ok_run.cpp)
# Se enlaza el ejecutable con nuestra librería.
target_link_libraries(example_ok PRIVATE MemProf)

# Se define un ejecutable para probar la detección de fugas.
add_executable(example_leaky examples/leaky_run.cpp)
target_link_libraries(example_leaky PRIVATE MemProf)