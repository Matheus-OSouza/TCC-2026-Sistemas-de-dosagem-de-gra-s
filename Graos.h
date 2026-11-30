#ifndef GRAOS_H
#define GRAOS_H

#include <Arduino.h>

#define N_GRAOS 4

// Perfil de cada grão: parâmetros do motor e aparência na tela.
struct PerfilGrao {
  const char* nome;
  float rpmRapido;      // velocidade da rosca na fase rápida
  float rpmLento;       // velocidade da rosca na fase de precisão
  float desaceleracao;  // fração do alvo em que a fase de precisão começa (0.85 = 85%)
  float quedaInicial;   // queda do material (g) usada até o sistema aprender a real
  uint16_t cor;         // cor do botão (RGB565)
  uint16_t corTexto;
};

void graosIniciar();                          // carrega as quedas aprendidas da flash
const PerfilGrao& graoPerfil(uint8_t grao);
float graoQueda(uint8_t grao);                // queda aprendida (ou a inicial)
void  graoSalvarQueda(uint8_t grao, float queda);
void  graosRestaurarQuedas();                 // volta todas para o valor inicial

#endif
