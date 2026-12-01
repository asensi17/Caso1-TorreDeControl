#include "Avion.h"
#include "Config.h"
#include "Estadisticas.h"
#include "Traza.h"
#include "Vigilante.h"

#include <chrono>
#include <string>
#include <thread>

using namespace std;

Avion::Avion(int id, const Contexto& ctx, TorreControl& torre, ServiciosTierra& servicios)
    : _id(id),
      _ctx(ctx),
      _torre(torre),
      _servicios(servicios),
      _interbloqueo(ctx.config.fallo("interbloqueo")) {
}

void Avion::ejecutar() {
    string nombre = "avion " + to_string(_id);

    // Cada avion llega a los 2*id ms y avisa en el panel
    this_thread::sleep_for(chrono::milliseconds(2 * _id));
    _torre.actualizarEstado(_id, "en aproximacion");
    _ctx.traza.evento(nombre, "en aproximacion");

    int pista = 0;
    if (_interbloqueo) {
        // Modo interbloqueo: coge pista primero y pide puerta tras aterrizar sin soltar la pista
        pista = _torre.pedirPistaAterrizaje(_id);
        this_thread::sleep_for(chrono::milliseconds(2));
        _torre.pedirPuerta(_id);
    } else {
        // Modo normal: reserva puerta antes de pedir pista para aterrizar
        _torre.pedirPuerta(_id);
        pista = _torre.pedirPistaAterrizaje(_id);
        this_thread::sleep_for(chrono::milliseconds(2));
    }

    // Libera la pista tras aterrizar y actualiza su estado y el progreso
    _torre.soltarPista(pista, _id);
    _torre.registrarOperacion();
    _ctx.vigilante.progreso();
    _torre.actualizarEstado(_id, "en puerta");
    _ctx.traza.evento(nombre, "en puerta");

    // Pide los 3 servicios de tierra y espera a que los operarios terminen
    _servicios.encargarServicios(_id);
    _servicios.esperarServicios(_id);

    // Simula los 2 ms de embarque de pasajeros
    this_thread::sleep_for(chrono::milliseconds(2));

    // Comprueba el invariante de que no queden servicios sin hacer antes de despegar
    if (_servicios.tienePendientes(_id)) {
        _ctx.estadisticas.violacion(nombre + " despega con servicios pendientes");
    }

    // Pide pista para despegar, deja libre la puerta y despega en 2 ms
    pista = _torre.pedirPistaDespegue(_id);
    _torre.soltarPuerta(_id);
    this_thread::sleep_for(chrono::milliseconds(2));

    // Suelta la pista de despegue y marca el vuelo como despegado
    _torre.soltarPista(pista, _id);
    _torre.registrarOperacion();
    _ctx.vigilante.progreso();
    _torre.actualizarEstado(_id, "despegado");
    _ctx.traza.evento(nombre, "despegado");
}
