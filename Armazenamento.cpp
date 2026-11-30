#include "Armazenamento.h"
#include "Graos.h"
#include <Preferences.h>

static Preferences prefs;

static void chaveQueda(uint8_t grao, char* buf, size_t n) {
  snprintf(buf, n, "queda%u", (unsigned)grao);
}

void armazenamentoIniciar() {
  prefs.begin("dispenser", false);
}

float armazenamentoLerFator(float padrao, bool* existe) {
  bool tem = prefs.isKey("fator");
  if (existe) *existe = tem;
  return tem ? prefs.getFloat("fator", padrao) : padrao;
}

void armazenamentoSalvarFator(float fator) {
  prefs.putFloat("fator", fator);
}

float armazenamentoLerQueda(uint8_t grao, float padrao) {
  char chave[12];
  chaveQueda(grao, chave, sizeof(chave));
  return prefs.isKey(chave) ? prefs.getFloat(chave, padrao) : padrao;
}

void armazenamentoSalvarQueda(uint8_t grao, float queda) {
  char chave[12];
  chaveQueda(grao, chave, sizeof(chave));
  prefs.putFloat(chave, queda);
}

void armazenamentoLimparQuedas() {
  char chave[12];
  for (uint8_t i = 0; i < N_GRAOS; i++) {
    chaveQueda(i, chave, sizeof(chave));
    prefs.remove(chave);
  }
}

bool armazenamentoLerClique(bool padrao) {
  return prefs.isKey("clique") ? prefs.getBool("clique", padrao) : padrao;
}

void armazenamentoSalvarClique(bool ativo) {
  prefs.putBool("clique", ativo);
}
