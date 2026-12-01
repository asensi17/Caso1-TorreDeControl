#include "Avion.h"
#include "Config.h"
#include "Contexto.h"
#include "Estadisticas.h"
#include "Lanzador.h"
#include "ServiciosTierra.h"
#include "TorreControl.h"
#include "Traza.h"
#include "Vigilante.h"

#include <chrono>
#include <string>
#include <thread>
#include <vector>

using namespace std;

bool ejecutarSimulacion(const Config& config, Estadisticas& estadisticas, Traza& traza, const string& etiqueta) {
    // Lee los parametros de configuracion o usa los valores por defecto del caso
    int aviones = config.entero("aviones", 30);
    int pistas = config.entero("pistas", 2);
    int puertas = config.entero("puertas", 4);
    int cola = config.entero("cola", 6);
    int operarios = config.entero("operarios", 3);
    int pantallas = config.entero("pantallas", 3);

    Vigilante vigilante(chrono::milliseconds(config.entero("vigilante", 2000)), estadisticas, etiqueta);
    Contexto ctx{config, estadisticas, traza, vigilante};

    TorreControl torre(ctx, pistas, puertas, aviones);
    ServiciosTierra servicios(ctx, cola, aviones, torre);

    vigilante.iniciar();

    // Lanza los hilos de operarios de tierra, pantallas, operador de torre y aviones
    vector<thread> hilosOperarios;
    for (int i = 0; i < operarios; i++) {
        hilosOperarios.push_back(thread(&ServiciosTierra::operario, &servicios, i));
    }

    vector<thread> hilosPantallas;
    for (int i = 0; i < pantallas; i++) {
        hilosPantallas.push_back(thread(&TorreControl::pantalla, &torre, i));
    }

    thread hiloOperador(&TorreControl::operador, &torre);

    vector<thread> hilosAviones;
    for (int i = 0; i < aviones; i++) {
        Avion a(i, ctx, torre, servicios);
        hilosAviones.push_back(thread(&Avion::ejecutar, a));
    }

    // Espera primero a que todos los aviones despeguen
    for (size_t i = 0; i < hilosAviones.size(); i++) {
        hilosAviones[i].join();
    }

    // Cierra la cola de servicios y el panel para que terminen los demas hilos
    servicios.cerrar();
    torre.cerrarPanel();

    for (size_t i = 0; i < hilosOperarios.size(); i++) {
        hilosOperarios[i].join();
    }
    for (size_t i = 0; i < hilosPantallas.size(); i++) {
        hilosPantallas[i].join();
    }
    hiloOperador.join();

    vigilante.detener();

    // Comprueba el invariante final: 5 operaciones por avion (aterrizaje, 3 servicios y despegue)
    long esperadas = 5 * aviones;
    long hechas = torre.operaciones();
    if (hechas != esperadas) {
        estadisticas.violacion("operaciones = " + to_string(hechas) + ", esperado " + to_string(esperadas));
    }

    return estadisticas.sinViolaciones();
}

int main(int argc, char* argv[]) {
    Config config(argc, argv);
    Lanzador lanzador("aeropuerto",
                      {"aviones", "pistas", "puertas", "cola", "operarios", "pantallas"},
                      {"carrera", "interbloqueo", "inanicion"});
    return lanzador.ejecutar(config, ejecutarSimulacion);
}
