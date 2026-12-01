# Experimentos — Caso 1

## Predicción del experimento: 1 puerta frente a 8 puertas

Antes de realizar esta comparación, esperamos que con una sola puerta los aviones tengan que esperar más para conseguirla, porque solo uno puede reservar una puerta a la vez. Con ocho puertas podrán entrar más aviones y solicitar servicios en paralelo. Esto puede reducir la espera de puerta, pero aumentar la espera de servicios y de pistas, porque siguen existiendo tres operarios y dos pistas. No esperamos que cambie el número final de operaciones (150 con 30 aviones). La magnitud real de las esperas dependerá del orden de ejecución de los hilos.

## Pruebas ya realizadas

- Compilación en Visual Studio, modo Debug: correcta después de corregir la captura de la lambda de Producto.cpp (commit bd146a7).
- `aeropuerto --estres 10`: 10 OK, 0 con invariantes rotos.
- `prueba_semaforo`: OK.
- `competicion --comprobar` (Debug, 1 hilo): resultado 521537800, correcto. Mediana 8080,26 ms. Esta medición no es un resultado de competición en Release.

## Resultados del experimento de puertas

Se ejecutó `aeropuerto --puertas 1` y `aeropuerto --puertas 8` en modo Debug, manteniendo el resto de parámetros por defecto: 30 aviones, 2 pistas, 3 operarios, cola de 6 y 3 pantallas. Los tiempos están en ms; cada tipo de espera tiene 30 muestras por configuración.

| Tipo de espera | Media (1 puerta) | Máxima (1 puerta) | Media (8 puertas) | Máxima (8 puertas) |
|---|---:|---:|---:|---:|
| Puerta | 643,48 | 1314,26 | 132,17 | 327,17 |
| Servicios | 16,09 | 21,93 | 61,10 | 191,12 |
| Pista de aterrizaje | 0,01 | 0,21 | 16,54 | 30,94 |
| Pista de despegue | 0,03 | 0,17 | 9,92 | 22,32 |

Ambas ejecuciones imprimieron `OK` en los invariantes. Con una puerta casi todos los aviones esperan fuera y apenas compiten por las pistas y los servicios. Con ocho puertas la espera media de puerta baja un 79,5 %, pero aumenta la competencia por las pistas y los operarios. Esto coincide con la predicción. Los tiempos corresponden a una ejecución por configuración y pueden variar según el planificador del sistema operativo.

## Modos de fallo

### Carrera

Comando: `aeropuerto --fallo carrera --estres 10`.

Salida relevante:

```text
  ejecución 1 de 10: INVARIANTE ROTO -> operaciones = 44, esperado 150
  ejecución 2 de 10: INVARIANTE ROTO -> operaciones = 37, esperado 150
  ejecución 3 de 10: INVARIANTE ROTO -> operaciones = 33, esperado 150
  ejecución 4 de 10: INVARIANTE ROTO -> operaciones = 39, esperado 150
  ejecución 5 de 10: INVARIANTE ROTO -> operaciones = 38, esperado 150
  ejecución 6 de 10: INVARIANTE ROTO -> operaciones = 37, esperado 150
  ejecución 7 de 10: INVARIANTE ROTO -> operaciones = 42, esperado 150
  ejecución 8 de 10: INVARIANTE ROTO -> operaciones = 33, esperado 150
  ejecución 9 de 10: INVARIANTE ROTO -> operaciones = 39, esperado 150
  ejecución 10 de 10: INVARIANTE ROTO -> operaciones = 39, esperado 150

--estres 10: 0 OK, 10 con invariantes rotos (misma configuración en todas).
```

En el modo carrera se separa la lectura del contador de su actualización. Dos hilos pueden leer el mismo valor y guardar el mismo resultado incrementado, perdiendo una operación. Los valores cambian porque el sistema operativo no ejecuta los hilos siempre en el mismo orden. Las diez ejecuciones realizadas rompieron el invariante.

### Interbloqueo

Comando: `aeropuerto --fallo interbloqueo --estres 10`.

Salida relevante:

```text
*** VIGILANTE (ejecución 1 de 10): sin progreso durante 2000 ms. Posible interbloqueo, livelock o despertar perdido. ***
Se termina el proceso: los hilos bloqueados no se pueden despertar.
```

El avión pide pista primero y después puerta sin liberar la pista. Los aviones que ocupan puertas pueden estar esperando una pista para despegar, mientras los que ocupan pistas esperan una puerta. Se produce una espera circular. El vigilante detectó la falta de progreso en la primera ejecución y terminó el proceso completo, por lo que no se realizaron las nueve restantes.

### Inanición

Comando: `aeropuerto --fallo inanicion --estres 10`.

Salida relevante:

```text
--estres 10: 10 OK, 0 con invariantes rotos (misma configuración en todas).
```

El modo da prioridad a los aterrizajes cuando hay solicitudes de ambos tipos. Esto puede retrasar los despegues sin romper el contador de operaciones. Que las diez ejecuciones terminen correctamente no demuestra ni descarta la inanición. Falta comparar la espera máxima de despegue con la configuración del enunciado (`--pistas 1 --puertas 40 --aviones 40`), con y sin `--fallo inanicion`.

## Competición

Resultado verificado en Debug: 521537800 (OK). Pendientes las medianas en Release con 1, 2, 4 y 8 hilos, el número de núcleos del equipo y la explicación de los tiempos.

## Registro de elaboración

El 1/12/2026 se utilizó ChatGPT para extraer y explicar los resultados de los cinco archivos de salida aportados (puerta1.txt, puerta8.txt, carrera.txt, interbloqueo.txt e inanicion.txt). No se han inventado resultados de pruebas pendientes.
