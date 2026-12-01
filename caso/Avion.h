#pragma once

#include "Contexto.h"
#include "TorreControl.h"
#include "ServiciosTierra.h"

class Avion {
public:
    Avion(int id, const Contexto& ctx, TorreControl& torre, ServiciosTierra& servicios);
    void ejecutar();

private:
    int _id;
    const Contexto& _ctx;
    TorreControl& _torre;
    ServiciosTierra& _servicios;
    bool _interbloqueo;
};
