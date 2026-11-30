#ifndef TELA_DISPENSER_H
#define TELA_DISPENSER_H

#include <Arduino.h>
#include "Dosagem.h"   // MotivoFim

enum EstadoApp { ESTADO_GRAOS, ESTADO_ENTRADA, ESTADO_DOSANDO, ESTADO_RESULTADO };

void telaIniciar();
void telaDesenharAbertura();
void telaAtualizarStatusBar();   // nível, temperatura e umidade (painel direito, todas as telas)

// ---------- Tela 0: escolha do grão ----------
void telaDesenharGraos(bool cliqueAtivo, bool balancaCalibrada);
void telaAtualizarBotaoClique(bool cliqueAtivo);
// Retorno: 0 = nada, 1 = grão escolhido (índice em 'grao'), 2 = alternar o clique
int  telaLerToqueGraos(int &grao);

// ---------- Tela 1: quantidade em gramas ----------
void telaDesenharEntrada(int grao);
// Retorno: 0 = nada, 1 = dígito, 2 = limpar tudo, 3 = apagar um, 4 = enviar, 5 = trocar grão
int  telaLerToqueEntrada(int &valor);
void telaMostrarAvisoEntrada(const char* msg, bool erro);

// ---------- Tela 2: dosagem em andamento ----------
void telaDesenharDosagem(float pesoAlvo, int grao);
void telaAtualizarPesoDosagem(float pesoAtual, float pesoAlvo, const char* fase);
bool telaBotaoInterromperPressionado();

// ---------- Tela 3: resultado ----------
void telaDesenharResultado(MotivoFim motivo, float obtido, float solicitado, int complementos, int grao);
bool telaBotaoNovaDosagemPressionado();

#endif
