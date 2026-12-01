# Diseño — Caso 1: Torre de control

## Monitores y predicados

| Monitor | Operación | Espera mientras… | Quién avisa |
|---|---|---|---|
| Semaforo | acquire() | No hay permisos disponibles | release(), con notify_one() |
| Semaforo | tryAcquireFor() | No hay permisos, hasta agotar el plazo | release(), con notify_one() |
| TorreControl (pistas) | pedirPista() | La solicitud del avión no tiene pista asignada | intentarAsignar(), con notify_all() al asignar pistas |
| ServiciosTierra | encolar() | La cola está llena y sigue abierta | operario() al sacar un trabajo, o cerrar() |
| ServiciosTierra | operario() | La cola está vacía y sigue abierta | encolar() al añadir trabajo, o cerrar() |
| ServiciosTierra | esperarServicios() | Al avión le queda algún servicio pendiente | operario() al terminar un servicio |
| TorreControl (cierre del panel) | pantalla() y operador() | Espera temporizada o aviso; comprueba si el panel se ha cerrado al despertar | actualizarEstado() y cerrarPanel() notifican a los hilos |

## Recursos compartidos

Las pistas se protegen con un mutex. Hay dos colas FIFO, una para aterrizajes y otra para despegues. Si hay solicitudes de ambos tipos, se alternan salvo en el modo inanición. Las puertas utilizan el Semaforo propio y un mutex para guardar qué aviones tienen puerta.

La cola de servicios es FIFO y tiene capacidad limitada. Se protege con un mutex y una variable de condición. Los operarios sacan el trabajo bajo protección y lo realizan fuera de la sección crítica. Cada avión tiene un contador de tres servicios pendientes. Cuando llega a cero puede continuar.

El panel utiliza shared_mutex: las pantallas leen con shared_lock y las escrituras utilizan unique_lock. El cierre se protege con otro mutex. El contador de operaciones usa incrementos atómicos en modo normal.

## Cierre e invariantes

Primero terminan los aviones; después main cierra los servicios y el panel y espera a los demás hilos. Cada aterrizaje, servicio y despegue registra progreso.

Se exige que no se compartan pistas, que no se supere la capacidad de puertas, que no haya despegues con servicios pendientes y que el total final sea 5 × aviones. El semáforo limita las puertas; queda pendiente la comprobación explícita de su capacidad. El panel actual también necesita ajustar la periodicidad y la publicación de avisos a lo indicado en el enunciado.
