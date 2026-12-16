#ifndef CONFIG_CULPABLE_HPP
#define CONFIG_CULPABLE_HPP

// ============================================================================
// ConfigCulpable.hpp
// INTERRUPTOR CENTRAL entre Modo Prueba (selección manual de culpable en el
// menú principal) y Modo Final Automático (culpable oculto y sorpresivo).
//
// Cuando termines de probar las pistas de Kael, Alice y Damián:
//   Cambia PERMITIR_SELECCION_MANUAL_CULPABLE a `false` y recompila.
//   El selector desaparecerá del menú y el juego rotará/asignará el culpable
//   en secreto usando Designar::DynQueue sin mostrárselo al jugador.
// ============================================================================

namespace ConfigCulpable {
    // true  = Modo Prueba (muestra el selector manual en MainScene)
    // false = Modo Automático / Final (oculta el selector; culpable sorpresivo)
    constexpr bool PERMITIR_SELECCION_MANUAL_CULPABLE = true;
}

#endif // CONFIG_CULPABLE_HPP
