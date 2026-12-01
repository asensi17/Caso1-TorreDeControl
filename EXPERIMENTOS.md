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

El modo da prioridad a los aterrizajes cuando hay solicitudes de ambos tipos. Esto puede retrasar los despegues sin romper el contador de operaciones. Que las diez ejecuciones terminen correctamente no demuestra ni descarta la inanición. Se comparó también la configuración del enunciado (`--pistas 1 --puertas 40 --aviones 40`), con y sin `--fallo inanicion`, en Debug. Cada espera tiene 40 muestras.

| Tipo de espera | Media normal (ms) | Máxima normal (ms) | Media con inanición (ms) | Máxima con inanición (ms) |
|---|---:|---:|---:|---:|
| Servicios | 16,17 | 24,45 | 15,99 | 19,67 |
| Aterrizaje | 515,87 | 1086,12 | 252,14 | 523,60 |
| Despegue | 58,55 | 64,32 | 561,05 | 591,39 |
| Puerta | 0,00 | 0,08 | 0,00 | 0,00 |

La espera máxima de despegue aumenta 9,19 veces (de 64,32 a 591,39 ms). La espera media también aumenta aproximadamente 9,58 veces. En cambio, los aterrizajes esperan menos. Esto muestra el efecto de quitar la alternancia: los despegues tienen que esperar mientras haya aterrizajes pendientes. No hace falta que se rompa un invariante para observar este problema.

## Competición

Equipo de pruebas: Intel Core i7-14650HX, 16 núcleos físicos y 24 procesadores lógicos, Windows, Visual Studio. Compilación Release correcta. Se ejecutó `competicion --hilos H --veces 5` para H = 1, 2, 4 y 8. Todos devolvieron 521537800, el resultado que se había verificado con `--comprobar` en Debug.

| Hilos | Medición 1 (ms) | Medición 2 (ms) | Medición 3 (ms) | Medición 4 (ms) | Medición 5 (ms) | Mediana (ms) |
|---:|---:|---:|---:|---:|---:|---:|
| 1 | 3765,49 | 3739,09 | 3731,99 | 3731,45 | 3704,92 | 3731,99 |
| 2 | 2808,25 | 2814,35 | 2806,72 | 2832,27 | 2802,00 | 2808,25 |
| 4 | 1642,87 | 1637,11 | 1646,62 | 1647,40 | 1642,54 | 1642,87 |
| 8 | 986,589 | 944,001 | 996,931 | 988,508 | 999,403 | 988,508 |

Al repartir los valores entre varios hilos, cada uno calcula un producto parcial y al final se combinan los resultados. Con 8 hilos obtenemos el mejor tiempo de las configuraciones probadas: aproximadamente 3,78 veces más rápido que con un hilo, con una reducción del tiempo del 73,51 %. La mejora no es perfectamente proporcional al número de hilos por el coste de crearlos, coordinarlos y compartir recursos del procesador. Elegimos 8 hilos para la competición.

## Registro de elaboración

El 1/12/2026 se utilizó ChatGPT para extraer y explicar los resultados de los cinco archivos de salida aportados (puerta1.txt, puerta8.txt, carrera.txt, interbloqueo.txt e inanicion.txt). No se han inventado resultados de pruebas pendientes.

También se utilizó ChatGPT para incorporar las estadísticas reales de normal40.txt e inanicion40.txt, los tiempos de competición en Release y los datos del procesador proporcionados por el miembro del equipo.
