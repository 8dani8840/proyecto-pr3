#ifndef SECUENCIA_ESPEJO_TOCADOR_HPP
#define SECUENCIA_ESPEJO_TOCADOR_HPP

// ============================================================================
// SecuenciaEspejoTocador.hpp
// Motor logico 100% C++17 + DeSiGNAR para el minijuego del espejo del tocador
// de Damian en habitacion4 (`res://assets/tocador.png`).
//
// Estructuras de DeSiGNAR utilizadas (cero std::vector, std::map, std::set):
//   1) Designar::DynQueue<ImplementoTocador>:
//        Cola FIFO de reproduccion de la demostracion en el espejo: extrae
//        uno por uno (`get()`) los implementos (`perfume`, `araña`,
//        `pintalabios`, `calavera`) en su orden exacto de aparicion.
//   2) Designar::DynArray<ImplementoTocador>:
//        Almacena la secuencia esperada completa y las selecciones del jugador
//        para validar orden exacto y cantidad exacta en O(1).
//   3) Designar::SeparateChainingHashTable<ConteoImplemento, CmpConteoImplemento>:
//        Tabla Hash O(1) con el conteo de cuantas veces salio cada implemento.
// ============================================================================

#include <array.hpp>
#include <chainedhash.hpp>
#include <queue.hpp>
#include <string>

enum class ImplementoTocador {
    PERFUME = 0,
    ARANA = 1,
    PINTALABIOS = 2,
    CALAVERA = 3
};

enum class ResultadoPasoTocador {
    IGNORADO = 0,
    CORRECTO_CONTINUA = 1,
    SECUENCIA_COMPLETADA = 2,
    FALLO = 3
};

struct ConteoImplemento {
    int idImplemento;
    int cantidad;

    ConteoImplemento();
    ConteoImplemento(int p_id, int p_cant);

    bool operator==(const ConteoImplemento& otro) const;
};

struct CmpConteoImplemento {
    bool operator()(const ConteoImplemento& a, const ConteoImplemento& b) const {
        return a.idImplemento == b.idImplemento;
    }
};

class SecuenciaEspejoTocador {
public:
    static constexpr int LONGITUD_SECUENCIA = 6;

private:
    Designar::DynQueue<ImplementoTocador> colaDemostracion;
    Designar::DynArray<ImplementoTocador> secuenciaEsperada;
    Designar::DynArray<ImplementoTocador> respuestaJugador;
    Designar::SeparateChainingHashTable<ConteoImplemento, CmpConteoImplemento> conteoEsperado;

    bool demostracionActiva;
    bool completado;
    bool fallado;
    unsigned int estadoRng;

    static Designar::nat_t hashConteo(const ConteoImplemento& c);
    int siguienteAleatorio(int limite);
    void incrementarConteo(ImplementoTocador impl);

public:
    SecuenciaEspejoTocador();
    ~SecuenciaEspejoTocador() = default;

    // Genera una nueva secuencia de implementos (permitiendo repeticiones) en la DynQueue
    void inicializar(unsigned int semilla, int longitud = LONGITUD_SECUENCIA);

    // Extrae el siguiente implemento de la Designar::DynQueue para mostrarlo en el espejo
    bool haySiguienteEnEspejo() const;
    ImplementoTocador extraerSiguienteDeEspejo();
    void finalizarDemostracionEspejo();

    // Registra el clic del jugador y valida orden exacto y cantidad
    ResultadoPasoTocador registrarSeleccionJugador(ImplementoTocador impl);

    // Consultas de estado
    bool estaEnDemostracion() const;
    bool estaCompletado() const;
    bool estaFallado() const;
    int getLongitudSecuencia() const;
    int getAciertosActuales() const;
    int getCantidadEsperadaDe(ImplementoTocador impl) const;

    static std::string nombreImplemento(ImplementoTocador impl);
};

#endif // SECUENCIA_ESPEJO_TOCADOR_HPP
