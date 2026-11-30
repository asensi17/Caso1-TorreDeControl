#pragma once // Sirve para ser utilizado solo una vez

#include "Contexto.h"
#include <chrono>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <vector>

class TorreControl;

class ServiciosTierra {
private:

    // Datos de cada trabajo
    struct Trabajo {
        int avion;
        int duracion;
    };

    const Contexto& ctx;
    TorreControl& torre;

    int capacidad;
    bool cerrado = false;

    std::queue<Trabajo> cola;
    std::vector<int> pendientes;
    std::vector<std::chrono::steady_clock::time_point> inicio;

    std::mutex m;
    std::condition_variable cv;

    void encolar(int avion, int duracion);

public:

    ServiciosTierra(const Contexto& ctx, int capacidad,
        int aviones, TorreControl& torre);

    void encargarServicios(int idAvion);
    void esperarServicios(int idAvion);
    bool tienePendientes(int idAvion);
    void operario(int id);
    void cerrar();
};