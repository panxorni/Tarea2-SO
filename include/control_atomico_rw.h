#ifndef CONTROL_ATOMICO_RW_H //Evita incluir esta cabecera dos veces
#define CONTROL_ATOMICO_RW_H //Define la marca de inclusion

#include <atomic> //Para std::atomic
#include <cstdint> //Para std::uint64_t
#include <vector> //Para guardar los contadores de cada hebra

#include "control_rw.h" //Interfaz ControlRW y estructura FallosAdmision

//Formato de la palabra de estado de 64 bits (bit 0 es el menos significativo):
//Bits 0 a 19: lectoras activas (20 bits, maximo 1048575)
//Bit 20: escritora activa (0 = no hay, 1 = hay una)
//Bits 21 a 40: escritoras esperando (20 bits, maximo 1048575)
//Bits 41 a 63: sin uso, siempre en cero
//Como L + E <= 1000 < 1048575, ningun campo puede desbordarse hacia el vecino
class ControlAtomicoRW : public ControlRW { //Hereda de la interfaz comun
public:
    ControlAtomicoRW(); //Constructor sin parametros, tal como lo usa rw.cpp

    void entrar_lectura() override; //Espera activa hasta poder leer
    void salir_lectura() override; //Libera una lectora
    void entrar_escritura() override; //Se registra y espera activa hasta poder escribir
    void salir_escritura() override; //Libera a la escritora

    FallosAdmision obtener_contadores_fallos() const; //Suma los contadores de todas las hebras (llamar despues de los join)

private:
    static_assert(std::atomic<std::uint64_t>::is_always_lock_free, //Exige que la palabra atomica no use candado interno
                  "std::atomic<uint64_t> debe ser lock-free en esta plataforma"); //Mensaje si la comprobacion falla

    static const int MAX_HEBRAS = 1000; //R1: L + E <= 1000

    static constexpr std::uint64_t BITS_LECTORAS = 20; //Cantidad de bits del campo de lectoras
    static constexpr std::uint64_t MASCARA_LECTORAS = (1ULL << BITS_LECTORAS) - 1; //Bits 0 a 19 en uno
    static constexpr std::uint64_t BIT_ESCRITORA_ACTIVA = 1ULL << 20; //Bit 20
    static constexpr std::uint64_t DESPLAZ_ESPERANDO = 21; //Posicion donde empieza el campo de escritoras esperando
    static constexpr std::uint64_t INC_ESCRITORA_ESPERANDO = 1ULL << DESPLAZ_ESPERANDO; //Sumar esto agrega una escritora esperando

    struct alignas(64) ContadoresHebra { //Una ranura por hebra, alineada para no compartir linea de cache
        long recurso_ocupado = 0; //Intentos fallidos porque el recurso estaba ocupado
        long esc_esperando = 0; //Intentos fallidos de lectora por escritoras esperando
        long cas_fallido = 0; //Intentos donde fallo el compare_exchange
    };

    std::atomic<std::uint64_t> estado; //Unica palabra de sincronizacion
    std::vector<ContadoresHebra> contadores; //Contadores locales indexados por id_hebra

    ContadoresHebra& ranura_actual(); //Devuelve la ranura de la hebra que llama
};

#endif //Fin de la proteccion contra inclusion doble