// ============================================================
// main.cpp - Punto de entrada del juego Cold Case
// Modo consola: ejecuta una sesion de demostracion completa
// que prueba todas las estructuras de datos integradas.
// ============================================================

#include <iostream>
#include "game/GameEngine.hpp"

int main() {
    std::cout << "╔══════════════════════════════════════╗\n";
    std::cout << "║   COLD CASE - Bytelock               ║\n";
    std::cout << "║   Thriller de Investigacion 2D       ║\n";
    std::cout << "╚══════════════════════════════════════╝\n\n";

    GameEngine engine;
    engine.setNombreJugadora("Elara");

    // ---- Mostrar escena inicial ----
    NodoNarrativo* escena = engine.getEscenaActual();
    if (escena) {
        std::cout << "[ " << escena->titulo << " ]\n";
        std::cout << escena->descripcion << "\n\n";
    }

    // ---- Consumir alertas iniciales ----
    std::cout << "--- Alertas ---\n";
    while (engine.hayAlertasPendientes()) {
        Evento alerta = engine.siguienteAlerta();
        std::cout << ">> " << alerta.descripcion << "\n";
    }

    // ---- Decision 1: Entrar a la mansion ----
    std::cout << "\n--- Decisiones disponibles ---\n";
    auto decisiones = engine.getDecisionesDisponibles();
    for (size_t i = 0; i < decisiones.size(); ++i) {
        std::cout << "  [" << decisiones[i].idDestino << "] "
                  << decisiones[i].textoDecision << "\n";
    }

    engine.tomarDecision(1); // Entrar al vestibulo

    // ---- Recoger la llave en la biblioteca ----
    engine.tomarDecision(2); // Ir a la biblioteca
    engine.recogerObjeto("llave_b", "Llave con sello 'B'",
                          "Encontrada entre las paginas del diario. Abre el estudio.");

    // ---- Agregar pista al AVL ----
    engine.agregarPista("Diario con paginas arrancadas",
                        "Las fechas borradas coinciden con la desaparicion de Eleanor.",
                        CategoriaPista::DOCUMENTAL);
    engine.agregarPista("Llave con sello Blackwood",
                        "Solo el heredero deberia tenerla. ¿Como llego a la biblioteca?",
                        CategoriaPista::FISICA);

    // ---- Ir al sotano ----
    engine.tomarDecision(1); // Volver al vestibulo
    engine.tomarDecision(4); // Bajar al sotano
    engine.recogerObjeto("grabacion_eleanor", "Grabacion de Eleanor",
                          "Voz de Eleanor: 'No pueden saberlo... el acuerdo...'");

    engine.agregarPista("Grabacion de voz de Eleanor",
                        "Menciona un acuerdo secreto. La voz esta temblorosa, asustada.",
                        CategoriaPista::TESTIMONIAL);
    engine.agregarPista("Registros financieros del estudio",
                        "Transferencias el dia de la desaparicion. Suma: $2.4M.",
                        CategoriaPista::DOCUMENTAL);

    // ---- Final: Confrontacion ----
    engine.tomarDecision(5); // Ir al estudio con la grabacion (requiere "grabacion_eleanor")

    // ---- Mostrar estado completo ----
    engine.mostrarEstadoCompleto();

    std::cout << "\n========================================\n";
    std::cout << "  FIN DE LA DEMOSTRACION\n";
    std::cout << "  Pistas recopiladas: " << engine.getTotalPistas() << "\n";
    std::cout << "  Objetos en inventario: " << engine.getTotalObjetos() << "\n";
    std::cout << "  Juego completado: " << (engine.estaTerminado() ? "SI" : "NO") << "\n";
    std::cout << "========================================\n";

    return 0;
}
