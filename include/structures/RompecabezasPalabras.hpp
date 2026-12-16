#ifndef ROMPECABEZAS_PALABRAS_HPP
#define ROMPECABEZAS_PALABRAS_HPP

// ============================================================================
// RompecabezasPalabras.hpp
// Motor lógico 100% C++17 + DeSiGNAR del rompecabezas de palabras basado en
// "carta" (pista exclusiva de Damián en habitacion2).
//
// Funcionamiento:
//   1) Se carga la frase original de carta.png:
//        "LO QUE SE OCULTA TARDE O TEMPRANO SALE A LA LUZ."
//   2) Se separa en palabras (DynArray<std::string>).
//   3) Se barajan los índices de las palabras y se colocan en el "banco"
//      (DLList<int>) en un orden distinto al original.
//   4) El jugador va tomando palabras del banco y formando su respuesta
//      (DynArray<int>). Puede devolver palabras al banco.
//   5) Cuando la respuesta tiene todas las palabras, se compara palabra por
//      palabra con la frase original.
//
// Estructuras de DeSiGNAR utilizadas:
//   - Designar::DynArray<std::string> palabrasOriginales : orden correcto.
//   - Designar::DLList<int>           banco              : palabras disponibles desordenadas.
//   - Designar::DynArray<int>         respuesta          : orden armado por el jugador.
// ============================================================================

#include <array.hpp>
#include <list.hpp>
#include <string>

class RompecabezasPalabras {
private:
    Designar::DynArray<std::string> palabrasOriginales;
    Designar::DLList<int> banco;
    Designar::DynArray<int> respuesta;
    unsigned int estadoRng;

    int siguienteAleatorio(int limite);

public:
    RompecabezasPalabras();
    ~RompecabezasPalabras() = default;

    // Separa la frase por espacios, baraja las palabras y vacía la respuesta
    void cargarFrase(const std::string& frase, unsigned int semilla);

    // Copia el banco (DLList) a un DynArray para que la UI lo recorra por índice
    Designar::DynArray<int> obtenerBanco() const;

    // Respuesta actual del jugador (índices de palabras)
    const Designar::DynArray<int>& getRespuesta() const;

    // Texto de la palabra con índice original `indice`
    std::string getPalabra(int indice) const;

    // Mueve una palabra del banco a la respuesta (al final)
    bool seleccionarDelBanco(int indicePalabra);

    // Devuelve al banco la palabra que está en la posición `posicion` de la respuesta
    bool devolverAlBanco(int posicion);

    // Devuelve todas las palabras de la respuesta al banco
    void reiniciarRespuesta();

    // true si ya se usaron todas las palabras
    bool estaCompleta() const;

    // true si la respuesta coincide palabra a palabra con la frase original
    bool esCorrecta() const;

    int getTotalPalabras() const;
    std::string getFraseOriginal() const;
};

#endif // ROMPECABEZAS_PALABRAS_HPP
