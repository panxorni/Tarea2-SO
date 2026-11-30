#ifndef MONITOR_RW_H
#define MONITOR_RW_H

#include <condition_variable>
#include <mutex>
#include <vector>

#include "control_rw.h"

class MonitorRW : public ControlRW {
public:
    explicit MonitorRW(Politica p, bool activar_traza = true);

    void entrar_lectura() override;
    void salir_lectura() override;
    void entrar_escritura() override;
    void salir_escritura() override;

    std::vector<AnotacionTraza> obtener_traza(); // ver R6

private:
    static const int MAX_HEBRAS = 1000; // R1: L + E <= 1000

    Politica politica;
    bool registrar_traza;
    std::mutex m;                      // mutex del monitor
    std::vector<AnotacionTraza> traza; // ver R6

    // Estado comun de admision (protegido por m)
    int lectoras_activas = 0;
    bool escritora_activa = false;

    // Estado para politicas Lectores y Escritores (Integrante 2)
    int lectoras_esperando = 0;
    int escritoras_esperando = 0;
    std::condition_variable cv_lectores;
    std::condition_variable cv_escritores;

    // Estado para politica FIFO (Integrante 3)
    long proximo_turno_fifo = 0;
    long turno_actual_fifo = 0;
    long turno_activo_fifo[MAX_HEBRAS];
    std::condition_variable cv_fifo;

    // Agrega una anotacion a la traza (debe llamarse con m adquirido)
    void anotar(Tipo tipo, Accion accion, long turno);

    // Metodos privados de la politica FIFO (implementados en src/monitor_fifo.cpp)
    void entrar_lectura_fifo(std::unique_lock<std::mutex>& lock);
    void salir_lectura_fifo();
    void entrar_escritura_fifo(std::unique_lock<std::mutex>& lock);
    void salir_escritura_fifo();
};

#endif