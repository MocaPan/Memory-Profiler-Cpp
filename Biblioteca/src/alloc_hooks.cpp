#include "memprof/registry.hpp"  // on_alloc / on_free
#include <new>      // std::bad_alloc
#include <cstdlib>  // std::malloc, std::free

// Guard reentrante por hilo para evitar recursión
namespace {
    thread_local bool g_in_hook = false;

    struct HookScope {
        HookScope()  { g_in_hook = true;  }
        ~HookScope() { g_in_hook = false; }
    };
}

// --- NUEVOS OVERLOADS CON FILE Y LINE ---

void* operator new(std::size_t size, const char* file, int line) {
    if (size == 0) size = 1;
    if (g_in_hook) {
        return std::malloc(size);
    }
    HookScope scope;
    void* ptr = std::malloc(size);
    if (!ptr) throw std::bad_alloc();
    // Ahora llamamos a on_alloc con la información completa
    memprof::on_alloc(ptr, size, file, line);
    return ptr;
}

void* operator new[](std::size_t size, const char* file, int line) {
    if (size == 0) size = 1;
    if (g_in_hook) {
        return std::malloc(size);
    }
    HookScope scope;
    void* ptr = std::malloc(size);
    if (!ptr) throw std::bad_alloc();
    // Llamamos a on_alloc para arreglos también
    memprof::on_alloc(ptr, size, file, line);
    return ptr;
}


// --- OVERLOADS GLOBALES ESTÁNDAR (SIN CAMBIOS) ---
// Estos se quedan para manejar allocs internos de la STL o código que no use el macro.

// void* operator new(std::size_t size) {
//     if (size == 0) size = 1;
//     if (g_in_hook) {
//         return std::malloc(size);
//     }
//     HookScope scope;
//     void* ptr = std::malloc(size);
//     if (!ptr) throw std::bad_alloc();
//     // Llamamos a on_alloc sin file/line, como antes
//     memprof::on_alloc(ptr, size);
//     return ptr;
// }
//
// void* operator new[](std::size_t size) {
//     if (size == 0) size = 1;
//     if (g_in_hook) {
//         return std::malloc(size);
//     }
//     HookScope scope;
//     void* p = std::malloc(size);
//     if (!p) throw std::bad_alloc();
//     memprof::on_alloc(p, size);
//     return p;
// }

void operator delete(void* ptr) noexcept {
    if (!ptr) return;
    if (g_in_hook) {
        std::free(ptr);
        return;
    }
    HookScope scope;
    memprof::on_free(ptr);
    std::free(ptr);
}

void operator delete(void* ptr, std::size_t) noexcept {
    operator delete(ptr);
}

void operator delete[](void* ptr) noexcept {
    if (!ptr) return;
    if (g_in_hook) {
        std::free(ptr);
        return;
    }
    HookScope scope;
    memprof::on_free(ptr);
    std::free(ptr);
}

void operator delete[](void* ptr, std::size_t) noexcept {
    operator delete[](ptr);
}