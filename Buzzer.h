#ifndef BUZZER_H
#define BUZZER_H

#include <Arduino.h>

// Buzzer ativo, sem bloquear o loop: chame buzzerAtualizar() a cada loop().

void buzzerIniciar();
void buzzerAtualizar();

void buzzerClique();     // toque na tela (só soa se o clique estiver ativado)
void buzzerCurto();      // dosagem interrompida
void buzzerSucesso();    // dosagem concluída dentro da tolerância
void buzzerAtencao();    // concluída fora da tolerância / valor inválido
void buzzerErro();       // sobrecarga

void buzzerDefinirClique(bool ativo);
bool buzzerCliqueAtivo();

#endif
