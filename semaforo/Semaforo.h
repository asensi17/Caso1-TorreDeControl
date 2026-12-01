#pragma once // Evita que este archivo de cabecera se incluya más de una vez en la misma traducción

#include <chrono>             // Para trabajar con duraciones de tiempo (como std::chrono::milliseconds)
#include <condition_variable> // Para std::condition_variable (dormir y despertar hilos de forma eficiente)
#include <mutex>              // Para std::mutex (exclusión mutua al modificar el contador)

// Clase Semaforo: implementa un semáforo contador 
// (encapsula el estado '_valor', el cerrojo '_m' y la variable de condición '_cv').
class Semaforo {
public:
    // Constructor explícito: inicializa el semáforo con 'valorInicial' permisos libres
    // 'explicit' evita conversiones implícitas accidentales (por ejemplo, pasar un int).
    explicit Semaforo(int valorInicial);

    // Adquiere un permiso: si '_valor' es 0, el hilo espera dormido hasta que haya uno disponible
    void acquire();

    // Libera un permiso: incrementa '_valor' en 1 y despierta a un hilo que esté esperando
    void release();

    // Intenta adquirir un permiso esperando como máximo 'plazo', si expira el tiempo, devuelve false 
    bool tryAcquireFor(std::chrono::milliseconds plazo);

private:
    std::mutex _m;               // Protege el acceso concurrente a '_valor' para evitar condiciones de carrera
    std::condition_variable _cv; // Cola/mecanismo de espera donde duermen los hilos cuando '_valor == 0'
    int _valor;                  // Número actual de permisos o huecos disponibles (nunca debe ser negativo)
};
