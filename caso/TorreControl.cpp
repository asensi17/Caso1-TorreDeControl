#include "TorreControl.h"

#include <chrono>
#include <iostream>
#include <thread>
#include <utility>
#include <vector>

// Constructor de la clase TorreControl.
// Recibe el contexto general de la simulación, el número de pistas,
// el número de puertas y el número total de aviones.
TorreControl::TorreControl(const Contexto& ctx, int pistas, int puertas, int aviones)

// Guardamos una referencia al contexto compartido.
// Contiene la configuración, las estadísticas, la traza y el vigilante.
    : _ctx(ctx),

    // Referencia al objeto de estadísticas.
    // Nos permite registrar tiempos de espera y posibles violaciones.
    _stats(ctx.estadisticas),

    // Guardamos los recursos disponibles en el aeropuerto.
    _numPistas(pistas),
    _numPuertas(puertas),

    // Guardamos el número total de aviones para validar sus identificadores
    // y dimensionar los vectores que almacenan su información.
    _numAviones(aviones),

    // Consultamos si está activado el modo de fallo "inanicion".
    // En ese modo los aterrizajes tienen prioridad sobre los despegues.
    _inanicion(ctx.config.fallo("inanicion")),

    // Creamos un vector que representa el estado de cada pista.
    // Inicialmente todas están libres, por eso utilizamos -1.
    // Si una pista contiene un avión, almacenará su identificador.
    _pistaAvion(pistas > 0 ? static_cast<size_t>(pistas) : 0, -1),

    // Inicializamos el semáforo contador con tantas plazas como puertas.
    // Cada avión que consigue una puerta consume un permiso (acquire).
    // Cuando libera la puerta, devuelve el permiso (release).
    // Así evitamos que haya más aviones en puertas que puertas disponibles.
    _semPuertas(puertas > 0 ? puertas : 0),

    // Vector que indica si cada avión tiene actualmente una puerta asignada.
    // false significa que todavía no tiene ninguna puerta.
    _avionTienePuerta(aviones > 0 ? static_cast<size_t>(aviones) : 0, false),

    // Almacenamos el estado inicial de todos los aviones.
    // Por ejemplo: "en aproximacion", "en puerta" o "despegado".
    _estadosAviones(aviones > 0 ? static_cast<size_t>(aviones) : 0, "inicial"),

    // Comprobamos si está activado el modo de fallo "carrera".
    // Este modo permite simular actualizaciones perdidas en el contador
    // de operaciones para demostrar el problema de las condiciones de carrera.
    _modoCarrera(ctx.config.fallo("carrera")) {

    // El cuerpo del constructor está vacío porque todos los atributos
    // se inicializan directamente en la lista de inicialización.
}


// Busca una pista que esté libre en el aeropuerto.
// El método es const porque únicamente consulta información,
// no modifica ningún atributo de la clase.
int TorreControl::buscarPistaLibre() const {

    // Recorremos todas las pistas disponibles, desde la primera hasta la última.
    for (int i = 0; i < _numPistas; ++i) {

        // Consultamos el vector que almacena qué avión ocupa cada pista.
        // El valor -1 indica que la pista está libre.
        if (_pistaAvion[static_cast<size_t>(i)] == -1) {

            // Si encontramos una pista libre, devolvemos su índice.
            return i;
        }
    }

    // Si terminamos el recorrido y no encontramos ninguna pista libre,
    // devolvemos -1 para indicar que todas están ocupadas.
    return -1;
}



// Comprueba que se cumple el invariante de las pistas.
// Recibe "punto" para identificar en qué parte del programa
// se ha realizado la comprobación.
void TorreControl::revisarInvariante(const std::string& punto) {

    // Variable auxiliar que contará las pistas que realmente están ocupadas.
    int ocupadasReales = 0;

    // Recorremos todas las pistas del aeropuerto.
    for (int i = 0; i < _numPistas; ++i) {

        // Si el valor es distinto de -1, significa que hay un avión
        // ocupando esa pista.
        if (_pistaAvion[static_cast<size_t>(i)] != -1) {

            // Incrementamos el contador de pistas ocupadas.
            ++ocupadasReales;
        }
    }

    // Comprobamos tres condiciones:
    // 1. El contador de pistas ocupadas no puede ser negativo.
    // 2. No puede superar el número total de pistas disponibles.
    // 3. Debe coincidir con el número de pistas que realmente están ocupadas.
    if (_pistasOcupadas < 0 ||
        _pistasOcupadas > _numPistas ||
        ocupadasReales != _pistasOcupadas) {

        // Si alguna condición falla, registramos una violación
        // indicando dónde se ha producido y cuáles son los valores.
        _stats.violacion("Invariante de pistas en " + punto +
            ": contador=" + std::to_string(_pistasOcupadas) +
            ", ocupadas=" + std::to_string(ocupadasReales));
    }
}

void TorreControl::intentarAsignar() {

    // Comprobamos que el estado de las pistas cumple el invariante:
    // el contador de pistas ocupadas debe coincidir con las realmente ocupadas.
    revisarInvariante("intentarAsignar");

    // Indica si durante esta ejecución se ha asignado alguna pista.
    bool asignoAlgo = false;

    // Seguimos intentando asignar pistas mientras haya recursos y solicitudes.
    while (true) {

        // Buscamos una pista libre.
        // Si devuelve -1, significa que todas están ocupadas.
        int pista = buscarPistaLibre();

        if (pista == -1) {
            break;
        }

        // Comprobamos si hay aviones esperando para aterrizar o despegar.
        bool hayAterrizaje = !_colaAterrizajes.empty();
        bool hayDespegue = !_colaDespegues.empty();

        // Si no hay ninguna solicitud pendiente, terminamos.
        if (!hayAterrizaje && !hayDespegue) {
            break;
        }

        // Variable que indica qué tipo de solicitud vamos a atender.
        bool tomarAterrizaje = false;

        // Si está activado el modo inanición, damos prioridad a los aterrizajes.
        if (_inanicion) {
            tomarAterrizaje = hayAterrizaje;
        }

        // Si hay solicitudes de ambos tipos, alternamos entre aterrizajes y despegues.
        else if (hayAterrizaje && hayDespegue) {
            tomarAterrizaje = !_ultimoFueAterrizaje;
        }

        // Si solo hay solicitudes de un tipo, atendemos las que estén esperando.
        else {
            tomarAterrizaje = hayAterrizaje;
        }

        // Variable donde guardaremos la solicitud que vamos a asignar.
        Solicitud sol;

        // Si hemos elegido un aterrizaje...
        if (tomarAterrizaje) {

            // Cogemos la primera solicitud de la cola de aterrizajes.
            sol = _colaAterrizajes.front();

            // La eliminamos de la cola.
            _colaAterrizajes.pop_front();
        }
        else {

            // Cogemos la primera solicitud de la cola de despegues.
            sol = _colaDespegues.front();

            // La eliminamos de la cola.
            _colaDespegues.pop_front();
        }

        // Registramos qué avión ocupa la pista seleccionada.
        _pistaAvion[static_cast<size_t>(pista)] = sol.idAvion;

        // Incrementamos el número de pistas ocupadas.
        ++_pistasOcupadas;

        // Guardamos qué tipo de solicitud se ha atendido para poder alternar
        // correctamente en la siguiente asignación.
        _ultimoFueAterrizaje = tomarAterrizaje;

        // Guardamos en la solicitud el número de pista que se le ha asignado.
        sol.pista = pista;

        // Añadimos la solicitud a la lista de solicitudes que ya tienen pista
        // asignada y están listas para continuar.
        _solicitudesListas.push_back(sol);

        // Indicamos que se ha realizado al menos una asignación.
        asignoAlgo = true;

        // Volvemos a comprobar que el estado de las pistas sigue siendo correcto.
        revisarInvariante("trasAsignar");
    }

    // Si hemos asignado alguna pista, avisamos a los hilos que están esperando.
    if (asignoAlgo) {
        _cvPistas.notify_all();
    }
}

int TorreControl::pedirPista(int idAvion, bool esAterrizaje) {

    // Adquirimos el mutex para proteger los datos relacionados con las pistas.
    // unique_lock permite desbloquear el mutex automáticamente al salir del método.
    std::unique_lock<std::mutex> lock(_mPistas);

    // Comprobamos que exista al menos una pista configurada.
    if (_numPistas <= 0) {

        // Registramos una violación si no hay pistas disponibles en la configuración.
        _stats.violacion("Sin pistas configuradas al pedir pista (avion " +
            std::to_string(idAvion) + ")");

        // Devolvemos -1 para indicar que no se ha podido asignar una pista.
        return -1;
    }

    // Creamos una nueva solicitud de pista.
    Solicitud sol;

    // Asignamos un identificador único a la solicitud.
    sol.id = ++_contadorSolicitudes;

    // Guardamos el identificador del avión que realiza la petición.
    sol.idAvion = idAvion;

    // Indicamos si la solicitud corresponde a un aterrizaje o a un despegue.
    sol.esAterrizaje = esAterrizaje;

    // Guardamos el instante en el que se realiza la petición.
    sol.llegada = std::chrono::steady_clock::now();

    // Introducimos la solicitud en la cola que corresponda.
    if (esAterrizaje) {
        _colaAterrizajes.push_back(sol);
    }
    else {
        _colaDespegues.push_back(sol);
    }

    // Intentamos asignar inmediatamente una pista libre a alguna solicitud.
    intentarAsignar();

    // Guardamos el identificador de esta solicitud para localizarla después.
    int idBuscado = sol.id;

    // Esperamos hasta que nuestra solicitud aparezca en la lista de solicitudes
    // que ya tienen una pista asignada.
    _cvPistas.wait(lock, [&]() {

        // Recorremos las solicitudes que ya tienen pista asignada.
        for (const auto& item : _solicitudesListas) {

            // Comprobamos si alguna corresponde a nuestra solicitud.
            if (item.id == idBuscado) {
                return true;
            }
        }

        // Si no encontramos nuestra solicitud, seguimos esperando.
        return false;
        });

    // Inicializamos la variable donde guardaremos el número de pista asignada.
    int pistaAsignada = -1;

    // Calculamos cuánto tiempo ha esperado el avión desde que solicitó la pista.
    auto espera = std::chrono::steady_clock::now() - sol.llegada;

    // Recorremos la lista de solicitudes que ya tienen una pista asignada.
    for (auto it = _solicitudesListas.begin();
        it != _solicitudesListas.end(); ++it) {

        // Comprobamos si el identificador coincide con nuestra solicitud.
        if (it->id == idBuscado) {

            // Guardamos el número de pista asignada.
            pistaAsignada = it->pista;

            // Calculamos cuánto tiempo ha esperado el avión.
            espera = std::chrono::steady_clock::now() - it->llegada;

            // Eliminamos la solicitud de la lista porque ya ha sido atendida.
            _solicitudesListas.erase(it);

            // Salimos del bucle porque ya hemos encontrado la solicitud.
            break;
        }
    }

    // Registramos el tiempo de espera del avión en las estadísticas.
    // El primer argumento indica si ha sido un aterrizaje o un despegue.
    // El segundo argumento contiene el tiempo que ha esperado.
    _stats.registrarEspera(
        esAterrizaje ? "pista_aterrizaje" : "pista_despegue",
        espera
    );

	revisarInvariante("finPedirPista"); // Comprobamos de nuevo el invariante de las pistas al finalizar la petición.

	return pistaAsignada; // Devolvemos el número de pista asignada al avión.
}

// Método para solicitar una pista de aterrizaje para un avión.
int TorreControl::pedirPistaAterrizaje(int idAvion) {

    // Llamamos al método general pedirPista().
    // El primer argumento es el identificador del avión.
    // El segundo argumento (true) indica que es un aterrizaje.
    return pedirPista(idAvion, true);
}

// Método para solicitar una pista de despegue para un avión.
int TorreControl::pedirPistaDespegue(int idAvion) {

    // Llamamos al método general pedirPista().
    // El primer argumento identifica al avión.
    // El segundo argumento (false) indica que es un despegue.
    return pedirPista(idAvion, false);
}

void TorreControl::soltarPista(int pista, int idAvion) {

    // Bloqueamos el mutex para proteger los datos compartidos de las pistas.
    // Se desbloqueará automáticamente al salir del método.
    std::lock_guard<std::mutex> lock(_mPistas);

    // Comprobamos que el índice de la pista esté dentro del rango válido.
    if (pista < 0 || pista >= _numPistas) {

        // Registramos una violación si el índice no es válido.
        _stats.violacion("soltarPista con indice fuera de rango: " +
            std::to_string(pista));

        return;
    }

    // Convertimos el índice a size_t porque es el tipo utilizado
    // habitualmente para acceder a posiciones de vectores.
    auto idx = static_cast<size_t>(pista);

    // Comprobamos si la pista ya estaba libre.
    if (_pistaAvion[idx] == -1) {

        // No podemos liberar una pista que ya está libre.
        _stats.violacion("soltarPista sobre una pista ya libre: " +
            std::to_string(pista));

        return;
    }

    // Comprobamos que el avión que intenta liberar la pista
    // sea realmente el que la está ocupando.
    if (_pistaAvion[idx] != idAvion) {

        // Registramos una violación si otro avión intenta liberarla.
        _stats.violacion("El avion " + std::to_string(idAvion) +
            " intento soltar la pista " + std::to_string(pista) +
            " ocupada por " + std::to_string(_pistaAvion[idx]));

        return;
    }

    // Marcamos la pista como libre utilizando -1.
    _pistaAvion[idx] = -1;

    // Reducimos el contador de pistas ocupadas.
    --_pistasOcupadas;

    // Comprobamos que el estado de las pistas siga siendo correcto.
    revisarInvariante("trasSoltarPista");

    // Como ahora hay una pista libre, intentamos asignársela
    // a alguno de los aviones que están esperando.
    intentarAsignar();
}

// --------------------------------------------------
// PERSONA 3: GESTION DE PUERTAS
// --------------------------------------------------

void TorreControl::pedirPuerta(int idAvion) {

    // Comprobamos que el identificador del avión sea válido.
    if (idAvion < 0 || idAvion >= _numAviones) {

        // Registramos una violación si el identificador está fuera de rango.
        _stats.violacion("Id de avion incorrecto al pedir puerta: " +
            std::to_string(idAvion));

        return;
    }

    // Comprobamos que haya puertas configuradas.
    if (_numPuertas <= 0) {

        // Registramos una violación si no hay puertas disponibles.
        _stats.violacion("No hay puertas configuradas");

        return;
    }

    // Comprobamos que el avión no tenga ya una puerta asignada.
    {
        // Bloqueamos el mutex para consultar el estado de las puertas.
        std::lock_guard<std::mutex> lock(_mPuertas);

        if (_avionTienePuerta[static_cast<size_t>(idAvion)]) {

            // Si ya tiene una puerta, registramos una violación.
            _stats.violacion("El avion " + std::to_string(idAvion) +
                " ya tiene una puerta");

            return;
        }
    }

    // Guardamos el instante en el que comienza la espera.
    auto inicio = std::chrono::steady_clock::now();

    // Solicitamos una puerta mediante el semáforo.
    // Si no hay puertas disponibles, el hilo queda bloqueado hasta que
    // otro avión libere una.
    _semPuertas.acquire();

    {
        // Volvemos a bloquear el mutex para modificar el estado compartido.
        std::lock_guard<std::mutex> lock(_mPuertas);

        // Segunda comprobación por si el mismo avión ha realizado
        // dos solicitudes simultáneas.
        if (_avionTienePuerta[static_cast<size_t>(idAvion)]) {

            // Registramos la solicitud duplicada.
            _stats.violacion("El avion " + std::to_string(idAvion) +
                " ha solicitado dos puertas");

            // Devolvemos el permiso al semáforo porque no vamos a utilizarlo.
            _semPuertas.release();

            return;
        }

        // Indicamos que el avión ya tiene una puerta asignada.
        _avionTienePuerta[static_cast<size_t>(idAvion)] = true;
    }

    // Calculamos cuánto tiempo ha esperado el avión para conseguir una puerta.
    auto espera = std::chrono::steady_clock::now() - inicio;

    // Registramos el tiempo de espera en las estadísticas.
    _stats.registrarEspera("puerta", espera);
}

void TorreControl::soltarPuerta(int idAvion) {

    // Comprobamos que el identificador del avión sea válido.
    if (idAvion < 0 || idAvion >= _numAviones) {

        // Registramos una violación si el identificador está fuera de rango.
        _stats.violacion("Id de avion incorrecto al soltar puerta: " +
            std::to_string(idAvion));

        return;
    }

    {
        // Bloqueamos el mutex para proteger el estado de las puertas.
        std::lock_guard<std::mutex> lock(_mPuertas);

        // Comprobamos que el avión tenga una puerta asignada.
        if (!_avionTienePuerta[static_cast<size_t>(idAvion)]) {

            // Si no tiene ninguna puerta, registramos una violación.
            _stats.violacion("El avion " + std::to_string(idAvion) +
                " intenta soltar una puerta que no tiene");

            return;
        }

        // Indicamos que el avión ya no tiene una puerta asignada.
        _avionTienePuerta[static_cast<size_t>(idAvion)] = false;
    }

    // Devolvemos el permiso al semáforo para que otro avión
    // pueda conseguir una puerta.
    _semPuertas.release();
}

// --------------------------------------------------
// PERSONA 3: ESTADOS DE LOS AVIONES
// --------------------------------------------------

void TorreControl::actualizarEstado(int idAvion, const std::string& estado) {

    // Comprobamos que el identificador del avión sea válido.
    if (idAvion < 0 || idAvion >= _numAviones) {

        // Registramos una violación si el identificador está fuera de rango.
        _stats.violacion("Id de avion incorrecto al actualizar estado: " +
            std::to_string(idAvion));

        return;
    }

    {
        // Bloqueamos el mutex de lectura y escritura para modificar el panel.
        std::unique_lock<std::shared_mutex> lock(_mPanel);

        // Actualizamos el estado del avión correspondiente.
        _estadosAviones[static_cast<size_t>(idAvion)] = estado;

        // Añadimos un aviso indicando qué avión ha cambiado de estado.
        _avisos.push_back(
            "Avion " + std::to_string(idAvion) + ": " + estado
        );
    }

    // Avisamos a las pantallas y al operador de que hay novedades.
    _cvPanel.notify_all();
}

// --------------------------------------------------
// PERSONA 3: CONTADOR DE OPERACIONES
// --------------------------------------------------

void TorreControl::registrarOperacion() {

    // Comprobamos si estamos en modo normal o en modo de simulación de carrera.
    if (!_modoCarrera) {

        // Modo normal:
        // Incrementamos el contador de forma atómica y segura.
        _operaciones.fetch_add(1);
    }
    else {

        // Modo carrera:
        // Leemos el valor actual del contador.
        long valor = _operaciones.load();

        // Introducimos una pequeña pausa para facilitar que otros hilos
        // puedan leer el mismo valor antes de actualizarlo.
        std::this_thread::sleep_for(std::chrono::milliseconds(1));

        // Guardamos el valor anterior incrementado en uno.
        // Si otro hilo ha actualizado el contador durante la pausa,
        // podemos sobrescribir su incremento y perder una operación.
        _operaciones.store(valor + 1);
    }
}

// Método que devuelve el número total de operaciones realizadas.
long TorreControl::operaciones() {

    // Leemos el valor actual del contador atómico y lo devolvemos.
    return _operaciones.load();
}

// --------------------------------------------------
// PERSONA 3: PANTALLAS Y OPERADOR
// --------------------------------------------------

void TorreControl::pantalla(int id) {

    // Guardamos los estados que se mostraron en la iteración anterior.
    // Esto permite detectar si ha habido algún cambio.
    std::vector<std::string> estadosAnteriores;

    // Mantenemos la pantalla funcionando hasta que se cierre el panel.
    while (true) {

        {
            // Bloqueamos el mutex encargado de proteger el cierre del panel.
            std::unique_lock<std::mutex> lock(_mCierrePanel);

            // Esperamos una notificación o hasta que transcurran 250 ms.
            _cvPanel.wait_for(lock, std::chrono::milliseconds(250));

            // Comprobamos si se ha solicitado cerrar el panel.
            if (_panelCerrado) {
                break;
            }
        }

        // Creamos un vector para almacenar los estados actuales de los aviones.
        std::vector<std::string> estadosActuales;

        {
            // Adquirimos un bloqueo compartido para consultar los estados.
            // Permite que varias pantallas lean simultáneamente el panel.
            std::shared_lock<std::shared_mutex> lock(_mPanel);

            // Copiamos los estados actuales de los aviones.
            estadosActuales = _estadosAviones;
        }

        // Comparamos los estados actuales con los anteriores.
        // Solo mostramos la información si ha habido algún cambio.
        if (estadosActuales != estadosAnteriores) {

            // Mostramos el identificador de la pantalla.
            std::cout << "[PANTALLA " << id << "]\n";

            // Recorremos todos los estados de los aviones.
            for (size_t i = 0; i < estadosActuales.size(); ++i) {

                // Mostramos el identificador del avión y su estado actual.
                std::cout << "Avion " << i << ": "
                    << estadosActuales[i] << '\n';
            }
        }

        // Actualizamos la copia de los estados anteriores.
        // Así podremos compararlos en la siguiente iteración.
        estadosAnteriores = estadosActuales;
    }
}

void TorreControl::operador() {

    // Mantenemos el operador funcionando hasta que se cierre el panel.
    while (true) {

        {
            // Bloqueamos el mutex encargado de proteger el cierre del panel.
            std::unique_lock<std::mutex> lock(_mCierrePanel);

            // Esperamos una notificación o hasta que transcurran 250 ms.
            _cvPanel.wait_for(lock, std::chrono::milliseconds(250));

            // Comprobamos si se ha solicitado cerrar el panel.
            if (_panelCerrado) {
                break;
            }
        }

        // Creamos un vector para almacenar los avisos pendientes.
        std::vector<std::string> avisosActuales;

        {
            // Bloqueamos el acceso exclusivo al panel porque vamos a modificar
            // el vector de avisos.
            std::unique_lock<std::shared_mutex> lock(_mPanel);

            // Intercambiamos el contenido de _avisos con avisosActuales.
            // Así recogemos todos los avisos pendientes y dejamos _avisos vacío.
            avisosActuales.swap(_avisos);
        }

        // Recorremos todos los avisos que hemos recogido.
        for (const auto& aviso : avisosActuales) {

            // Mostramos cada aviso por pantalla.
            std::cout << "[OPERADOR] " << aviso << '\n';
        }
    }
}

void TorreControl::cerrarPanel() {

    {
        // Bloqueamos el mutex para proteger la variable _panelCerrado.
        std::lock_guard<std::mutex> lock(_mCierrePanel);

        // Indicamos que el panel se ha cerrado.
        _panelCerrado = true;
    }

    // Despertamos todos los hilos que están esperando en la variable
    // de condición para que puedan comprobar si deben finalizar.
    _cvPanel.notify_all();
}

