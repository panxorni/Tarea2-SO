#include "monitor_rw.h"

void MonitorRW::entrar_lectura_fifo(std::unique_lock<std::mutex>& lock) {
    // Recibe turno consecutivo desde 0 al registrarse en el monitor
    long mi_turno = proximo_turno_fifo;
    proximo_turno_fifo++;

    //registra Pide apenas adquiere el mutex, antes de esperar
    anotar(Tipo::Lectora, Accion::Pide, mi_turno);

    //ciclo while alrededor de wait(lock) sin espera activa
    while (escritora_activa || mi_turno != turno_actual_fifo) {
        cv_fifo.wait(lock);
    }

    // Entra a leer y avanza el turno para habilitar a la siguiente solicitud
    lectoras_activas++;
    turno_actual_fifo++;

    if (id_hebra >= 0 && id_hebra < MAX_HEBRAS) {
        turno_activo_fifo[id_hebra] = mi_turno;
    }

    // R6: registra Entra justo antes de retornar
    anotar(Tipo::Lectora, Accion::Entra, mi_turno);

    // Si el siguiente turno es otra lectora esperando, puede entrar en paralelo
    if (turno_actual_fifo < proximo_turno_fifo) {
        cv_fifo.notify_all();
    }
}

void MonitorRW::salir_lectura_fifo() {
    lectoras_activas--;

    long turno_salida = -1;
    if (id_hebra >= 0 && id_hebra < MAX_HEBRAS) {
        turno_salida = turno_activo_fifo[id_hebra];
        turno_activo_fifo[id_hebra] = -1;
    }

    // R6: registra Sale bajo el mutex del monitor
    anotar(Tipo::Lectora, Accion::Sale, turno_salida);

    // Al salir la ultima lectora activa, una escritora en turno puede ingresar
    if (lectoras_activas == 0 && turno_actual_fifo < proximo_turno_fifo) {
        cv_fifo.notify_all();
    }
}

void MonitorRW::entrar_escritura_fifo(std::unique_lock<std::mutex>& lock) {
    // Recibe turno consecutivo desde 0 al registrarse en el monitor
    long mi_turno = proximo_turno_fifo;
    proximo_turno_fifo++;

    // R6: registra Pide apenas adquiere el mutex, antes de esperar
    anotar(Tipo::Escritora, Accion::Pide, mi_turno);

    // Espera a que terminen todas las lectoras previas y llegue su turno.
    // Mientras turno_actual_fifo este en mi_turno, ninguna lectora posterior entra.
    while (escritora_activa || lectoras_activas > 0 || mi_turno != turno_actual_fifo) {
        cv_fifo.wait(lock);
    }

    // Acceso exclusivo: avanza turno_actual_fifo, pero escritora_activa=true
    // mantiene bloqueado al turno siguiente hasta que esta escritora salga.
    escritora_activa = true;
    turno_actual_fifo++;

    if (id_hebra >= 0 && id_hebra < MAX_HEBRAS) {
        turno_activo_fifo[id_hebra] = mi_turno;
    }

    //registra Entra justo antes de retornar
    anotar(Tipo::Escritora, Accion::Entra, mi_turno);
}

void MonitorRW::salir_escritura_fifo() {
    escritora_activa = false;

    long turno_salida = -1;
    if (id_hebra >= 0 && id_hebra < MAX_HEBRAS) {
        turno_salida = turno_activo_fifo[id_hebra];
        turno_activo_fifo[id_hebra] = -1;
    }

    //registra Sale bajo el mutex del monitor
    anotar(Tipo::Escritora, Accion::Sale, turno_salida);

    // Libera el recurso y despierta al siguiente turno en espera
    if (turno_actual_fifo < proximo_turno_fifo) {
        cv_fifo.notify_all();
    }
}