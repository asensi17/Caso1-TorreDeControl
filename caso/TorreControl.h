#pragma once

#include "Config.h"
#include "Contexto.h"
#include "Estadisticas.h"

#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <string>
#include <vector>

class TorreControl {
public:
    TorreControl(const Contexto& ctx, int pistas, int puertas, int aviones);

    // Pistas (Persona 2)
    int pedirPistaAterrizaje(int idAvion);
    int pedirPistaDespegue(int idAvion);
    void soltarPista(int pista, int idAvion);

    // Puertas, panel y operaciones (Persona 3)
    void pedirPuerta(int idAvion);
    void soltarPuerta(int idAvion);
    void actualizarEstado(int idAvion, const std::string& estado);
    void registrarOperacion();
    long operaciones();
    void pantalla(int id);
    void operador();
    void cerrarPanel();

private:
    // Datos de cada avión que espera pista para poder devolverle su pista
    // y calcular cuánto tiempo estuvo esperando.
    struct Solicitud {
        int id = 0;
        int idAvion = -1;
        std::chrono::steady_clock::time_point llegada{};
        bool lista = false;
        int pista = -1;
    };

    int pedirPista(int idAvion, bool esAterrizaje);
    void intentarAsignar();
    int buscarPistaLibre() const;
    void revisarInvariante(const std::string& punto);

    const Contexto& _ctx;
    Estadisticas& _stats;
    int _numPistas = 0;
    int _numPuertas = 0;
    int _numAviones = 0;
    bool _inanicion = false;

    std::mutex _mPistas;
    std::condition_variable _cvPistas;

    // -1 significa pista libre; cualquier otro valor es el id del avión que la ocupa.
    std::vector<int> _pistaAvion;
    int _pistasOcupadas = 0;

    int _contadorSolicitudes = 0;
    std::deque<Solicitud> _colaAterrizajes;
    std::deque<Solicitud> _colaDespegues;

    // Para alternar cuando haya aterrizajes y despegues esperando a la vez.
    bool _ultimoFueAterrizaje = true;

    std::mutex _mPanel;
    std::condition_variable _cvPanel;
    bool _panelCerrado = false;
};
