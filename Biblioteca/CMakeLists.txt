cmake_minimum_required(VERSION 3.21)
project(Biblioteca LANGUAGES CXX)

# Configuración del estándar de C++
set(CMAKE_CXX_STANDARD 20)           # Usar C++20
set(CMAKE_CXX_STANDARD_REQUIRED ON)  # Obliga a que se use exactamente C++20 (no permite bajar a C++17, etc.)
set(CMAKE_CXX_EXTENSIONS OFF)        # Evita extensiones específicas del compilador (ej. gnu++20), usamos solo estándar puro

# ===== Librería estática =====
add_library(Biblioteca STATIC
        src/registry.cpp
        src/alloc_hooks.cpp
        # (los .hpp no son obligatorios aquí; se incluyen vía include dirs)
)

# Exporta carpeta de headers (para #include "memprof/...")
target_include_directories(Biblioteca PUBLIC
        ${CMAKE_SOURCE_DIR}/include
)

# ===== Ejecutables de prueba =====
add_executable(example_ok examples/ok_run.cpp
)
target_link_libraries(example_ok PRIVATE Biblioteca)

add_executable(example_leaky examples/leaky_run.cpp
)
target_link_libraries(example_leaky PRIVATE Biblioteca)
