#pragma once
#include <cstddef> // Para std::size_t
#include <new>     // Para std::bad_alloc (necesario para la signatura de C++17+)

// --- DECLARACIONES DE SOBRECARGAS GLOBALES ---
// Hacemos que las firmas de nuestras funciones sean visibles para el compilador
// en cualquier archivo que incluya este header.

// Sobrecargas con file/line (Placement New)
void* operator new(std::size_t size, const char* file, int line);
void* operator new[](std::size_t size, const char* file, int line);

// Sobrecargas estándar
void* operator new(std::size_t size);
void* operator new[](std::size_t size);

// Sobrecargas de delete
void operator delete(void* ptr) noexcept;
void operator delete[](void* ptr) noexcept;
void operator delete(void* ptr, std::size_t size) noexcept;
void operator delete[](void* ptr, std::size_t size) noexcept;

// Sobrecargas de delete para placement new
void operator delete(void* ptr, const char* file, int line) noexcept;
void operator delete[](void* ptr, const char* file, int line) noexcept;


// --- MACRO DE INSTRUMENTALIZACIÓN ---
// Esta es la "magia". Redefine 'new' para que llame a nuestra sobrecarga
// de placement new, inyectando automáticamente el archivo y la línea.
#define new new(__FILE__, __LINE__)

namespace memprof {
    // El namespace puede quedar como anclaje documental.
}