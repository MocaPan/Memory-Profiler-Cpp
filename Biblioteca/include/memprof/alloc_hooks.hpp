#pragma once  // Asegura que este header se incluya solo una vez por TUU compiación

// ─────────────────────────────────────────────────────────────────────────────
//  Archivo: alloc_hooks.hpp
//  Propósito:
//    - Documentar y concentrar aspectos públicos relacionados con los "allocation hooks"
//      (las sobrecargas globales de new/delete) SIN exponer implementaciones.
//    - Mantener un lugar estable para futuros toggles/macros públicos sin acoplar
//      a los detalles internos del registro.
//  Notas de diseño:
//    - Las sobrecargas globales de new/delete se DEFINEN en src/alloc_hooks.cpp.
//    - La lógica de registro (mapa de bloques, métricas) vive en registry.hpp/.cpp.
//    - Este header NO declara funciones públicas adicionales porque, para el curso,
//      no necesitas invocar nada extra: enlazar la librería es suficiente para
//      interceptar asignaciones.
//    - Si más adelante quieres capturar archivo/línea o etiquetas de tipo,
//      aquí puedes añadir macros opcionales que envuelvan "new" (ver sección TODO).
// ─────────────────────────────────────────────────────────────────────────────

#include <cstddef>  // (opcional) std::size_t si defines macros futuras que acepten tamaños

namespace memprof {

// Namespace público de la librería.
// Mantener este archivo, aunque sea liviano, ayuda a:
//  - Dar un punto de anclaje documental para "alloc hooks".
//  - Evitar que usuarios incluyan headers internos accidentalmente.
//  - Dejar un lugar oficial para switches/macros de integración.

// ─────────────────────────────────────────────────────────────────────────────
// Configuración pública opcional (placeholders para futuro)
// ─────────────────────────────────────────────────────────────────────────────
//
// Ejemplos de flags que podrías habilitar en CMake con -D:
//   - DMEMPROF_ENABLE_VERBOSE=ON  → activar logs de depuración (si los añades)
//   - DMEMPROF_COLLECT_CALLSITE=ON → preparar macros para capturar __FILE__/__LINE__
//   - DMEMPROF_EXPORT_JSON=ON      → habilitar funciones de export en export.hpp/.cpp
//
// Por ahora los dejamos documentados; se activarán cuando implementes esas fases.
//
// #if defined(MEMPROF_ENABLE_VERBOSE)
//   // hooks/registro pueden imprimir mensajes adicionales de diagnóstico
// #endif

// ─────────────────────────────────────────────────────────────────────────────
// TODO (futuro): Macros de ayuda para capturar call-site
// ─────────────────────────────────────────────────────────────────────────────
//
// Idea: envolver "new" con una macro que registre __FILE__/__LINE__/tag,
// de modo que la GUI pueda mostrar el origen de la asignación.
// Requiere ajustar el camino de datos en on_alloc(...) para almacenar esa info.
//
//   #if defined(MEMPROF_COLLECT_CALLSITE)
//     #define MP_NEW /* envoltura de new que inyecta __FILE__/__LINE__ */
//   #else
//     #define MP_NEW new
//   #endif
//
// Por ahora, mantener "new" tal cual evita complejidad innecesaria
// y ya cumple la rúbrica (interceptar asignaciones y detectar fugas).

} // namespace memprof
