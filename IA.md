Registro de las consultas realizadas a la IA por cada miembro del grupo (apartado 1.3 del enunciado).

---

## Persona 5 (`kike`) — `Avion` y `main`

### Consulta 1 — Cómo provocar un interbloqueo en el avión

- **Fecha**: 24/11/2026
- **Miembro del equipo**: `kike` (Persona 5)
- **Herramienta usada**: Gemini
- **Prompt exacto**:
  > Estoy haciendo la clase Avion y tengo que meter el modo `--fallo interbloqueo`. En el caso normal pido primero la puerta y luego la pista para aterrizar. Qué tendría que cambiar en ese orden para que se produzca un interbloqueo sin que me des el código hecho?

- **Respuesta obtenida (parte relevante)**: Me explicó que, si todos los aviones piden primero la puerta y después la pista, no se genera una espera circular. Para provocar el interbloqueo, tendría que cambiar el orden y pedir primero la pista, aterrizar y, sin soltarla, pedir la puerta. De esta forma, si hay aviones esperando una pista para despegar mientras otros tienen la pista ocupada y esperan una puerta libre, pueden acabar bloqueándose entre ellos.

- **Qué se incorporó**: Añadí un `if (_interbloqueo)` en `Avion::ejecutar()` para que, en ese modo, el avión pida primero la pista, espere el tiempo del aterrizaje y después solicite la puerta sin liberar la pista.

- **Qué se descartó o corrigió y por qué**: Gemini también propuso añadir un `sleep` antes de solicitar la puerta para facilitar que se produjera el fallo, pero no fue necesario, ya que con los tiempos que teníamos el interbloqueo se producía igualmente.

---

### Consulta 2 — Por qué el `main` no terminaba al finalizar

- **Fecha**: 24/11/2026
- **Miembro del equipo**: `kike` (Persona 5)
- **Herramienta usada**: Gemini
- **Prompt exacto**:
  > En el main lanzo los hilos de aviones, operarios, pantallas y el operador, y al final les hago `join()` a todos. Los aviones terminan bien pero el programa no acaba nunca, porque puede ser?

- **Respuesta obtenida**: Me explicó que los hilos de los aviones sí terminan, pero los operarios, las pantallas y el operador siguen ejecutándose porque están en bucles esperando a que se cumpla una condición. Al hacer `join()` sin avisarles de que ya no van a llegar más aviones, se quedan esperando indefinidamente. Para solucionarlo, primero hay que esperar a que terminen los aviones, después avisar al resto de hilos mediante un método de cierre que active un booleano y llame a `notify_all()`, y finalmente esperar a que terminen esos otros hilos.

- **Qué se incorporó**: En `main.cpp` separé los `join()`. Primero espero a que terminen los aviones, después llamo a `servicios.cerrar()` y `torre.cerrarPanel()`, y por último hago `join()` de los operarios, las pantallas y el operador.

- **Qué se descartó o corrigió y por qué**: También se planteó usar `detach()` para los hilos que se ejecutan en segundo plano, pero lo descarté porque el enunciado pide que todos los hilos se cierren correctamente y de forma controlada.

---

## Persona 4 — ServiciosTierra

### Consulta 1 — Simplificación del código de ServiciosTierra

- **Fecha**: 24/11/2026
- **Miembro del equipo**: Persona 4
- **Herramienta usada**: ChatGPT
- **Prompt exacto**:
  > Dame una idea de como simplificar el codigo.

- **Respuesta obtenida**: ChatGPT propuso una implementación más sencilla de los servicios de tierra utilizando una cola, un mutex, una variable de condición y un vector para guardar los servicios pendientes de cada avión.

- **Qué se incorporó**: La estructura de la cola de trabajos, el contador de servicios pendientes y las funciones para añadir trabajos y esperar a que terminen.

- **Qué se descartó o corrigió y por qué**: Se intentó reducir el uso de elementos de C++ que no entendía bien para que el código fuera más fácil de seguir y explicar.

---

### Consulta 2 — Uso de referencias en C++

- **Fecha**: 24/11/2026
- **Miembro del equipo**: Persona 4
- **Herramienta usada**: ChatGPT
- **Prompt exacto**:
  > Si quito los & no pasa nada no?

- **Respuesta obtenida**: Me explicó que las referencias permiten utilizar los objetos originales en lugar de crear copias de ellos. En algunos casos no se pueden quitar porque necesitamos compartir los mismos objetos entre varias clases.

- **Qué se incorporó**: Se mantuvieron las referencias de Contexto y TorreControl para poder acceder a las estadísticas, al vigilante y al contador de operaciones.

- **Qué se descartó o corrigió y por qué**: Se descartó quitar todas las referencias porque era necesario utilizar los mismos objetos que el resto del programa.

---

### Consulta 3 — Comprobar la compilación del proyecto

- **Fecha**: 30/11/2026
- **Miembro del equipo**: Persona 4
- **Herramienta usada**: ChatGPT
- **Prompt exacto**:
  > Como compruebo que compila

- **Respuesta obtenida**: Me explicó cómo configurar y compilar el proyecto utilizando CMake. También me indicó cómo solucionar un problema con la configuración antigua de la carpeta build.

- **Qué se incorporó**: Se compiló el proyecto completo después de unir los cambios de las distintas ramas y se hizo una prueba con 30 aviones.

- **Qué se descartó o corrigió y por qué**: Durante la prueba apareció un error en el contador de operaciones. Se comprobó que las funciones encargadas de contar las operaciones todavía estaban pendientes de implementar en TorreControl, por lo que no era necesario modificar ServiciosTierra por ese error.

---

## Persona 4 — Consultas adicionales (01/12/2026)

- **Herramienta:** ChatGPT.
- **Prompt exacto:** «Comenta este codigo super detallado como ayer rapido» (acompañado del código de main.cpp).
- **Respuesta e incorporación:** versión comentada del código, con explicaciones de los hilos, el cierre y los invariantes. No se solicitó cambiar su funcionamiento.
- **Archivos y commit:** caso/main.cpp, 11b942b. No se solicitó una alternativa funcional.

- **Herramienta:** ChatGPT.
- **Prompt exacto:** «Este ahora» (acompañado del código de Avion.cpp).
- **Respuesta e incorporación:** comentarios explicativos sobre el constructor, aterrizaje, servicios, despegue e interbloqueo. No se solicitó cambiar el funcionamiento.
- **Archivos y commit:** caso/Avion.cpp, 11b942b.

- **Herramienta:** ChatGPT.
- **Prompt exacto:** «Da error que tengo que cambiar» (acompañado de la salida de compilación con C3489).
- **Respuesta e incorporación:** quitar la captura redundante de t en la lambda de Producto.cpp. Se descartó capturar t por referencia porque cada hilo necesita su propia copia.
- **Archivos y commit:** competicion/Producto.cpp, bd146a7.

- **Herramienta:** ChatGPT.
- **Prompt exacto:** «Exponemos ahora en 10 minutos. Pasa las cosas que falta para subirlo a github».
- **Respuesta e incorporación:** borradores de documentación y comandos de pruebas a partir del enunciado y del repositorio. Los resultados aún no medidos se dejaron pendientes, sin inventarlos.
- **Archivos:** DISENO.md, EXPERIMENTOS.md, README.md, IA.md. El commit se podrá identificar con git log después de subirlos.

Nota: este anexo no sustituye el registro completo de las consultas anteriores. Hay que añadir los prompts originales de generación de código y sus commits, corregir cualquier prompt que no sea literal y completar las entradas de todos los miembros.
