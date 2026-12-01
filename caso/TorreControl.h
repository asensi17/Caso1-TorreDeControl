#pragma once

#include "Config.h"
#include "Contexto.h"
#include "Estadisticas.h"
#include "Semaforo.h"

#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <string>
#include <vector>
#include <atomic>
#include <shared_mutex>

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
    // Datos de cada petición de pista para devolver su pista y medir la espera.
    struct Solicitud {
        int id = 0;
        int idAvion = -1;
        bool esAterrizaje = false;
        std::chrono::steady_clock::time_point llegada{};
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

    // -1 indica pista libre; en otro caso guarda el idAvion que la tiene ocupada.
    std::vector<int> _pistaAvion;
    int _pistasOcupadas = 0;

    int _contadorSolicitudes = 0;
    std::deque<Solicitud> _colaAterrizajes;   // Solo peticiones pendientes
    std::deque<Solicitud> _colaDespegues;     // Solo peticiones pendientes
    std::vector<Solicitud> _solicitudesListas; // Peticiones ya asignadas esperando ser recogidas

    // Para alternar cuando haya aterrizajes y despegues esperando a la vez.
    bool _ultimoFueAterrizaje = true;

    // Puertas
    Semaforo _semPuertas;
    std::mutex _mPuertas;
    std::vector<bool> _avionTienePuerta;

    // Panel
    mutable std::shared_mutex _mPanel;
    std::vector<std::string> _estadosAviones;
    std::vector<std::string> _avisos;

    // Cierre del panel
    std::mutex _mCierrePanel;
    std::condition_variable _cvPanel;
    bool _panelCerrado = false;

    // Operaciones
    std::atomic<long> _operaciones{ 0 };
    bool _modoCarrera = false;
};
