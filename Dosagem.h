#ifndef DOSAGEM_H
#define DOSAGEM_H

#include <Arduino.h>

enum FaseDosagem {
  FASE_PARADA,
  FASE_RAPIDA,
  FASE_PRECISAO,
  FASE_ESTABILIZANDO,
  FASE_COMPLEMENTO,
  FASE_CONCLUIDA
};

enum MotivoFim {
  FIM_OK,               // dentro da tolerância
  FIM_FORA_TOLERANCIA,  // terminou, mas fora de +/- TOLERANCIA_G
  FIM_INTERROMPIDA,     // usuário tocou em INTERROMPER
  FIM_SOBRECARGA        // peso acima do limite da célula
};

struct ResultadoDosagem {
  MotivoFim motivo;
  float     alvo;
  float     obtido;
  float     erro;
  uint8_t   complementos;
  float     quedaUsada;
  float     quedaNova;
  uint32_t  duracaoMs;
};

void  dosagemIniciar(float alvoG, uint8_t grao);  // tara a balança e liga o motor
void  dosagemAtualizar();                         // chamar a cada loop() enquanto dosa
void  dosagemInterromper();

bool  dosagemConcluida();
FaseDosagem dosagemFase();
float dosagemPesoAtual();
float dosagemAlvo();
const char* dosagemTextoFase();                   // texto da fase para a tela
const ResultadoDosagem& dosagemResultado();

#endif
