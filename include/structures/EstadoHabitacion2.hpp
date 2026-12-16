#ifndef ESTADO_HABITACION2_HPP
#define ESTADO_HABITACION2_HPP

// ============================================================================
// EstadoHabitacion2.hpp
// Modelo de dominio 100% DeSiGNAR para rastrear el estado de los objetos
// interactivos de habitacion2:
//   - Generales (siempre presentes para cualquier culpable):
//       "foco" (linterna) y "oportunidad_hab2" (poder oculto).
//   - Exclusivos por culpable en biblioteca (sin cruces):
//       * Damián: "sobre" -> puzzle de piezas "foto",
//                 "pergamino" -> rompecabezas de palabras "carta".
//       * Alice:  "envoltorio" -> rompecabezas de palabras "Frase",
//                 "pergamino" -> puzzle de piezas "herencia".
//       * Kael:   "notita" -> rompecabezas de palabras "notita",
//                 "mapa_joyas" -> puzzle de piezas "mapa_joyas".
//
// Estructuras de DeSiGNAR utilizadas (cero std::vector, std::map, std::set):
//   - Designar::SeparateChainingHashTable<ObjetoEstadoHab2, CmpObjetoEstadoHab2>:
//       Consulta y actualización O(1) del estado de cada objeto por id.
//   - Designar::DynStack<AccionHab2>:
//       Historial LIFO de descubrimientos e interacciones en habitacion2.
//   - Designar::DynArray<AccionHab2>:
//       Arreglo dinámico para exportar el historial reciente sin std::vector.
// ============================================================================

#include <array.hpp>
#include <chainedhash.hpp>
#include <stack.hpp>
#include <string>

struct ObjetoEstadoHab2 {
    std::string id;
    bool descubierto;
    bool completado;
    std::string ultimoMensaje;

    ObjetoEstadoHab2();
    ObjetoEstadoHab2(const std::string& idObjeto, const std::string& mensajeInicial);

    bool operator==(const ObjetoEstadoHab2& otro) const;
};

struct CmpObjetoEstadoHab2 {
    bool operator()(const ObjetoEstadoHab2& a, const ObjetoEstadoHab2& b) const {
        return a.id == b.id;
    }
};

struct AccionHab2 {
    std::string objetoId;
    std::string detalle;

    AccionHab2();
    AccionHab2(const std::string& idObjeto, const std::string& descripcionAccion);
};

class EstadoHabitacion2 {
private:
    Designar::SeparateChainingHashTable<ObjetoEstadoHab2, CmpObjetoEstadoHab2> estadosObjetos;
    Designar::DynStack<AccionHab2> historialAcciones;

    bool focoRecogido;
    bool oportunidadRecogida;
    bool fotoCompletada;
    bool cartaCompletada;
    bool fraseCompletada;
    bool herenciaCompletada;
    bool notitaCompletada;
    bool mapaJoyasCompletado;

    static Designar::nat_t hashObjetoEstado(const ObjetoEstadoHab2& obj);
    ObjetoEstadoHab2* buscarObjeto(const std::string& id);
    const ObjetoEstadoHab2* buscarObjeto(const std::string& id) const;

public:
    EstadoHabitacion2();
    ~EstadoHabitacion2() = default;

    void reiniciar();

    // Objetos generales (para todos los culpables)
    bool marcarFocoRecogido();
    bool marcarOportunidadRecogida();

    // Pistas exclusivas de Damián en habitacion2
    void marcarSobreDescubierto();
    bool marcarFotoCompletada();
    void marcarPergaminoDescubierto();
    bool marcarCartaCompletada();

    // Pistas exclusivas de Alice en biblioteca (envoltorio -> Frase, pergamino -> herencia)
    void marcarEnvoltorioDescubierto();
    bool marcarFraseCompletada();
    bool marcarHerenciaCompletada();

    // Pistas exclusivas de Kael en biblioteca ("notita" -> palabras, "mapa_joyas" -> puzzle de piezas)
    void marcarNotitaDescubierta();
    bool marcarNotitaCompletada();
    void marcarMapaJoyasDescubierto();
    bool marcarMapaJoyasCompletado();

    // Consultas rápidas
    bool estaFocoRecogido() const;
    bool estaOportunidadRecogida() const;
    bool estaFotoCompletada() const;
    bool estaCartaCompletada() const;
    bool estaFraseCompletada() const;
    bool estaHerenciaCompletada() const;
    bool estaNotitaCompletada() const;
    bool estaMapaJoyasCompletado() const;
    bool estaCompletaParaCulpable(const std::string& culpableId) const;

    Designar::DynArray<AccionHab2> obtenerHistorialReciente(int maxElementos) const;
};

#endif // ESTADO_HABITACION2_HPP
