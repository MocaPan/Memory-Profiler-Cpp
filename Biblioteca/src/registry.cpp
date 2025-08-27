#include "memprof/registry.hpp"
#include <iostream>
#include <unordered_map>
#include <mutex>
#include <chrono>


namespace {
    using clock = std::chrono::steady_clock;
    using ns    = std::chrono::nanoseconds;

    std::unordered_map<void*, memprof::BlockInfo> g_blocks;
    std::mutex g_mtx;

    std::uint64_t now_ns() {
        auto t = clock::now().time_since_epoch();
        return static_cast<std::uint64_t>(std::chrono::duration_cast<ns>(t).count());
    }
}

void memprof::on_alloc(void* addr, std::size_t size, const char* file, int line, const char* type_tag) {
    if (!addr) return;
    BlockInfo bi;
    bi.addr = addr;
    bi.size = size;
    bi.file = file;
    bi.line = line;
    bi.type_tag = type_tag;
    bi.timestamp_ns = now_ns();

    std::scoped_lock lk(g_mtx);
    g_blocks[addr] = bi;
}

void memprof::on_free(void* addr) {
    if (!addr) return;
    std::scoped_lock lk(g_mtx);
    g_blocks.erase(addr);
}

std::size_t memprof::live_blocks() {
    std::scoped_lock lk(g_mtx);
    return g_blocks.size();
}

std::size_t memprof::live_bytes() {
    std::scoped_lock lk(g_mtx);
    std::size_t total = 0;
    for (const auto& kv : g_blocks) total += kv.second.size;
    return total;
}

void memprof::dump_state_to_stream(std::ostream& os) {
    std::scoped_lock lk(g_mtx);
    os << "=== MEMPROF STATE ===\n";
    os << "live_blocks=" << g_blocks.size() << " live_bytes=" << live_bytes() << "\n";
    for (const auto& [addr, bi] : g_blocks) {
        os << "  * addr=" << addr
           << " size=" << bi.size
           << " file=" << (bi.file ? bi.file : "(null)") << ":" << bi.line
           << " type=" << (bi.type_tag ? bi.type_tag : "(null)")
           << " ts_ns=" << bi.timestamp_ns << "\n";
    }
}
