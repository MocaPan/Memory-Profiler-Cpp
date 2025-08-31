#include "memprof/registry.hpp"
#include <new>
#include <cstdlib>


namespace {

    thread_local bool g_in_hook = false;

    struct HookScope {
        HookScope()  { g_in_hook = true;  }
        ~HookScope() { g_in_hook = false; }
    };
}



void* operator new(std::size_t size, const char* file, const int line) {
    if (size == 0) size = 1;
    if (g_in_hook) {
        return std::malloc(size);
    }
    HookScope scope;
    void* ptr = std::malloc(size);
    if (!ptr) throw std::bad_alloc();

    memprof::on_alloc(ptr, size, file, line);
    return ptr;
}

void* operator new[](std::size_t size, const char* file, const int line) {
    if (size == 0) size = 1;
    if (g_in_hook) {
        return std::malloc(size);
    }
    HookScope scope;
    void* ptr = std::malloc(size);
    if (!ptr) throw std::bad_alloc();

    memprof::on_alloc(ptr, size, file, line);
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