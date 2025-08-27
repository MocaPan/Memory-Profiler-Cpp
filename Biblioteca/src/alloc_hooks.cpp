#include "memprof/registry.hpp"      // on_alloc / on_free (API del registro)
#include <new>                        // std::bad_alloc (excepción que lanza new si falla)
#include <cstdlib>                    // std::malloc / std::free (backend “crudo” de memoria)

// --- Guardia de reentrancia por hilo ---
// Evita recursión: si el propio registro (unordered_map/mutex) asigna memoria
// dentro de on_alloc/on_free, no queremos volver a entrar a estos operadores.
namespace {
    thread_local bool g_in_hook = false;  // Flag por hilo: "estoy dentro del hook"

    struct HookScope {
        HookScope()  { g_in_hook = true;  } // Al entrar al operador → activa el flag
        ~HookScope() { g_in_hook = false; } // Al salir (siempre) → desactiva el flag
    };
}

// --- Sobrecargas globales mínimas: new/delete y new[]/delete[] ---

void* operator new(std::size_t size) {
    if (size == 0) size = 1;                 // Normalizar tamaño 0 (permitido por estándar)
    if (g_in_hook) {                         // Si ya estamos dentro del hook (reentrancia)
        void* p = std::malloc(size);         // Reservar sin registrar (camino "crudo")
        if (!p) throw std::bad_alloc();      // Si falla, lanzar bad_alloc (contrato de new)
        return p;                            // Devolver el puntero
    }
    HookScope scope;                         // Activar guardia de reentrancia en este scope
    void* p = std::malloc(size);             // Reservar memoria real
    if (!p) throw std::bad_alloc();          // Lanzar si falla
    memprof::on_alloc(p, size);              // Registrar la asignación
    return p;                                // Devolver el puntero al usuario
}

void operator delete(void* ptr) noexcept {   // delete nunca debe lanzar (noexcept)
    if (!ptr) return;                        // Liberar null es no-op
    if (g_in_hook) {                         // Si estamos dentro del hook (reentrancia)
        std::free(ptr);                      // Liberar “en crudo” y salir
        return;
    }
    HookScope scope;                         // Activar guardia en este scope
    memprof::on_free(ptr);                   // Desregistrar el bloque
    std::free(ptr);                          // Liberar la memoria real
}

void* operator new[](std::size_t size) {
    if (size == 0) size = 1;                 // Normalizar tamaño 0
    if (g_in_hook) {                         // Reentrancia: camino crudo
        void* p = std::malloc(size);
        if (!p) throw std::bad_alloc();
        return p;
    }
    HookScope scope;                         // Activar guardia
    void* p = std::malloc(size);             // Reservar real
    if (!p) throw std::bad_alloc();          // Lanzar si falla
    memprof::on_alloc(p, size);              // Registrar
    return p;                                // Devolver
}

void operator delete[](void* ptr) noexcept { // delete[] tampoco debe lanzar
    if (!ptr) return;                        // No-op para null
    if (g_in_hook) {                         // Reentrancia: liberar crudo
        std::free(ptr);
        return;
    }
    HookScope scope;                         // Activar guardia
    memprof::on_free(ptr);                   // Desregistrar
    std::free(ptr);                          // Liberar real
}
