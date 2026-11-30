#include "verificador.h"

#include <iostream>

static const char* texto_tipo(Tipo tipo) {
    if (tipo == Tipo::Lectora) {
        return "Lectora";
    }
    return "Escritora";
}

static const char* texto_accion(Accion accion) {
    if (accion == Accion::Pide) {
        return "Pide";
    }
    if (accion == Accion::Entra) {
        return "Entra";
    }
    return "Sale";
}

static ResultadoVerificacion reportar_error(long numero_anotacion,
                                            const std::string& regla,
                                            long evidencia) {
    ResultadoVerificacion r;
    r.politica_ok = false;
    r.evidencia = evidencia;
    r.numero_error = numero_anotacion;
    r.regla_error = regla;
    return r;
}

ResultadoVerificacion verificar_traza(
    const std::vector<AnotacionTraza>& traza,
    Politica politica) {

    long lectoras_activas = 0;
    long escritoras_activas = 0;
    long lectoras_pendientes = 0;
    long escritoras_pendientes = 0;

    long num_entra = 0;      // k-esimo Entra (contando desde 0) para FIFO
    long num_pide_fifo = 0;  // turnos consecutivos desde 0 en Pide para FIFO
    long evidencia = 0;

    for (std::size_t i = 0; i < traza.size(); i++) {
        const AnotacionTraza& a = traza[i];
        long numero = static_cast<long>(i);

        if (a.accion == Accion::Pide) {
            // En FIFO los turnos asignados al pedir deben ser consecutivos desde 0
            if (politica == Politica::Fifo) {
                if (a.turno != num_pide_fifo) {
                    return reportar_error(
                        numero,
                        "FIFO: turno asignado al pedir no es consecutivo desde 0",
                        evidencia);
                }
                num_pide_fifo++;
            }

            if (a.tipo == Tipo::Lectora) {
                // Regla de Lectores (R6): si una lectora pide sin escritora activa,
                // la anotacion inmediatamente siguiente debe ser su Entra.
                if (politica == Politica::Lectores && escritoras_activas == 0) {
                    if (i + 1 >= traza.size()) {
                        return reportar_error(
                            numero,
                            "Lectores: lectora pidio sin escritora activa y no hay anotacion siguiente",
                            evidencia);
                    }
                    const AnotacionTraza& sig = traza[i + 1];
                    if (sig.accion != Accion::Entra ||
                        sig.tipo != Tipo::Lectora ||
                        sig.hebra != a.hebra) {
                        return reportar_error(
                            numero + 1,
                            "Lectores: tras Pide de lectora sin escritora activa, la anotacion siguiente no es su Entra",
                            evidencia);
                    }
                }

                // Evidencia de Escritores (R6): lectoras que pidieron con escritoras pendientes
                if (politica == Politica::Escritores && escritoras_pendientes > 0) {
                    evidencia++;
                }

                lectoras_pendientes++;
            } else {
                escritoras_pendientes++;
            }
        } else if (a.accion == Accion::Entra) {
            if (a.tipo == Tipo::Lectora) {
                if (lectoras_pendientes <= 0) {
                    return reportar_error(
                        numero,
                        "Traza invalida: lectora entra sin solicitud pendiente",
                        evidencia);
                }
                lectoras_pendientes--;

                // Regla comun (Todas): una lectora entra sin escritora activa
                if (escritoras_activas != 0) {
                    return reportar_error(
                        numero,
                        "Todas: lectora entra con escritora activa",
                        evidencia);
                }

                // Regla de Escritores: una lectora entra sin escritoras pendientes
                if (politica == Politica::Escritores && escritoras_pendientes > 0) {
                    return reportar_error(
                        numero,
                        "Escritores: lectora entra con escritoras pendientes",
                        evidencia);
                }

                // Regla de FIFO: el k-esimo Entra corresponde al turno k
                if (politica == Politica::Fifo && a.turno != num_entra) {
                    return reportar_error(
                        numero,
                        "FIFO: el k-esimo Entra no corresponde al turno k",
                        evidencia);
                }

                // Evidencia de Lectores: lectoras que entraron con escritoras pendientes
                if (politica == Politica::Lectores && escritoras_pendientes > 0) {
                    evidencia++;
                }

                // Evidencia de FIFO: lectoras que entraron mientras otra lectora estaba activa
                if (politica == Politica::Fifo && lectoras_activas > 0) {
                    evidencia++;
                }

                lectoras_activas++;
                num_entra++;
            } else {
                if (escritoras_pendientes <= 0) {
                    return reportar_error(
                        numero,
                        "Traza invalida: escritora entra sin solicitud pendiente",
                        evidencia);
                }
                escritoras_pendientes--;

                // Regla comun (Todas): una escritora entra sin lectoras ni escritora activas
                if (lectoras_activas != 0 || escritoras_activas != 0) {
                    return reportar_error(
                        numero,
                        "Todas: escritora entra con lectoras o escritora activas",
                        evidencia);
                }

                // Regla de Lectores: una escritora entra sin lectoras pendientes
                if (politica == Politica::Lectores && lectoras_pendientes > 0) {
                    return reportar_error(
                        numero,
                        "Lectores: escritora entra con lectoras pendientes",
                        evidencia);
                }

                // Regla de FIFO: el k-esimo Entra corresponde al turno k
                if (politica == Politica::Fifo && a.turno != num_entra) {
                    return reportar_error(
                        numero,
                        "FIFO: el k-esimo Entra no corresponde al turno k",
                        evidencia);
                }

                escritoras_activas++;
                num_entra++;
            }
        } else if (a.accion == Accion::Sale) {
            if (a.tipo == Tipo::Lectora) {
                if (lectoras_activas <= 0) {
                    return reportar_error(
                        numero,
                        "Traza invalida: lectora sale sin estar activa",
                        evidencia);
                }
                lectoras_activas--;
            } else {
                if (escritoras_activas <= 0) {
                    return reportar_error(
                        numero,
                        "Traza invalida: escritora sale sin estar activa",
                        evidencia);
                }
                escritoras_activas--;
            }
        }
    }

    if (lectoras_activas != 0 || escritoras_activas != 0 ||
        lectoras_pendientes != 0 || escritoras_pendientes != 0) {
        return reportar_error(
            static_cast<long>(traza.size()),
            "Traza incompleta: quedaron hebras activas o pendientes al terminar",
            evidencia);
    }

    ResultadoVerificacion ok;
    ok.politica_ok = true;
    ok.evidencia = evidencia;
    ok.numero_error = -1;
    return ok;
}

void imprimir_fragmento_traza(
    const std::vector<AnotacionTraza>& traza,
    Politica politica,
    int contexto_antes,
    int contexto_despues) {

    if (traza.empty()) {
        std::cout << "(traza vacia)\n";
        return;
    }

    long lec_act = 0;
    long esc_act = 0;
    long lec_pend = 0;
    long esc_pend = 0;

    std::vector<long> hist_lec_act(traza.size(), 0);
    std::vector<long> hist_esc_act(traza.size(), 0);
    std::vector<long> hist_lec_pend(traza.size(), 0);
    std::vector<long> hist_esc_pend(traza.size(), 0);

    bool encontrado = false;
    std::size_t idx_evidencia = 0;

    for (std::size_t i = 0; i < traza.size(); i++) {
        const AnotacionTraza& a = traza[i];

        if (!encontrado) {
            if (politica == Politica::Lectores &&
                a.tipo == Tipo::Lectora && a.accion == Accion::Entra &&
                esc_pend > 0) {
                encontrado = true;
                idx_evidencia = i;
            } else if (politica == Politica::Escritores &&
                       a.tipo == Tipo::Lectora && a.accion == Accion::Pide &&
                       esc_pend > 0) {
                encontrado = true;
                idx_evidencia = i;
            } else if (politica == Politica::Fifo &&
                       a.tipo == Tipo::Lectora && a.accion == Accion::Entra &&
                       lec_act > 0) {
                encontrado = true;
                idx_evidencia = i;
            }
        }

        if (a.accion == Accion::Pide) {
            if (a.tipo == Tipo::Lectora) lec_pend++;
            else esc_pend++;
        } else if (a.accion == Accion::Entra) {
            if (a.tipo == Tipo::Lectora) {
                lec_pend--;
                lec_act++;
            } else {
                esc_pend--;
                esc_act++;
            }
        } else if (a.accion == Accion::Sale) {
            if (a.tipo == Tipo::Lectora) lec_act--;
            else esc_act--;
        }

        hist_lec_act[i] = lec_act;
        hist_esc_act[i] = esc_act;
        hist_lec_pend[i] = lec_pend;
        hist_esc_pend[i] = esc_pend;
    }

    if (!encontrado) {
        std::cout << "(sin evento de evidencia en esta ejecucion)\n";
        return;
    }

    std::size_t inicio = 0;
    if (contexto_antes > 0 && idx_evidencia > static_cast<std::size_t>(contexto_antes)) {
        inicio = idx_evidencia - static_cast<std::size_t>(contexto_antes);
    }

    std::size_t fin = traza.size() - 1;
    if (contexto_despues >= 0 &&
        idx_evidencia + static_cast<std::size_t>(contexto_despues) < fin) {
        fin = idx_evidencia + static_cast<std::size_t>(contexto_despues);
    }

    for (std::size_t i = inicio; i <= fin; i++) {
        const AnotacionTraza& a = traza[i];
        std::cout << "[" << i << "] "
                  << "hebra=" << a.hebra
                  << " tipo=" << texto_tipo(a.tipo)
                  << " accion=" << texto_accion(a.accion)
                  << " turno=" << a.turno
                  << " | act(L=" << hist_lec_act[i] << ",E=" << hist_esc_act[i] << ")"
                  << " pend(L=" << hist_lec_pend[i] << ",E=" << hist_esc_pend[i] << ")";
        if (i == idx_evidencia) {
            std::cout << " <-- evidencia";
        }
        std::cout << "\n";
    }
}
