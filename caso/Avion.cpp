// Incluimos los archivos necesarios para utilizar las clases del proyecto
#include "Avion.h"
#include "Config.h"
#include "Estadisticas.h"
#include "Traza.h"
#include "Vigilante.h"

#include <chrono> // Para trabajar con tiempos
#include <string> // Para utilizar cadenas de texto
#include <thread> // Para trabajar con hilos

using namespace std;

// Constructor de la clase Avion
// Recibe el numero del avion, el contexto, la torre y los servicios de tierra
Avion::Avion(int id, const Contexto& ctx, TorreControl& torre, ServiciosTierra& servicios)

// Los dos puntos sirven para inicializar las variables de la clase
    : _id(id),                   // Guardamos el numero del avion
    _ctx(ctx),                 // Guardamos el contexto original
    _torre(torre),             // Guardamos la torre de control original
    _servicios(servicios),     // Guardamos los servicios de tierra originales

    // Comprueba si el usuario ha activado el modo de interbloqueo
    // Si lo ha activado, guarda true. Si no, guarda false
    _interbloqueo(ctx.config.fallo("interbloqueo")) {
}


// Funcion que realiza todo el recorrido de un avion
// Desde que llega al aeropuerto hasta que despega
void Avion::ejecutar() {

    // Creamos un nombre para identificar al avion en los mensajes
    // to_string convierte el numero del avion a texto
    string nombre = "avion " + to_string(_id);


    // ---------------- LLEGADA DEL AVION ----------------

    // Cada avion llega en un momento diferente
    // Por ejemplo, el avion 0 llega sin esperar,
    // el avion 1 espera 2 ms y el avion 2 espera 4 ms
    this_thread::sleep_for(chrono::milliseconds(2 * _id));

    // Actualizamos el estado del avion en el panel de la torre
    _torre.actualizarEstado(_id, "en aproximacion");

    // Registramos en la traza que el avion esta llegando
    _ctx.traza.evento(nombre, "en aproximacion");


    // ---------------- ATERRIZAJE ----------------

    // Variable donde guardaremos el numero de la pista asignada
    int pista = 0;

    // Comprobamos si esta activado el modo interbloqueo
    if (_interbloqueo) {

        // En este modo pedimos primero una pista de aterrizaje
        // Si no hay ninguna disponible, el avion espera
        pista = _torre.pedirPistaAterrizaje(_id);

        // Simulamos los 2 milisegundos que tarda en aterrizar
        this_thread::sleep_for(chrono::milliseconds(2));

        // Pedimos una puerta sin haber liberado la pista
        // Esto puede provocar un interbloqueo porque el avion
        // ocupa una pista mientras espera una puerta libre
        _torre.pedirPuerta(_id);

    }
    else {

        // En el modo normal reservamos primero una puerta
        // Asi nos aseguramos de tener una puerta antes de aterrizar
        _torre.pedirPuerta(_id);

        // Pedimos una pista de aterrizaje
        // Guardamos el numero de la pista que nos asigna la torre
        pista = _torre.pedirPistaAterrizaje(_id);

        // Simulamos los 2 milisegundos que tarda el aterrizaje
        this_thread::sleep_for(chrono::milliseconds(2));
    }

    // Liberamos la pista para que otro avion pueda utilizarla
    _torre.soltarPista(pista, _id);

    // Sumamos una operacion porque el avion ha aterrizado
    _torre.registrarOperacion();

    // Avisamos al vigilante de que el programa sigue avanzando
    _ctx.vigilante.progreso();

    // Actualizamos el estado del avion en el panel
    _torre.actualizarEstado(_id, "en puerta");

    // Registramos que el avion ya esta en su puerta
    _ctx.traza.evento(nombre, "en puerta");


    // ---------------- SERVICIOS DE TIERRA ----------------

    // El avion solicita los tres servicios que necesita:
    // Combustible, limpieza y catering
    _servicios.encargarServicios(_id);

    // El avion espera hasta que los operarios terminen
    // sus tres servicios antes de continuar
    _servicios.esperarServicios(_id);


    // ---------------- EMBARQUE ----------------

    // Simulamos los 2 milisegundos que tarda el embarque de pasajeros
    this_thread::sleep_for(chrono::milliseconds(2));

    // Comprobamos si al avion todavia le queda algun servicio por hacer
    // Esto no deberia ocurrir porque antes hemos esperado a que terminen
    if (_servicios.tienePendientes(_id)) {

        // Si quedan servicios pendientes, registramos una violacion
        // Un avion no debe despegar sin haber recibido todos sus servicios
        _ctx.estadisticas.violacion(nombre + " despega con servicios pendientes");
    }


    // ---------------- DESPEGUE ----------------

    // Pedimos una pista para despegar
    // Si todas estan ocupadas, el avion espera
    pista = _torre.pedirPistaDespegue(_id);

    // Liberamos la puerta porque el avion ya puede ir a la pista
    // Otro avion podra utilizar esa puerta
    _torre.soltarPuerta(_id);

    // Simulamos los 2 milisegundos que tarda el despegue
    this_thread::sleep_for(chrono::milliseconds(2));

    // Liberamos la pista para que otro avion pueda utilizarla
    _torre.soltarPista(pista, _id);

    // Sumamos una operacion porque el avion ha despegado
    _torre.registrarOperacion();

    // Avisamos al vigilante de que el programa sigue avanzando
    _ctx.vigilante.progreso();

    // Actualizamos el estado del avion en el panel
    _torre.actualizarEstado(_id, "despegado");

    // Registramos en la traza que el avion ha despegado
    _ctx.traza.evento(nombre, "despegado");

} // Termina la funcion y finaliza el hilo del avion