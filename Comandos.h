#ifndef COMANDOS_H
#define COMANDOS_H

#include <Arduino.h>

// Comandos pelo monitor serial (115200 baud, terminador "Nova linha"). Envie 'h' para a lista.
// 'ocioso' = true quando não há dosagem em andamento (tara, calibração e teste do motor só funcionam assim).
void comandosAtualizar(bool ocioso);

#endif
