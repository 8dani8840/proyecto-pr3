#ifndef CONFIG_CULPABLE_HPP
#define CONFIG_CULPABLE_HPP

// ============================================================================
// ConfigCulpable.hpp
// INTERRUPTOR CENTRAL entre Modo Prueba (seleccion manual de culpable en el
// menu principal) y Modo Final Automatico (culpable oculto y sorpresivo).
//
// Cuando termines de probar las pistas de Kael, Alice y Damian:
//   Cambia PERMITIR_SELECCION_MANUAL_CULPABLE a `false` y recompila.
//   El selector desaparecera del menu y el juego rotara/asignara el culpable
//   en secreto usando Designar::DynQueue sin mostrarselo al jugador.
// ============================================================================

namespace ConfigCulpable {
    // Modo Final Automatico: selector manual deshabilitado; culpable sorpresa y rotativo
    constexpr bool PERMITIR_SELECCION_MANUAL_CULPABLE = false;
}

#endif // CONFIG_CULPABLE_HPP
