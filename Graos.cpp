#include "Graos.h"
#include "Armazenamento.h"

// >>> Valores iniciais: ajuste conforme os testes com cada grão <<<
static const PerfilGrao PERFIS[N_GRAOS] = {
  //  nome        rápido  lento  desacel.  queda  cor     texto
  { "MILHO",      60.0f,  15.0f, 0.85f,    1.5f,  0xFE40, 0x0000 },
  { "LENTILHA",   50.0f,  12.0f, 0.85f,    1.5f,  0xCBC5, 0x0000 },
  { "FEIJAO",     60.0f,  15.0f, 0.85f,    1.5f,  0x8185, 0xFFFF },
  { "ERVILHA",    50.0f,  12.0f, 0.85f,    1.5f,  0x5548, 0x0000 },
};

static float quedas[N_GRAOS];

void graosIniciar() {
  for (uint8_t i = 0; i < N_GRAOS; i++) {
    quedas[i] = armazenamentoLerQueda(i, PERFIS[i].quedaInicial);
  }
}

const PerfilGrao& graoPerfil(uint8_t grao) {
  return PERFIS[grao < N_GRAOS ? grao : 0];
}

float graoQueda(uint8_t grao) {
  return quedas[grao < N_GRAOS ? grao : 0];
}

void graoSalvarQueda(uint8_t grao, float queda) {
  if (grao >= N_GRAOS) return;
  quedas[grao] = queda;
  armazenamentoSalvarQueda(grao, queda);
}

void graosRestaurarQuedas() {
  armazenamentoLimparQuedas();
  for (uint8_t i = 0; i < N_GRAOS; i++) quedas[i] = PERFIS[i].quedaInicial;
}
