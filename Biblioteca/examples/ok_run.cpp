#include <iostream>                 // std::cout para imprimir resultados
#include "memprof/registry.hpp"     // Acceso a live_blocks / live_bytes

int main() {
    std::cout << "[ok_run] start\n";

    int* a = new int(42);           // Asignación (lo intercepta operator new)
     int* b = new int[10];           // Asignación de array (lo intercepta operator new[])
    int* c = new int[30];
    int* d = new int(10);


    delete a;                       // Liberación (intercepta operator delete)
    delete[] b;                     // Liberación de array (intercepta operator delete[])
    delete[] c;
    delete d;

    // Métricas: deberían ser 0 si no hay fugas
    std::cout << "live_blocks=" << memprof::live_blocks()
              << " live_bytes="  << memprof::live_bytes() << "\n";

    std::cout << "[ok_run] done\n";
    return 0;
}
