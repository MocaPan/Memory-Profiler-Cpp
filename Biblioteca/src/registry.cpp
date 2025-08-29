#include "memprof/registry.hpp"
#include <unordered_map>
#include <mutex>
#include <chrono>
#include <iostream>
#include <sstream>
#include <string>
#include <cstdlib>


namespace {
    using clock = std::chrono::steady_clock;
    using ns    = std::chrono::nanoseconds;

    std::unordered_map<void*, memprof::BlockInfo> g_blocks;
    std::mutex g_mtx;

    std::uint64_t now_ns() {
        auto t = clock::now().time_since_epoch();
        return static_cast<std::uint64_t>(std::chrono::duration_cast<ns>(t).count()); // a ns (uint64)
    }
    void send_to_gui(const std::string& message) {
        std::cout << "[PROFILER->GUI] " << message << std::endl;
    }
}



void memprof::on_alloc(void* addr, const std::size_t size,
                       const char* file, const int line) {
    if (!addr) return;
    BlockInfo bi;
    bi.addr = addr;
    bi.size = size;
    bi.file = file;
    bi.line = line;
    bi.timestamp_ns = now_ns();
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
    std::scoped_lock lk(g_mtx);

    // Inicializamos las métricas
    std::size_t total_blocks = g_blocks.size();
    std::size_t total_bytes = 0;
    if (total_blocks == 0) {
        os << "No hay bloques vivos en memoria.\n";
        return;
    }
    for (const auto& [addr, bi] : g_blocks) {
        total_bytes += bi.size;
    }
    os << "=== MEMPROF STATE ===\n";
    os << "live_blocks=" << total_blocks
       << " live_bytes=" << total_bytes << "\n";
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
    void final_leak_report() {
        send_to_gui("SESSION_END");
        std::cout << "\n--- REPORTE AUTOMATICO DE FUGAS ---\n";
        memprof::report_leaks(std::cout);
    }
}

void memprof::install_leak_detector() {
    std::atexit(final_leak_report);
}
