#include <iostream>                 // std::cout para imprimir resultados
#include "memprof/registry.hpp"     // Acceso a live_blocks / live_bytes
#include "memprof/alloc_hooks.hpp"

int main() {
    std::cout << "[ok_run] start\n";

    int *a = new int(42);
     int* b = new int[10];
    int* c = new int[30];
    int* d = new int(10);

    std::cout << "Estado actual de la memoria:\n";
    memprof::report_state(std::cout);

    // delete a;
    // delete[] b;
    delete[] c;
    delete d;
    std::cout << "Estado final de la memoria:\n";
    memprof::report_state(std::cout);

    std::cout << "\n--- REPORTE DE FUGAS ---\n";
    memprof::report_leaks(std::cout);

    std::cout << "[ok_run] done\n";
    return 0;
}
