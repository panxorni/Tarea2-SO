#include "control_atomico_rw.h" //Declaracion de la clase

#include <thread> //Para std::this_thread::yield

ControlAtomicoRW::ControlAtomicoRW() //Constructor
    : estado(0), contadores(MAX_HEBRAS + 1) { //Palabra en cero y una ranura extra por seguridad
} //Sin mas que inicializar

ControlAtomicoRW::ContadoresHebra& ControlAtomicoRW::ranura_actual() { //Busca la ranura propia de la hebra
    if (id_hebra < 0 || id_hebra >= MAX_HEBRAS) { //Si el identificador no es valido
        return contadores[MAX_HEBRAS]; //Usa la ranura extra
    } //Fin del caso invalido
    return contadores[id_hebra]; //Cada hebra toca solo su ranura
}

void ControlAtomicoRW::entrar_lectura() { //Admision de una lectora
    ContadoresHebra& mios = ranura_actual(); //Contadores de esta hebra
    std::uint64_t esperado = estado.load(); //Primera lectura del estado
    while (true) { //Espera activa
        if (esperado & BIT_ESCRITORA_ACTIVA) { //Si hay una escritora activa
            mios.recurso_ocupado++; //Causa con mayor precedencia (R10)
            std::this_thread::yield(); //Cede la CPU a otra hebra
            esperado = estado.load(); //Vuelve a leer el estado
            continue; //Reintenta
        } //Fin del caso escritora activa
        if ((esperado >> DESPLAZ_ESPERANDO) > 0) { //Si hay escritoras esperando
            mios.esc_esperando++; //Aqui actua la prioridad de escritores
            std::this_thread::yield(); //Cede la CPU
            esperado = estado.load(); //Vuelve a leer el estado
            continue; //Reintenta
        } //Fin del caso escritoras esperando
        if (estado.compare_exchange_weak(esperado, esperado + 1)) { //Decide la admision: suma una lectora si nada cambio
            return; //CAS exitoso, la lectora ya esta adentro
        } //Fin del CAS exitoso
        mios.cas_fallido++; //El CAS fallo (otra hebra cambio la palabra o fallo espurio)
    } //Fin del ciclo; esperado ya se actualizo con el valor actual
}

void ControlAtomicoRW::salir_lectura() { //Salida de una lectora
    estado.fetch_sub(1); //Resta una lectora activa
}

void ControlAtomicoRW::entrar_escritura() { //Admision de una escritora
    ContadoresHebra& mios = ranura_actual(); //Contadores de esta hebra
    estado.fetch_add(INC_ESCRITORA_ESPERANDO); //Se registra como esperando, desde ahora no entran lectoras nuevas
    std::uint64_t esperado = estado.load(); //Primera lectura del estado
    while (true) { //Espera activa
        if ((esperado & MASCARA_LECTORAS) != 0 || (esperado & BIT_ESCRITORA_ACTIVA) != 0) { //Si hay lectoras o escritora activas
            mios.recurso_ocupado++; //El recurso esta ocupado
            std::this_thread::yield(); //Cede la CPU
            esperado = estado.load(); //Vuelve a leer el estado
            continue; //Reintenta
        } //Fin del caso ocupado
        std::uint64_t nuevo = (esperado - INC_ESCRITORA_ESPERANDO) | BIT_ESCRITORA_ACTIVA; //Se descuenta de esperando y se marca activa
        if (estado.compare_exchange_weak(esperado, nuevo)) { //Decide la admision con un solo CAS
            return; //CAS exitoso, la escritora ya esta adentro
        } //Fin del CAS exitoso
        mios.cas_fallido++; //El CAS fallo, se reintenta
    } //Fin del ciclo
}

void ControlAtomicoRW::salir_escritura() { //Salida de la escritora
    estado.fetch_sub(BIT_ESCRITORA_ACTIVA); //Apaga el bit de escritora activa (estaba en 1)
}

FallosAdmision ControlAtomicoRW::obtener_contadores_fallos() const { //Suma de todos los contadores
    FallosAdmision total; //Resultado, parte en cero
    for (const ContadoresHebra& c : contadores) { //Recorre cada ranura
        total.recurso_ocupado += c.recurso_ocupado; //Acumula recurso ocupado
        total.escritoras_esperando += c.esc_esperando; //Acumula escritoras esperando
        total.cas_fallido += c.cas_fallido; //Acumula CAS fallidos
    } //Fin del recorrido
    return total; //Devuelve la suma
}