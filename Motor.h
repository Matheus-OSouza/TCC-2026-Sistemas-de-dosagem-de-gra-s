#ifndef MOTOR_H
#define MOTOR_H

#include <Arduino.h>

// Os pulsos de STEP saem de um timer de hardware (interrupção): o motor mantém
// a velocidade certa mesmo enquanto o loop() redesenha a tela.

void  motorIniciar();                              // chamar uma vez no setup()
void  motorConfigurar(float rpm, int microstep);   // velocidade da rosca e microstepping (1, 2, 4, 8 ou 16)
void  motorZerarVoltas();                          // zera o contador de voltas
void  motorLigar(float voltasLimite);              // gira; para sozinho após N voltas (valor <= 0 = sem limite)
void  motorParar();
bool  motorGirando();                              // false ao chegar no limite de voltas ou ser parado
float motorVoltasDadas();                          // voltas completas desde o último motorZerarVoltas()

#endif
