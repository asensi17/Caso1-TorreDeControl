#include "ServiciosTierra.h"
#include "TorreControl.h"
#include "Estadisticas.h"
#include "Vigilante.h"
#include <thread>
#include <stdexcept>

using namespace std;

// Constructor
ServiciosTierra::ServiciosTierra(const Contexto& ctx, int capacidad,
    int aviones, TorreControl& torre)
    // Los dos puntos sirven para inicializar las variables de la clase.
    : ctx(ctx),             // Guarda el contexto para usar las estadisticas y el vigilante.
    torre(torre),         // Guarda la torre original para contar los servicios realizados.
    capacidad(capacidad)  // Guarda el numero maximo de trabajos que caben en la cola.

{
    if (capacidad <= 0 || aviones < 0) { // Si los valores introducidos son incorrectos, lanza un error
        throw invalid_argument("Configuracion incorrecta");
    }
    // Todos los aviones empiezan con 3 servicios por hacer.
    pendientes.resize(aviones, 3);
    // Preparamos el vector para guardar cuando cada avion pide sus servicios.
    inicio.resize(aviones);
}
// Meter un trabajo en la cola
void ServiciosTierra::encolar(int avion, int duracion) { //Editamos la funcion encolar de servicio tierra, donde se necesita meter avion y duracion
    unique_lock<mutex> lock(m);//Protegemos
    // Si la cola esta llena, esperamos
    while (static_cast<int>(cola.size()) >= capacidad && !cerrado) {
        //static_cast convierte el tamaño de una cola en un int
        cv.wait(lock);
    }
    //Si la cola esta cerrada damos un error
    if (cerrado) {
        throw logic_error("Cola cerrada");
    }
    // Añadimos el numero del avion y lo que tarda el trabajo
    cola.push({ avion, duracion });
    // Despertamos a los hilos para que comprueben si pueden continuar
    cv.notify_all();
}


// El avion pide sus tres servicios
void ServiciosTierra::encargarServicios(int idAvion) {//Definimos la funcion de encargarServicios de la clase ServiciosTierra
    // Guardamos el momento en el que el avion pide los servicios
    // para calcular despues cuanto tiempo ha esperado
    inicio[idAvion] = chrono::steady_clock::now();
    // Añadimos los tres trabajos del avion a la cola
    encolar(idAvion, 9); // Combustible
    encolar(idAvion, 3); // Limpieza
    encolar(idAvion, 3); // Catering
}


// El avion espera hasta que terminen sus servicios
void ServiciosTierra::esperarServicios(int idAvion) { //Definimos la funcion de esperarServicios de la clase ServiciosTierra
    unique_lock<mutex> lock(m);
    while (pendientes[idAvion] > 0) { //MONITOR. Esperamos si hay cosas pendiente del avion
        cv.wait(lock);
    }

    lock.unlock();
    // Calculamos el tiempo de espera restando el momento
    // en el que termino al momento en el que pidio los servicios
    ctx.estadisticas.registrarEspera(
        "avion (servicios)",
        chrono::steady_clock::now() - inicio[idAvion]
    );
}


// Funcion que ejecuta cada trabajador
// Funcion que ejecuta cada trabajador del aeropuerto
void ServiciosTierra::operario(int id) {
    (void)id; // No usamos el numero del trabajador, evitamos un aviso del compilador
    // El trabajador sigue trabajando hasta que cerremos la cola
    while (true) {
        Trabajo trabajo; // Aqui guardaremos el trabajo que va a realizar
        {
            unique_lock<mutex> lock(m); // Protegemos la cola
            // SI NO HAY TRABAJO Y LA COLA SIGUE ABIERTO LO CERRAMOS
            while (cola.empty() && !cerrado) {
                cv.wait(lock); // Esperamos dejando el mutex libre
            }

            // Si hemos cerrado la cola y no queda trabajo, el hilo termina
            if (cerrado && cola.empty()) {
                return;
            }
            // Guardamos el primer trabajo de la cola
            trabajo = cola.front();
            // Quitamos ese trabajo de la cola porque ya lo ha cogido un trabajador
            cola.pop();
            // Avisamos de que hay espacio para añadir otro trabajo
            cv.notify_all();

        } // Liberamos el mutex para que los demas puedan acceder a la cola

        // Simulamos lo que tarda el trabajador en hacer el servicio
        // No bloqueamos el mutex para que otros trabajadores puedan trabajar
        this_thread::sleep_for(
            chrono::milliseconds(trabajo.duracion)
        );

        // Sumamos una operacion al contador general del aeropuerto
        torre.registrarOperacion();

        // Avisamos al vigilante de que el programa sigue avanzando
        ctx.vigilante.progreso();

        { // PONEMOS LOS CORCHETES PARA QUE LOCK GUARD TERMINE AL TERMINAR LOS CORCHETES.
            // Protegemos el contador de servicios pendientes
            lock_guard<mutex> lock(m);
            // Restamos un servicio al avion que acabamos de atender
            pendientes[trabajo.avion]--;
            // Avisamos a los hilos para que comprueben si pueden continuar
            cv.notify_all();

        } // Liberamos el mutex

    } // Volvemos a buscar otro trabajo
}


// Comprobar si un avion tiene trabajos pendientes
bool ServiciosTierra::tienePendientes(int idAvion) {

    lock_guard<mutex> lock(m);
    // Devuelve true si quedan servicios y false si ya estan todos hechos
    return pendientes[idAvion] > 0;
}


// Cerrar los servicios de tierra
void ServiciosTierra::cerrar() {

    lock_guard<mutex> lock(m);
    // Indicamos que ya no van a llegar mas trabajos
    cerrado = true;
    // Despertamos a todos los trabajadores para que puedan terminar
    cv.notify_all();
}