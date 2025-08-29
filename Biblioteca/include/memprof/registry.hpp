#pragma once                      // Evita que este header se incluya más de una vez
#include <cstddef>                // Declara std::size_t (tamaño de bloques)
#include <cstdint>                // Declara enteros de ancho fijo (std::uint64_t)
#include <filesystem>
#include <iosfwd>                 // Forward-declare de std::ostream (sin incluir <iostream> completo)




namespace memprof {               // Namespace público de la librería (evita colisiones de nombres)

    // ---------- Datos que guardamos por cada asignación viva ----------
    struct BlockInfo {
        void*        addr = nullptr;  // Dirección del bloque asignado
        std::size_t  size = 0;        // Tamaño en bytes de la asignación
        const char*  file = nullptr;  // (Reservado p/futuro) archivo origen de la asignación
        int          line = 0;        // (Reservado p/futuro) línea de código
        const char*  type_tag = nullptr; // (Reservado p/futuro) etiqueta de tipo/uso
        std::uint64_t timestamp_ns = 0;  // Marca de tiempo (ns) para timeline/GUI
    };

    // ---------- API del registro (la llaman los hooks) ----------
    void on_alloc(void* addr, std::size_t size,               // Registrar nueva asignación
                  const char* file = nullptr, int line = 0,   // (parámetros extra opcionales)
                  const char* type_tag = nullptr);

    void on_free(void* addr);                                 // Registrar liberación de memoria

    // ---------- Métricas rápidas ----------
    std::size_t live_blocks();                                // Nº actual de bloques vivos
    std::size_t live_bytes();
    void report_leaks(std::ostream& os);

    // ---------- Depuración ----------
    void report_state(std::ostream& os);              // Vuelca el estado actual al stream

} // namespace memprof
