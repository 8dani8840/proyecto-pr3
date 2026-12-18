#ifndef RESTAURADOR_RETRATO_HPP
#define RESTAURADOR_RETRATO_HPP

// ============================================================================
// RestauradorRetrato.hpp
// Modelo de dominio 100% C++17 + DeSiGNAR para el minijuego de restauracion
// del archivo `retrato` en habitacion4 (exclusivo cuando Alice es culpable).
//
// Estructuras de DeSiGNAR utilizadas (cero std::vector, std::map, std::set):
//   1) Designar::DynArray<ControlRestauracion>:
//        Almacena los controles deslizantes independientes (enfoque, color,
//        sintonia) con acceso indexado O(1).
//   2) Designar::SeparateChainingHashTable<IndiceControlRetrato, CmpIndiceControlRetrato>:
//        Mapea en O(1) el identificador textual de cada control ("enfoque",
//        "color", "sintonia") hacia su indice dentro del DynArray.
//   3) Designar::AVLTree<RegistroEncajeRetrato, CmpRegistroEncajeRetrato>:
//        Arbol AVL autobalanceado que mantiene en O(log n) el conjunto exacto
//        de controles actualmente encajados dentro de su rango objetivo.
//   4) Designar::DynStack<EventoRestauracion>:
//        Historial LIFO de ajustes y eventos de encaje realizados por el jugador.
// ============================================================================

#include <array.hpp>
#include <avltree.hpp>
#include <chainedhash.hpp>
#include <stack.hpp>
#include <string>

// Datos de un control deslizante independiente de restauracion (0.0 a 100.0)
struct ControlRestauracion {
    std::string id;            // "enfoque", "color", "sintonia"
    std::string etiqueta;      // Texto visible para el jugador
    float valorInicial;        // Posicion inicial alejada del rango objetivo
    float valorActual;         // Valor actual del deslizador [0..100]
    float valorObjetivo;       // Centro del rango objetivo [0..100]
    float tolerancia;          // Margen comodo +-tolerancia (ej. +-9.0)
    bool enRangoObjetivo;      // true si |valorActual - valorObjetivo| <= tolerancia
    float errorNormalizado;    // 0.0 (nitido/encajado) a 1.0 (defecto maximo)
    float desfaseNormalizado;  // -1.0 a +1.0 con signo (0.0 cuando esta en rango)

    ControlRestauracion();
    ControlRestauracion(const std::string& p_id,
                        const std::string& p_etiqueta,
                        float p_inicial,
                        float p_objetivo,
                        float p_tolerancia);
};

// Entrada para Tabla Hash O(1) que mapea id -> indice en DynArray
struct IndiceControlRetrato {
    std::string id;
    Designar::nat_t indice;

    IndiceControlRetrato();
    IndiceControlRetrato(const std::string& p_id, Designar::nat_t p_indice);

    bool operator==(const IndiceControlRetrato& otro) const;
};

struct CmpIndiceControlRetrato {
    bool operator()(const IndiceControlRetrato& a, const IndiceControlRetrato& b) const {
        return a.id == b.id;
    }
};

// Registro guardado en Designar::AVLTree para rastrear controles encajados
struct RegistroEncajeRetrato {
    std::string id;
    float valorAlEncajar;

    RegistroEncajeRetrato();
    RegistroEncajeRetrato(const std::string& p_id, float p_valor);
};

struct CmpRegistroEncajeRetrato {
    bool operator()(const RegistroEncajeRetrato& a, const RegistroEncajeRetrato& b) const {
        return a.id < b.id;
    }
};

// Evento guardado en Designar::DynStack para historial de restauracion
struct EventoRestauracion {
    std::string idControl;
    float valor;
    bool encajo;

    EventoRestauracion();
    EventoRestauracion(const std::string& p_id, float p_valor, bool p_encajo);
};

// Resultado de mover un control: indica si acaba de encajar, salir o completar
struct ResultadoAjusteRetrato {
    bool valido;
    bool recienEncajado;
    bool recienDesencajado;
    bool estaEnRango;
    bool restauracionCompleta;
    int controlesEncajados;
    int totalControles;

    ResultadoAjusteRetrato();
};

class RestauradorRetrato {
private:
    Designar::DynArray<ControlRestauracion> controles;
    Designar::SeparateChainingHashTable<IndiceControlRetrato, CmpIndiceControlRetrato> indicePorId;
    Designar::AVLTree<RegistroEncajeRetrato, CmpRegistroEncajeRetrato> controlesEncajadosAVL;
    Designar::DynStack<EventoRestauracion> historialAjustes;
    bool restaurado;

    static Designar::nat_t hashIndiceControl(const IndiceControlRetrato& entrada);
    void recalcularControl(ControlRestauracion& ctrl);
    void sincronizarEncajeEnAVL(const ControlRestauracion& ctrl);

public:
    RestauradorRetrato();
    ~RestauradorRetrato() = default;

    // Inicializa los 3 controles independientes con rangos objetivos distintos y tolerancia comoda
    void reiniciar();

    // Actualiza un control por indice [0..total-1] o por id ("enfoque", "color", "sintonia")
    ResultadoAjusteRetrato actualizarControlPorIndice(int indice, float nuevoValor);
    ResultadoAjusteRetrato actualizarControlPorId(const std::string& id, float nuevoValor);

    // Consultas de estado
    int getTotalControles() const;
    int contarControlesEncajados() const;
    bool estaRestaurado() const;

    const ControlRestauracion* obtenerControl(int indice) const;
    const ControlRestauracion* buscarControlPorId(const std::string& id) const;

    float getErrorNormalizado(const std::string& id) const;
    float getDesfaseNormalizado(const std::string& id) const;
    bool estaControlEnRango(const std::string& id) const;
    int getCantidadAjustesHistorial() const;
};

#endif // RESTAURADOR_RETRATO_HPP
