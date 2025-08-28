#include "memprof/registry.hpp"  // on_alloc / on_free
#include <new>      // std::bad_alloc
#include <cstdlib>  // std::malloc, std::free

// Guard reentrante por hilo para evitar recursión (cuando el registro asigna internamente)
namespace {
    thread_local bool g_in_hook = false;

    struct HookScope {
        HookScope()  { g_in_hook = true;  }
        ~HookScope() { g_in_hook = false; }
    };
}

// ----------------- new / delete (escalares) -----------------

void* operator new(std::size_t size) {
    if (size == 0) size = 1;
    if (g_in_hook) {
        void* ptr = std::malloc(size);
        if (!ptr) throw std::bad_alloc();
        return ptr;
    }
    HookScope scope;
    void* ptr = std::malloc(size);
    if (!ptr) throw std::bad_alloc();
    memprof::on_alloc(ptr, size);
    return ptr;
}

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

// C++14 sized deallocation (escalares)
void operator delete(void* ptr, std::size_t) noexcept {
    // Delegamos al delete “normal” para centralizar la lógica (registro + free)
    operator delete(ptr);
}

// ----------------- new[] / delete[] (arreglos) -----------------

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

// C++14 sized deallocation (arreglos)
void operator delete[](void* ptr, std::size_t) noexcept {
    // Igual que arriba: delegamos
    operator delete[](ptr);
}
