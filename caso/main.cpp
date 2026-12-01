// Incluimos los archivos necesarios para utilizar las clases del proyecto
#include "Avion.h"
#include "Config.h"
#include "Contexto.h"
#include "Estadisticas.h"
#include "Lanzador.h"
#include "ServiciosTierra.h"
#include "TorreControl.h"
#include "Traza.h"
#include "Vigilante.h"

#include <chrono> // Para trabajar con tiempos
#include <string> // Para utilizar cadenas de texto
#include <thread> // Para crear hilos
#include <vector> // Para guardar varios elementos

using namespace std;

// Funcion que ejecuta toda la simulacion del aeropuerto
// Devuelve true si no se han detectado errores en los invariantes
bool ejecutarSimulacion(const Config& config, Estadisticas& estadisticas, Traza& traza, const string& etiqueta) {

    // Obtenemos los valores de configuracion introducidos por el usuario
    // Si el usuario no introduce ningun valor, usamos los valores por defecto
    int aviones = config.entero("aviones", 30);
    int pistas = config.entero("pistas", 2);
    int puertas = config.entero("puertas", 4);
    int cola = config.entero("cola", 6);
    int operarios = config.entero("operarios", 3);
    int pantallas = config.entero("pantallas", 3);

    // Creamos el vigilante, que comprueba si el programa sigue avanzando
    // Por defecto utiliza un tiempo de 2000 milisegundos (2 segundos)
    Vigilante vigilante(chrono::milliseconds(config.entero("vigilante", 2000)), estadisticas, etiqueta);

    // Juntamos estos cuatro objetos en un contexto
    // Asi podemos compartirlos con las distintas clases del proyecto
    Contexto ctx{ config, estadisticas, traza, vigilante };

    // Creamos la torre de control indicando cuantas pistas,
    // puertas y aviones tenemos en el aeropuerto
    TorreControl torre(ctx, pistas, puertas, aviones);

    // Creamos los servicios de tierra indicando la capacidad
    // de la cola, el numero de aviones y la torre de control
    ServiciosTierra servicios(ctx, cola, aviones, torre);

    // Ponemos en funcionamiento el vigilante
    vigilante.iniciar();


    // ---------------- OPERARIOS ----------------

    // Creamos un vector para guardar los hilos de los trabajadores
    vector<thread> hilosOperarios;

    // Creamos tantos hilos como operarios tengamos
    for (int i = 0; i < operarios; i++) {

        // Creamos un hilo que ejecuta la funcion operario
        // &ServiciosTierra::operario indica la funcion que va a ejecutar
        // &servicios indica el objeto que va a utilizar
        // i es el numero que identifica al trabajador
        // push_back guarda el hilo creado dentro del vector
        hilosOperarios.push_back(thread(&ServiciosTierra::operario, &servicios, i));
    }


    // ---------------- PANTALLAS ----------------

    // Creamos un vector para guardar los hilos de las pantallas
    vector<thread> hilosPantallas;

    // Creamos un hilo por cada pantalla del aeropuerto
    for (int i = 0; i < pantallas; i++) {

        // Cada hilo ejecuta la funcion pantalla de la torre de control
        // Le pasamos la torre original y el numero de la pantalla
        hilosPantallas.push_back(thread(&TorreControl::pantalla, &torre, i));
    }


    // ---------------- OPERADOR ----------------

    // Creamos el hilo del operador de la torre de control
    // No necesitamos un vector porque solamente tenemos un operador
    thread hiloOperador(&TorreControl::operador, &torre);


    // ---------------- AVIONES ----------------

    // Creamos un vector para guardar los hilos de los aviones
    vector<thread> hilosAviones;

    // Creamos tantos aviones como indique la configuracion
    for (int i = 0; i < aviones; i++) {

        // Creamos un avion con su numero de identificacion,
        // el contexto, la torre y los servicios de tierra
        Avion a(i, ctx, torre, servicios);

        // Creamos un hilo que ejecuta la funcion ejecutar del avion
        // Cada avion realiza su recorrido de forma independiente
        // El hilo guarda una copia del objeto avion
        // Guardamos el hilo dentro del vector
        hilosAviones.push_back(thread(&Avion::ejecutar, a));
    }


    // ---------------- ESPERA DE LOS AVIONES ----------------

    // Recorremos todos los hilos de los aviones
    // size_t es el tipo que devuelve size() al consultar el tamaño del vector
    for (size_t i = 0; i < hilosAviones.size(); i++) {

        // join hace que el hilo principal espere a que termine este avion
        // No continuamos con el cierre hasta que terminen todos los aviones
        hilosAviones[i].join();
    }


    // ---------------- CIERRE DEL AEROPUERTO ----------------

    // Como todos los aviones han terminado, no llegaran mas trabajos
    // Cerramos la cola y avisamos a los operarios para que puedan terminar
    servicios.cerrar();

    // Cerramos el panel de la torre para que las pantallas
    // y el operador puedan terminar sus hilos
    torre.cerrarPanel();

    // Esperamos a que terminen todos los trabajadores
    for (size_t i = 0; i < hilosOperarios.size(); i++) {
        hilosOperarios[i].join();
    }

    // Esperamos a que terminen todas las pantallas
    for (size_t i = 0; i < hilosPantallas.size(); i++) {
        hilosPantallas[i].join();
    }

    // Esperamos a que termine el operador de la torre
    hiloOperador.join();

    // Detenemos el vigilante porque la simulacion ha terminado
    vigilante.detener();


    // ---------------- COMPROBACION DE ERRORES ----------------

    // Cada avion tiene que realizar 5 operaciones:
    // 1 aterrizaje
    // 1 servicio de combustible
    // 1 servicio de limpieza
    // 1 servicio de catering
    // 1 despegue

    // Calculamos cuantas operaciones deberian haberse realizado
    // Por ejemplo, con 30 aviones esperamos 150 operaciones
    long esperadas = 5 * aviones;

    // Consultamos cuantas operaciones se han realizado realmente
    long hechas = torre.operaciones();

    // Comprobamos si el numero de operaciones es correcto
    if (hechas != esperadas) {

        // Si los numeros no coinciden, registramos una violacion
        // to_string convierte un numero a texto para mostrar el error
        estadisticas.violacion("operaciones = " + to_string(hechas) + ", esperado " + to_string(esperadas));
    }

    // Devuelve true si no se han registrado violaciones
    // Devuelve false si se ha detectado alguna violacion
    return estadisticas.sinViolaciones();
}


// ---------------- MAIN ----------------

// argc indica cuantos argumentos recibe el programa
// argv contiene los argumentos escritos por el usuario en la terminal
int main(int argc, char* argv[]) {

    // Creamos la configuracion utilizando los argumentos recibidos
    Config config(argc, argv);

    // Creamos el lanzador de la simulacion
    // El primer parametro es el nombre del programa
    // El segundo contiene los parametros que podemos configurar
    // El tercero contiene los tipos de fallos que podemos probar
    Lanzador lanzador("aeropuerto",
        { "aviones", "pistas", "puertas", "cola", "operarios", "pantallas" },
        { "carrera", "interbloqueo", "inanicion" });

    // El lanzador se encarga de ejecutar la simulacion
    // Le pasamos la configuracion y la funcion que queremos ejecutar
    // Devolvemos el resultado de la ejecucion del programa
    return lanzador.ejecutar(config, ejecutarSimulacion);
}