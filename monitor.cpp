#include "metrics.hpp"
#include <charconv>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#elif !defined(__linux__)
#error Supported platforms: Windows and Linux
#endif

namespace monitor {
#ifdef _WIN32
Count ticks(FILETIME t) {
    return (Count{t.dwHighDateTime} << 32) | t.dwLowDateTime;
}
Cpu cpu() {
    FILETIME idle{}, kernel{}, user{};
    if (!GetSystemTimes(&idle, &kernel, &user))
        throw std::runtime_error("GetSystemTimes failed");
    // Windows includes idle ticks in kernel time.
    return {ticks(kernel) + ticks(user), ticks(idle)};
}
Memory memory() {
    MEMORYSTATUSEX m{};
    m.dwLength = sizeof(m);
    if (!GlobalMemoryStatusEx(&m))
        throw std::runtime_error("GlobalMemoryStatusEx failed");
    return {m.ullTotalPhys, m.ullAvailPhys};
}
#else
Cpu cpu() {
    std::ifstream input("/proc/stat");
    std::string label;
    Count user, nice, system, idle, wait, irq, softirq, steal;
    if (!(input >> label >> user >> nice >> system >> idle >> wait >> irq >> softirq >> steal)
        || label != "cpu") throw std::runtime_error("Cannot read /proc/stat");
    // Guest time is already counted in user and nice.
    return {user+nice+system+idle+wait+irq+softirq+steal, idle+wait};
}
Memory memory() {
    std::ifstream input("/proc/meminfo");
    std::string key, unit;
    Count n;
    Memory m{};
    while (input >> key >> n >> unit) {
        if (key == "MemTotal:") m.total = n * 1024;
        if (key == "MemAvailable:") {
            m.available = n * 1024;
            if (m.total) return m;
        }
    }
    throw std::runtime_error("Missing MemTotal or MemAvailable");
}
#endif
}
int main(int argc, char** argv) try {
    using namespace monitor;
    unsigned samples = 5;
    if (argc > 1) {
        std::string_view arg(argv[1]);
        auto end = arg.data() + arg.size();
        auto [p, ec] = std::from_chars(arg.data(), end, samples);
        if (argc != 2 || ec != std::errc{} || p != end || samples < 1 || samples > 86400) {
            std::cerr << "Usage: monitor [samples 1..86400]\n";
            return 2;
        }
    }
    // A broken output stream must stop sampling immediately, even for long runs.
    auto prev = cpu();
    std::cout << "sample,cpu_pct,ram_pct,available_mib\n" << std::fixed << std::setprecision(2) << std::flush;
    if (!std::cout) { std::cerr << "Cannot write CSV header\n"; return 1; }
    for (unsigned i = 1; i <= samples; ++i) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        auto next = cpu();
        auto m = memory();
        auto busy = load(prev, next), ram = used(m.total, m.available);
        if (!busy || !ram) throw std::runtime_error("Invalid counter interval");
        std::cout << i << ',' << *busy << ',' << *ram << ',' << m.available / 1048576 << std::endl;
        if (!std::cout) { std::cerr << "Cannot write CSV row\n"; return 1; }
        prev = next;
    }
    return std::cout ? 0 : 1;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
