#include "memprof/registry.hpp"  // on_alloc / on_free
#include <new>      // std::bad_alloc
#include <cstdlib>  // std::malloc, std::free

// Guard reentrante por hilo para evitar recursión cuando el registro
// (unordered_map, mutex, etc.) hace allocations internamente.
namespace {
    thread_local bool g_in_hook = false;

    struct HookScope {
        HookScope()  { g_in_hook = true;  }
        ~HookScope() { g_in_hook = false; }
    };
}

// --- Operadores globales básicos ---

void* operator new(std::size_t size) {
    if (size == 0) size = 1;
    if (g_in_hook) {                          // camino “crudo” sin registrar
        void* p = std::malloc(size);
        if (!p) throw std::bad_alloc();
        return p;
    }
    HookScope scope;                           // evita recursión
    void* p = std::malloc(size);
    if (!p) throw std::bad_alloc();
    memprof::on_alloc(p, size);                // registra
    return p;
}

void operator delete(void* ptr) noexcept {
    if (!ptr) return;
    if (g_in_hook) {                           // camino “crudo” sin registrar
        std::free(ptr);
        return;
    }
    HookScope scope;                           // evita recursión
    memprof::on_free(ptr);                     // desregistra
    std::free(ptr);
}

void* operator new[](std::size_t size) {
    if (size == 0) size = 1;
    if (g_in_hook) {
        void* p = std::malloc(size);
        if (!p) throw std::bad_alloc();
        return p;
    }
    HookScope scope;
    void* p = std::malloc(size);
    if (!p) throw std::bad_alloc();
    memprof::on_alloc(p, size);
    return p;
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
