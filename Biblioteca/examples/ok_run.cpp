#include <iostream>
#include "memprof/registry.hpp"
#include "memprof/alloc_hooks.hpp"

int main() {
    memprof::install_leak_detector();

    std::cout << "[ok_run] start\n";

    int *a = new int(42);
    int* b = new int[10];
    int* c = new int[30];
    int* d = new int(10);

    std::cout << "\nEstado actual de la memoria (a mitad de ejecucion):\n";
    memprof::report_state(std::cout);

    //delete a;
    delete[] b;
    delete[] c; // Dejemos una fuga para probar el reporte automático
    delete d;

    // 2. La llamada a report_leaks() al final ya no es necesaria.
    // Se ejecutará automáticamente al salir.

    std::cout << "\n[ok_run] done\n";
    return 0; // Al llegar aquí, se llamará a final_leak_report()
}