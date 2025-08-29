#pragma once
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <iosfwd>

namespace memprof {

    struct BlockInfo {
        void*        addr = nullptr;
        std::size_t  size = 0;
        const char*  file = nullptr;
        int          line = 0;
        std::uint64_t timestamp_ns = 0;
    };


    void on_alloc(void* addr, std::size_t size,
                  const char* file = nullptr, int line = 0);

    void on_free(void* addr);


    std::size_t live_blocks();
    std::size_t live_bytes();
    void report_leaks(std::ostream& os);


    void report_state(std::ostream& os);

    void install_leak_detector();
} // namespace memprof
