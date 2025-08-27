#include "memprof/registry.hpp"           // Trae la definición de BlockInfo y la API pública
#include <unordered_map>                   // Contenedor hash para mapear puntero -> BlockInfo
#include <mutex>                           // std::mutex y std::scoped_lock para thread-safety
#include <chrono>                          // std::chrono para timestamps (ns)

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
} // namespace anónimo

// ---------- Implementación de la API pública ----------

void memprof::on_alloc(void* addr, std::size_t size,
                       const char* file, int line, const char* type_tag) {
    if (!addr) return;                                // Nada que registrar si no hay dirección
    BlockInfo bi;                                     // Crear estructura con los datos del bloque
    bi.addr = addr;                                   // Dirección asignada
    bi.size = size;                                   // Tamaño reservado
    bi.file = file;                                   // (opcional) archivo fuente
    bi.line = line;                                   // (opcional) línea
    bi.type_tag = type_tag;                           // (opcional) etiqueta
    bi.timestamp_ns = now_ns();                       // Guardar marca de tiempo

    std::scoped_lock lk(g_mtx);                       // Tomar el lock (se libera al salir del scope)
    g_blocks[addr] = bi;                              // Insertar/actualizar el registro en el mapa
}

void memprof::on_free(void* addr) {
    if (!addr) return;                                // Liberar null: no hacemos nada
    std::scoped_lock lk(g_mtx);                       // Proteger acceso concurrente
    g_blocks.erase(addr);                             // Eliminar el bloque de los vivos
}

std::size_t memprof::live_blocks() {
    std::scoped_lock lk(g_mtx);                       // Proteger mientras leemos
    return g_blocks.size();                           // Nº de entradas en el mapa
}

std::size_t memprof::live_bytes() {
    std::scoped_lock lk(g_mtx);                       // Proteger mientras iteramos
    std::size_t total = 0;                            // Acumulador de bytes
    for (const auto& kv : g_blocks)                   // Recorrer todas las asignaciones vivas
        total += kv.second.size;                      // Sumar el tamaño de cada una
    return total;                                     // Devolver total
}

void memprof::dump_state_to_stream(std::ostream& os) {
    std::scoped_lock lk(g_mtx);                       // Proteger lectura del mapa
    os << "=== MEMPROF STATE ===\n";                  // Encabezado de volcado
    os << "live_blocks=" << g_blocks.size()           // Métricas principales
       << " live_bytes="  << live_bytes() << "\n";
    for (const auto& [addr, bi] : g_blocks) {         // Recorrer y listar cada bloque vivo
        os << "  * addr=" << addr                     // Dirección
           << " size="    << bi.size                  // Tamaño
           << " file="    << (bi.file ? bi.file : "(null)") // Origen (si disponible)
           << ":"         << bi.line                  // Línea
           << " type="    << (bi.type_tag ? bi.type_tag : "(null)") // Etiqueta
           << " ts_ns="   << bi.timestamp_ns          // Timestamp
           << "\n";
    }
}
