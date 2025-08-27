#pragma once
#include <cstddef>
#include <cstdint>
#include <iosfwd>

namespace memprof {

    // Información que guardamos de cada asignación viva
    struct BlockInfo {
        void*        addr = nullptr;
        std::size_t  size = 0;
        const char*  file = nullptr;     // opcional (futuro)
        int          line = 0;           // opcional (futuro)
        const char*  type_tag = nullptr; // opcional (futuro)
        std::uint64_t timestamp_ns = 0;  // para timeline/GUI
    };

    // Hooks del “backend” de registro (los llaman los operadores)
    void on_alloc(void* addr, std::size_t size, const char* file = nullptr, int line = 0, const char* type_tag = nullptr);
    void on_free(void* addr);

    // Métricas rápidas (útiles para pruebas)
    std::size_t live_blocks();
    std::size_t live_bytes();

    // Debug opcional (vuelca el estado a un stream)
    void dump_state_to_stream(std::ostream& os);

} // namespace memprof
