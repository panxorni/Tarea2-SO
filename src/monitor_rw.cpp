#include "monitor_rw.h"

#include <algorithm>

// Guarda la politica y si se debe registrar la traza.
// Si activar_traza es false, el vector traza nunca se toca (E2 con notraza).
MonitorRW::MonitorRW(Politica p, bool activar_traza)
    : politica(p), registrar_traza(activar_traza) {
    std::fill(turno_activo_fifo, turno_activo_fifo + MAX_HEBRAS, -1L);
}

// Agrega una anotacion a la traza. Se llama siempre con el mutex m tomado.
void MonitorRW::anotar(Tipo tipo, Accion accion, long turno) {
    if (!registrar_traza) {
        return;
    }
    traza.push_back(AnotacionTraza{id_hebra, tipo, accion, turno});
}

// Devuelve una copia de la traza bajo exclusion mutua.
std::vector<AnotacionTraza> MonitorRW::obtener_traza() {
    std::unique_lock<std::mutex> lock(m);
    return traza;
}


void MonitorRW::entrar_lectura() {
    std::unique_lock<std::mutex> lock(m);

    if (politica == Politica::Fifo) {
        entrar_lectura_fifo(lock);
        return;
    }

    // Pide se registra apenas se toma el mutex, antes de esperar.
    anotar(Tipo::Lectora, Accion::Pide, -1);

    if (politica == Politica::Lectores) {
        // la lectora entra siempre que no haya escritora activa,
        // aunque haya escritoras esperando.
        lectoras_esperando++;
        while (escritora_activa) {
            cv_lectores.wait(lock);
        }
        lectoras_esperando--;
    } else {
        // la lectora no entra si hay escritora activa o esperando.
        while (escritora_activa || escritoras_esperando > 0) {
            cv_lectores.wait(lock);
        }
    }

    lectoras_activas++;
    // Entra justo antes de retornar (con el mutex aun tomado).
    anotar(Tipo::Lectora, Accion::Entra, -1);
}

void MonitorRW::salir_lectura() {
    std::unique_lock<std::mutex> lock(m);

    if (politica == Politica::Fifo) {
        salir_lectura_fifo();
        return;
    }

    lectoras_activas--;
    anotar(Tipo::Lectora, Accion::Sale, -1);

    // Al salir la ultima lectora, una escritora pendiente puede entrar.
    if (lectoras_activas == 0 && escritoras_esperando > 0) {
        cv_escritores.notify_one();
    }
}

void MonitorRW::entrar_escritura() {
    std::unique_lock<std::mutex> lock(m);

    if (politica == Politica::Fifo) {
        entrar_escritura_fifo(lock);
        return;
    }

    anotar(Tipo::Escritora, Accion::Pide, -1);

    // Desde este instante la escritora cuenta como "esperando"
    // (en prioridad de escritores esto bloquea a las lectoras nuevas).
    escritoras_esperando++;

    if (politica == Politica::Lectores) {
        // la escritora solo entra sin lectoras activas ni pendientes.
        while (escritora_activa || lectoras_activas > 0 || lectoras_esperando > 0) {
            cv_escritores.wait(lock);
        }
    } else {
        // la escritora solo espera a que terminen las lectoras activas.
        while (escritora_activa || lectoras_activas > 0) {
            cv_escritores.wait(lock);
        }
    }

    escritoras_esperando--;
    escritora_activa = true;
    anotar(Tipo::Escritora, Accion::Entra, -1);
}

void MonitorRW::salir_escritura() {
    std::unique_lock<std::mutex> lock(m);

    if (politica == Politica::Fifo) {
        salir_escritura_fifo();
        return;
    }

    escritora_activa = false;
    anotar(Tipo::Escritora, Accion::Sale, -1);

    if (politica == Politica::Lectores) {
        // si hay lectoras pendientes, tienen prioridad sobre las escritoras.
        if (lectoras_esperando > 0) {
            cv_lectores.notify_all();
        } else if (escritoras_esperando > 0) {
            cv_escritores.notify_one();
        }
    } else {
        // si hay escritoras pendientes, se atiende primero a una escritora.
        if (escritoras_esperando > 0) {
            cv_escritores.notify_one();
        } else {
            cv_lectores.notify_all();
        }
    }
}