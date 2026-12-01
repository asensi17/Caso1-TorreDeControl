// prueba_semaforo/main.cpp: prueba nuestro Semaforo frente al semáforo estándar
// std::counting_semaphore<3> (apartado 1.4) para comprobar que nunca pasan
// más de 3 hilos a la vez y que el tiempo de espera funciona bien.

#include <atomic>      // Para contadores y banderas seguras entre hilos sin carreras
#include <chrono>      // Para indicar tiempos (milisegundos y microsegundos)
#include <iostream>    // Para imprimir resultados por consola (std::cout)
#include <semaphore>   // Semáforo estándar de C++20 (std::counting_semaphore)
#include <thread>      // Para crear y esperar hilos (std::thread)
#include <vector>      // Para guardar los hilos creados
#include "Semaforo.h"  // Nuestra clase Semaforo

namespace {

    // Función genérica (plantilla): sirve tanto para Semaforo como para
    // std::counting_semaphore<3> porque ambos tienen .acquire() y .release()
    template <typename TipoSemaforo>
    bool probarLimiteTres(TipoSemaforo& sem) {
        // 'atomic' evita condiciones de carrera al modificar estos contadores desde varios hilos
        std::atomic<int> dentro{ 0 };     // Cuántos hilos están dentro ahora mismo
        std::atomic<bool> fallo{ false }; // Se pone a true si alguna vez entran más de 3

        std::vector<std::thread> hilos;
        // Creamos 12 hilos que competirán por entrar
        for (int i = 0; i < 12; ++i) {
            hilos.emplace_back([&]() {
                // Cada hilo intenta entrar y salir 20 veces (240 entradas en total)
                for (int v = 0; v < 20; ++v) {
                    sem.acquire(); // Pide un hueco; si no hay, espera hasta que quede libre

                    // Sumamos 1 a 'dentro' y comprobamos si superamos el límite de 3
                    if (++dentro > 3) {
                        fallo = true;
                    }

                    // Simula trabajo dentro de la zona protegida durante 300 microsegundos
                    std::this_thread::sleep_for(std::chrono::microseconds(300));

                    --dentro;      // Al salir, restamos 1 del contador de hilos dentro
                    sem.release(); // Devolvemos el permiso para que pueda entrar otro hilo
                }
                });
        }

        // Esperamos a que todos los hilos terminen antes de evaluar el resultado
        for (auto& h : hilos) {
            h.join();
        }

        // Devuelve true si nunca hubo más de 3 hilos dentro a la vez
        return !fallo;
    }

} // namespace

int main() {
    // 1. Probamos nuestro Semaforo empezando con 3 permisos disponibles
    Semaforo mio(3);
    if (!probarLimiteTres(mio)) {
        std::cout << "FALLO en Semaforo (mas de 3 hilos a la vez)\n";
        return 1;
    }

    // Si empieza en 0, no hay permisos libres; tryAcquireFor(50ms) debe agotar
    // el tiempo de espera y devolver false
    Semaforo mioCero(0);
    if (mioCero.tryAcquireFor(std::chrono::milliseconds(50))) {
        std::cout << "FALLO en tryAcquireFor con valor 0\n";
        return 1;
    }

    // 2. Repetimos la misma prueba de límite 3 con el semáforo estándar de C++20
    std::counting_semaphore<3> estandar(3);
    if (!probarLimiteTres(estandar)) {
        std::cout << "FALLO en counting_semaphore (mas de 3 hilos a la vez)\n";
        return 1;
    }

    // Con valor inicial 0, try_acquire_for(50ms) también debe devolver false
    std::counting_semaphore<3> estandarCero(0);
    if (estandarCero.try_acquire_for(std::chrono::milliseconds(50))) {
        std::cout << "FALLO en try_acquire_for con valor 0\n";
        return 1;
    }

    // Si todas las comprobaciones pasan sin fallos, mostramos OK
    std::cout << "OK\n";
    return 0;
}