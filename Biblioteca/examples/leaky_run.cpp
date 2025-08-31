#include <iostream>                 // std::cout para imprimir resultados
#include "memprof/registry.hpp"     // Acceso a live_blocks / live_bytes

int main() {
    std::cout << "[leaky_run] start\n";

    int* a = new int(123);          // Asignación (no la liberamos)
    int* b = new int[2];          // Asignación de array (tampoco la liberamos)
    (void)a; (void)b;               // Evitar warnings por variables sin usar



    std::cout << "[leaky_run] done (with leaks)\n";
    return 0;
}
