#include "TorreControl.h"

TorreControl::TorreControl(const Contexto& ctx, int pistas, int puertas, int aviones)
    : _ctx(ctx),
      _stats(ctx.estadisticas),
      _numPistas(pistas),
      _numPuertas(puertas),
      _numAviones(aviones),
      // Si se pasa --fallo inanicion, los aterrizajes tienen prioridad absoluta.
      _inanicion(ctx.config.fallo("inanicion")),
      _pistaAvion(pistas > 0 ? static_cast<size_t>(pistas) : 0, -1) {
    (void)_ctx;
    (void)_numPuertas;
    (void)_numAviones;
}

int TorreControl::buscarPistaLibre() const {
    for (int i = 0; i < _numPistas; ++i) {
        if (_pistaAvion[static_cast<size_t>(i)] == -1) {
            return i;
        }
    }
    return -1;
}

void TorreControl::revisarInvariante(const std::string& punto) {
    // Contamos cuántas pistas tienen un avión asignado y comprobamos que
    // _pistasOcupadas nunca se salga de [0, _numPistas] ni se desajuste.
    int ocupadasReales = 0;
    for (int i = 0; i < _numPistas; ++i) {
        if (_pistaAvion[static_cast<size_t>(i)] != -1) {
            ++ocupadasReales;
        }
    }

    if (_pistasOcupadas < 0 || _pistasOcupadas > _numPistas || ocupadasReales != _pistasOcupadas) {
        _stats.violacion("Invariante de pistas en " + punto +
                         ": contador=" + std::to_string(_pistasOcupadas) +
                         ", ocupadas=" + std::to_string(ocupadasReales));
    }
}

void TorreControl::intentarAsignar() {
    revisarInvariante("intentarAsignar");

    bool asignoAlgo = false;

    // Reparte pistas mientras haya alguna libre y quede alguna solicitud pendiente.
    while (true) {
        int pista = buscarPistaLibre();
        if (pista == -1) {
            break;
        }

        bool hayAterrizaje = !_colaAterrizajes.empty();
        bool hayDespegue = !_colaDespegues.empty();
        if (!hayAterrizaje && !hayDespegue) {
            break;
        }

        // Elegimos de qué cola sale el siguiente avión (siempre el primero de su cola = FIFO).
        bool tomarAterrizaje = false;
        if (_inanicion) {
            // En modo --fallo inanicion, siempre pasan aterrizajes si hay alguno esperando.
            tomarAterrizaje = hayAterrizaje;
        } else if (hayAterrizaje && hayDespegue) {
            // En modo normal, alternamos estrictamente cuando ambos tipos esperan.
            tomarAterrizaje = !_ultimoFueAterrizaje;
        } else {
            tomarAterrizaje = hayAterrizaje;
        }

        Solicitud sol;
        if (tomarAterrizaje) {
            sol = _colaAterrizajes.front();
            _colaAterrizajes.pop_front();
        } else {
            sol = _colaDespegues.front();
            _colaDespegues.pop_front();
        }

        // Ocupamos la pista con este avión y actualizamos el estado del monitor.
        _pistaAvion[static_cast<size_t>(pista)] = sol.idAvion;
        ++_pistasOcupadas;
        _ultimoFueAterrizaje = tomarAterrizaje;

        // Guardamos la petición ya asignada fuera de las colas de espera para no reasignarla.
        sol.pista = pista;
        _solicitudesListas.push_back(sol);
        asignoAlgo = true;

        // Si usáis _ctx.traza o _ctx.vigilante al asignar pista, aquí es buen sitio.
        revisarInvariante("trasAsignar");
    }

    if (asignoAlgo) {
        _cvPistas.notify_all();
    }
}

int TorreControl::pedirPista(int idAvion, bool esAterrizaje) {
    std::unique_lock<std::mutex> lock(_mPistas);

    if (_numPistas <= 0) {
        _stats.violacion("Sin pistas configuradas al pedir pista (avion " + std::to_string(idAvion) + ")");
        return -1;
    }

    Solicitud sol;
    sol.id = ++_contadorSolicitudes;
    sol.idAvion = idAvion;
    sol.esAterrizaje = esAterrizaje;
    sol.llegada = std::chrono::steady_clock::now();

    // Entra al final de su cola para mantener orden FIFO dentro de cada tipo.
    if (esAterrizaje) {
        _colaAterrizajes.push_back(sol);
    } else {
        _colaDespegues.push_back(sol);
    }

    intentarAsignar();

    int idBuscado = sol.id;

    // Espera hasta que intentarAsignar() mueva esta solicitud a _solicitudesListas.
    _cvPistas.wait(lock, [&]() {
        for (const auto& item : _solicitudesListas) {
            if (item.id == idBuscado) {
                return true;
            }
        }
        return false;
    });

    int pistaAsignada = -1;
    auto espera = std::chrono::steady_clock::now() - sol.llegada;

    // Recogemos la pista asignada y sacamos ya la solicitud de _solicitudesListas.
    for (auto it = _solicitudesListas.begin(); it != _solicitudesListas.end(); ++it) {
        if (it->id == idBuscado) {
            pistaAsignada = it->pista;
            espera = std::chrono::steady_clock::now() - it->llegada;
            _solicitudesListas.erase(it);
            break;
        }
    }

    _stats.registrarEspera(esAterrizaje ? "pista_aterrizaje" : "pista_despegue", espera);
    revisarInvariante("finPedirPista");
    return pistaAsignada;
}

int TorreControl::pedirPistaAterrizaje(int idAvion) {
    return pedirPista(idAvion, true);
}

int TorreControl::pedirPistaDespegue(int idAvion) {
    return pedirPista(idAvion, false);
}

void TorreControl::soltarPista(int pista, int idAvion) {
    std::lock_guard<std::mutex> lock(_mPistas);

    if (pista < 0 || pista >= _numPistas) {
        _stats.violacion("soltarPista con indice fuera de rango: " + std::to_string(pista));
        return;
    }

    auto idx = static_cast<size_t>(pista);
    if (_pistaAvion[idx] == -1) {
        _stats.violacion("soltarPista sobre una pista ya libre: " + std::to_string(pista));
        return;
    }

    if (_pistaAvion[idx] != idAvion) {
        _stats.violacion("El avion " + std::to_string(idAvion) +
                         " intento soltar la pista " + std::to_string(pista) +
                         " ocupada por " + std::to_string(_pistaAvion[idx]));
    }

    // Liberamos la pista y comprobamos si puede entrar el siguiente avión en espera.
    _pistaAvion[idx] = -1;
    --_pistasOcupadas;
    revisarInvariante("trasSoltarPista");

    intentarAsignar();
}

void TorreControl::pedirPuerta(int idAvion) {
    (void)idAvion;  // TODO (Persona 3)
}

void TorreControl::soltarPuerta(int idAvion) {
    (void)idAvion;
}

void TorreControl::actualizarEstado(int idAvion, const std::string& estado) {
    (void)idAvion;
    (void)estado;
}

void TorreControl::registrarOperacion() {
    // TODO (Persona 3)
}

long TorreControl::operaciones() {
    return 0;
}

void TorreControl::pantalla(int id) {
    (void)id;
    std::unique_lock<std::mutex> lock(_mPanel);
    while (!_panelCerrado) {
        _cvPanel.wait(lock);
    }
}

void TorreControl::operador() {
    std::unique_lock<std::mutex> lock(_mPanel);
    while (!_panelCerrado) {
        _cvPanel.wait(lock);
    }
}

void TorreControl::cerrarPanel() {
    std::lock_guard<std::mutex> lock(_mPanel);
    _panelCerrado = true;
    _cvPanel.notify_all();
}
