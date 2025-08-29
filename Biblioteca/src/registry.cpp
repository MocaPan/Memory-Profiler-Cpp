#include "memprof/registry.hpp"           // Trae la definición de BlockInfo y la API pública
#include <unordered_map>                   // Contenedor hash para mapear puntero -> BlockInfo
#include <mutex>                           // std::mutex y std::scoped_lock para thread-safety
#include <chrono>                          // std::chrono para timestamps (ns)
#include <iostream>
#include <sstream>
#include <string>
#include <cstdlib>




// --- Detalles internos solo visibles en este archivo ---
namespace {
    using clock = std::chrono::steady_clock;     // Reloj monotónico (no retrocede)
    using ns    = std::chrono::nanoseconds;      // Unidad de tiempo en nanosegundos

    // Mapa de bloques vivos: clave = dirección, valor = información del bloque
    std::unordered_map<void*, memprof::BlockInfo> g_blocks;

    // Mutex para proteger el acceso concurrente al mapa
    std::mutex g_mtx;

    // Función auxiliar: devuelve timestamp actual en ns (uint64)
    std::uint64_t now_ns() {
        auto t = clock::now().time_since_epoch();                      // Duración desde inicio del reloj
        return static_cast<std::uint64_t>(std::chrono::duration_cast<ns>(t).count()); // a ns (uint64)
    }
    void send_to_gui(const std::string& message) {
        // Por ahora, imprimimos a la consola para ver qué se enviaría.
        std::cout << "[PROFILER->GUI] " << message << std::endl;
    }
} // namespace anónimo

// ---------- Implementación de la API pública ----------

void memprof::on_alloc(void* addr, const std::size_t size,
                       const char* file, const int line) {
    if (!addr) return;
    BlockInfo bi;
    bi.addr = addr;
    bi.size = size;
    bi.file = file;
    bi.line = line;
    bi.timestamp_ns = now_ns(); // Asegúrate de que now_ns() esté implementado correctamente
    std::scoped_lock lk(g_mtx);
    g_blocks[addr] = bi;
    std::ostringstream oss;
    oss << "ALLOC;" << addr << ";" << size << ";" << bi.file << ";" << line;
    send_to_gui(oss.str());
}


void memprof::on_free(void* addr) {
    if (!addr) return;
    std::scoped_lock lk(g_mtx);
    g_blocks.erase(addr);
    std::ostringstream oss;
    oss << "FREE;" << addr;
    send_to_gui(oss.str());
}


void memprof::report_state(std::ostream& os) {
    std::scoped_lock lk(g_mtx);  // Asegura que el acceso al mapa sea seguro para hilos

    // Inicializamos las métricas
    std::size_t total_blocks = g_blocks.size();
    std::size_t total_bytes = 0;

    if (total_blocks == 0) {
        os << "No hay bloques vivos en memoria.\n";
        return;  // No es necesario hacer más si no hay bloques.
    }

    // Contamos el tamaño total de los bloques
    for (const auto& [addr, bi] : g_blocks) {
        total_bytes += bi.size;
    }

    // Imprimimos el estado general
    os << "=== MEMPROF STATE ===\n";
    os << "live_blocks=" << total_blocks
       << " live_bytes=" << total_bytes << "\n";

    // Detalles de cada bloque
    os << "Detalles de los bloques:\n";
    for (const auto& [addr, bi] : g_blocks) {
        os << "  * addr=" << addr
           << " size=" << bi.size
           << " file=" << (bi.file ? bi.file : "(null)")
           << ":" << bi.line
           << " ts_ns=" << bi.timestamp_ns
           << "\n";
    }
}
void memprof::report_leaks(std::ostream& os) {
    std::scoped_lock lk(g_mtx);
    if (g_blocks.empty()) {
        os << "No se detectaron fugas de memoria.\n";
        return;
    }

    os << "Se detectaron " << g_blocks.size() << " fugas de memoria:\n";
    std::size_t total_leaked_bytes = 0;
    for (const auto& [addr, info] : g_blocks) {
        os << "  - Fuga en " << info.addr
           << " de " << info.size << " bytes,"
           << " asignada en " << (info.file ? info.file : "N/A")
           << ":" << info.line << "\n";
        total_leaked_bytes += info.size;
    }
    os << "Total de memoria fugada: " << total_leaked_bytes << " bytes.\n";
}

namespace {
    // Esta es la función que `atexit` ejecutará al final del programa.
    void final_leak_report() {
        // "Enviamos" un mensaje especial para que la GUI sepa que el programa terminó
        send_to_gui("SESSION_END");

        // Imprimimos el reporte final de fugas en la consola del programa
        std::cout << "\n--- REPORTE AUTOMATICO DE FUGAS ---\n";
        memprof::report_leaks(std::cout);
    }
}

// Implementación de la función pública que el usuario llamará
void memprof::install_leak_detector() {
    std::atexit(final_leak_report);
}
