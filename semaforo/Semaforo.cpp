// Semaforo.cpp: funciona como un contador de permisos o huecos libres.
// Si un hilo quiere pasar, llama a acquire(): si hay hueco, resta 1 y pasa.
// Si no hay hueco, se queda esperando sin gastar CPU hasta que otro hilo 
// termina y llama a release(), que suma 1 y avisa a un hilo en espera.
// tryAcquireFor() espera como maximo un tiempo (plazo) a ver si queda sitio;
// si se acaba el tiempo y sigue sin haber hueco, devuelve false.

#include "Semaforo.h" // Incluimos la cabecera con la declaración de la clase

// Guardamos el número inicial de permisos que nos pasan al crear el semáforo
Semaforo::Semaforo(int valorInicial) : _valor(valorInicial) {}

// Pide un permiso para pasar; si no hay ninguno libre, espera hasta que lo haya
void Semaforo::acquire() {
    // Usamos unique_lock en vez de lock_guard porque _cv.wait() necesita
    // soltar el cerrojo mientras el hilo duerme y volver a cogerlo al despertar
    std::unique_lock<std::mutex> lock(_m);

    // Usamos 'while' y NO 'if' porque al despertar puede haberse colado otro
    // hilo antes o haber sido un despertar sin motivo; hay que volver a comprobar
    while (_valor == 0) {
        // Suelta el cerrojo y duerme sin gastar CPU hasta que alguien llame a release()
        _cv.wait(lock);
    }

    // Ya sabemos que hay hueco disponible, así que restamos 1 permiso
    _valor--;
    // Al salir de la función, unique_lock suelta el cerrojo automáticamente
}

// Devuelve un permiso y avisa a algún hilo que esté esperando hueco
void Semaforo::release() {
    // Aquí basta con lock_guard porque este método no se queda dormido
    std::lock_guard<std::mutex> lock(_m);

    // Sumamos 1 permiso (si nadie esperaba, queda disponible para el siguiente)
    _valor++;

    // Avisamos a uno de los hilos que estén esperando en _cv
    _cv.notify_one();
}

// Espera hasta 'plazo' a que haya un permiso disponible; si no lo consigue a tiempo,
// devuelve false sin restar nada
bool Semaforo::tryAcquireFor(std::chrono::milliseconds plazo) {
    std::unique_lock<std::mutex> lock(_m);

    // Guardamos en hayPermiso si consiguió permiso a tiempo (true o false)
    bool hayPermiso = _cv.wait_for(lock, plazo, [this]() {
        return _valor > 0; // Devuelve Booleano
    });

    // Si no hay permisos dentro del plazo
    if (!hayPermiso) {
        // Se acabó el tiempo y no llegó a haber hueco: devolvemos false sin tocar _valor
        return false;
    }

    // Si llegamos aquí es que consiguió permiso a tiempo: lo restamos y devolvemos true
    _valor--;
    return true;
}