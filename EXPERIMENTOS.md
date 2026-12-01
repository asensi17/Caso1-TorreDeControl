# Experimentos — Caso 1

## Predicción del experimento: 1 puerta frente a 8 puertas

Antes de realizar esta comparación, esperamos que con una sola puerta los aviones tengan que esperar más para conseguirla, porque solo uno puede reservar una puerta a la vez. Con ocho puertas podrán entrar más aviones y solicitar servicios en paralelo. Esto puede reducir la espera de puerta, pero aumentar la espera de servicios y de pistas, porque siguen existiendo tres operarios y dos pistas. No esperamos que cambie el número final de operaciones (150 con 30 aviones). La magnitud real de las esperas dependerá del orden de ejecución de los hilos.

## Pruebas ya realizadas

- Compilación en Visual Studio, modo Debug: correcta después de corregir la captura de la lambda de Producto.cpp (commit bd146a7).
- aeropuerto --estres 10: 10 OK, 0 con invariantes rotos.
- prueba_semaforo: OK.
- competicion --comprobar (Debug, 1 hilo): resultado 521537800, correcto. Mediana 8080,26 ms. Esta medición no es un resultado de competición en Release.

## Resultados pendientes de añadir

- Comparación de las esperas con --puertas 1 y --puertas 8.
- Salidas de los tres modos de fallo con --estres 10 y explicación de las diferencias entre ejecuciones. En carrera pueden perderse incrementos; en interbloqueo el vigilante puede terminar el proceso antes de completar las diez repeticiones; en inanición se priorizan aterrizajes y puede crecer la espera máxima de despegue. Son explicaciones esperadas, no resultados medidos.
- Medianas de competición en Release con 1, 2, 4 y 8 hilos, número de núcleos del equipo y explicación de los tiempos.
