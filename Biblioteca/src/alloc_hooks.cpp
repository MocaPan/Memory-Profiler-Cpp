#include "memprof/registry.hpp"
#include <new>      // std::bad_alloc
#include <cstdlib>  // std::malloc, std::free

namespace memprof { namespace detail {
// Flag por hilo para evitar recursión cuando el registro interno hace allocs
thread_local bool g_in_hook = false;

struct HookScope {
    HookScope()  { g_in_hook = true;  }
    ~HookScope() { g_in_hook = false; }
};
}} // namespace memprof::detail

// --- Operadores globales ---
// Nota: usamos std::malloc/std::free como backend “crudo” para no disparar de nuevo los hooks.

void* operator new(std::size_t size) {
    if (size == 0) size = 1;
    if (memprof::detail::g_in_hook) {
        void* p = std::malloc(size);
        if (!p) throw std::bad_alloc();
        return p;
    }
    memprof::detail::HookScope scope;
    void* p = std::malloc(size);
    if (!p) throw std::bad_alloc();
    memprof::on_alloc(p, size, nullptr, 0, nullptr);
    return p;
}

void operator delete(void* ptr) noexcept {
    if (!ptr) return;
    if (memprof::detail::g_in_hook) {
        std::free(ptr);
        return;
    }
    memprof::detail::HookScope scope;
    memprof::on_free(ptr);
    std::free(ptr);
}

void* operator new[](std::size_t size) {
    if (size == 0) size = 1;
    if (memprof::detail::g_in_hook) {
        void* p = std::malloc(size);
        if (!p) throw std::bad_alloc();
        return p;
    }
    memprof::detail::HookScope scope;
    void* p = std::malloc(size);
    if (!p) throw std::bad_alloc();
    memprof::on_alloc(p, size, nullptr, 0, nullptr);
    return p;
}

void operator delete[](void* ptr) noexcept {
    if (!ptr) return;
    if (memprof::detail::g_in_hook) {
        std::free(ptr);
        return;
    }
    memprof::detail::HookScope scope;
    memprof::on_free(ptr);
    std::free(ptr);
}

// Variantes “sized delete” para suprimir warnings en algunos compiladores
void operator delete(void* p, std::size_t) noexcept { operator delete(p); }
void operator delete[](void* p, std::size_t) noexcept { operator delete[](p); }
