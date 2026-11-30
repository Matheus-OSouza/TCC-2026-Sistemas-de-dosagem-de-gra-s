#ifndef ARMAZENAMENTO_H
#define ARMAZENAMENTO_H

#include <Arduino.h>

// Memória flash (NVS): o que é salvo aqui sobrevive a desligar o ESP32.

void  armazenamentoIniciar();

float armazenamentoLerFator(float padrao, bool* existe);   // fator de calibração da balança
void  armazenamentoSalvarFator(float fator);

float armazenamentoLerQueda(uint8_t grao, float padrao);   // queda aprendida de cada grão
void  armazenamentoSalvarQueda(uint8_t grao, float queda);
void  armazenamentoLimparQuedas();

bool  armazenamentoLerClique(bool padrao);                 // som de clique da tela
void  armazenamentoSalvarClique(bool ativo);

#endif
