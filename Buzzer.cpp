#include "Buzzer.h"
#include "Pinos.h"
#include "Config.h"

// Padrões: durações em ms alternando LIGADO, DESLIGADO, LIGADO...; o 0 encerra.
static const uint16_t P_CLIQUE[]  = { BUZZER_CLIQUE_MS, 0 };
static const uint16_t P_CURTO[]   = { 100, 0 };
static const uint16_t P_SUCESSO[] = { 120, 100, 120, 0 };
static const uint16_t P_ATENCAO[] = { 200, 120, 200, 120, 200, 0 };
static const uint16_t P_ERRO[]    = { 600, 150, 600, 0 };

#define BUZZER_DESLIGADO ((BUZZER_NIVEL_LIGADO) == HIGH ? LOW : HIGH)

static const uint16_t* padraoAtual = nullptr;
static uint8_t passo = 0;
static unsigned long inicioPasso = 0;
static bool cliqueAtivo = true;

static void aplicarPasso() {
  digitalWrite(BUZZER_PIN, (passo % 2 == 0) ? BUZZER_NIVEL_LIGADO : BUZZER_DESLIGADO);
  inicioPasso = millis();
}

static void tocar(const uint16_t* padrao) {
  padraoAtual = padrao;
  passo = 0;
  aplicarPasso();
}

void buzzerIniciar() {
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, BUZZER_DESLIGADO);
}

void buzzerAtualizar() {
  if (!padraoAtual) return;
  if (millis() - inicioPasso < padraoAtual[passo]) return;

  passo++;
  if (padraoAtual[passo] == 0) {
    digitalWrite(BUZZER_PIN, BUZZER_DESLIGADO);
    padraoAtual = nullptr;
    return;
  }
  aplicarPasso();
}

void buzzerClique()   { if (cliqueAtivo) tocar(P_CLIQUE); }
void buzzerCurto()    { tocar(P_CURTO); }
void buzzerSucesso()  { tocar(P_SUCESSO); }
void buzzerAtencao()  { tocar(P_ATENCAO); }
void buzzerErro()     { tocar(P_ERRO); }

void buzzerDefinirClique(bool ativo) { cliqueAtivo = ativo; }
bool buzzerCliqueAtivo()             { return cliqueAtivo; }
