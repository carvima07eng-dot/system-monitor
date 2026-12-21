#include "metrics.hpp"
#include <iostream>

int main() {
    using namespace monitor;
    constexpr Count big = Count{1} << 48;
    const bool checks[] = {
        used(100, 25) == 75.0, used(10, 10) == 0.0, used(10, 0) == 100.0,
        !used(0, 0), !used(4, 5),
        load({100, 30}, {200, 55}) == 75.0,
        !load({10, 2}, {10, 2}), !load({10, 2}, {8, 3}),
        !load({10, 2}, {12, 1}), !load({10, 2}, {12, 5}),
        load({big, big}, {big+4, big+3}) == 25.0
    };
    int index = 0;
    for (bool ok : checks) {
        ++index;
        if (!ok) { std::cerr << "Failed check " << index << '\n'; return 1; }
    }
    std::cout << index << " checks passed\n";
}
