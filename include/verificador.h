#ifndef VERIFICADOR_H
#define VERIFICADOR_H

#include <string>
#include <vector>

#include "control_rw.h"

struct ResultadoVerificacion {
    bool politica_ok = true;
    long evidencia = 0;
    long numero_error = -1;
    std::string regla_error;
};

// Recorre la traza despues de los join()
ResultadoVerificacion verificar_traza(
    const std::vector<AnotacionTraza>& traza,
    Politica politica);

// Imprime un fragmento breve de traza donde se observe la evidencia de la politica
void imprimir_fragmento_traza(
    const std::vector<AnotacionTraza>& traza,
    Politica politica,
    int contexto_antes = 4,
    int contexto_despues = 6);

#endif