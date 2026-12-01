// competicion/Producto.cpp: calcula el producto modular de valor(0) a valor(N_VALORES - 1)
// dividiendo el rango en bloques para que varios hilos trabajen en paralelo.

#include "Producto.h"
#include "Valor.h"

#include <cstdint>
#include <thread>
#include <vector>

// Calcula (valor(0) * valor(1) * ... * valor(N_VALORES - 1)) % MODULO
// repartiendo el trabajo entre 'hilos' hilos.
std::uint64_t producto(int hilos) {
    // Aseguramos al menos 1 hilo si nos pasan 0 o un número negativo
    int numHilos = (hilos < 1) ? 1 : hilos;

    // Cada hilo escribe en su propia posición 't' para evitar condiciones de carrera
    std::vector<std::uint64_t> parciales(numHilos, 1);

    // Guardamos aquí los hilos creados para esperarlos al final
    std::vector<std::thread> trabajadores;
    trabajadores.reserve(numHilos);

    // Tamaño aproximado del bloque de índices para cada hilo
    std::uint64_t tamanoBloque = N_VALORES / numHilos;

    for (int t = 0; t < numHilos; ++t) {
        std::uint64_t inicio = t * tamanoBloque;
        // El último hilo absorbe el resto si N_VALORES no es divisible entre numHilos
        std::uint64_t fin = (t == numHilos - 1) ? N_VALORES : (t + 1) * tamanoBloque;

        // Capturamos por copia (=) los límites y 't', y por referencia (&) el vector 'parciales'
        trabajadores.emplace_back([=, &parciales, t]() {
            std::uint64_t acumulador = 1;
            for (std::uint64_t i = inicio; i < fin; ++i) {
                acumulador = (acumulador * valor(i)) % MODULO;
            }
            parciales[t] = acumulador;
            });
    }

    // Esperamos a que todos los hilos terminen antes de combinar los resultados
    for (auto& h : trabajadores) {
        h.join();
    }

    // Combinamos los resultados parciales de cada hilo aplicando % MODULO en cada paso
    std::uint64_t total = 1;
    for (int t = 0; t < numHilos; ++t) {
        total = (total * parciales[t]) % MODULO;
    }

    return total;
}