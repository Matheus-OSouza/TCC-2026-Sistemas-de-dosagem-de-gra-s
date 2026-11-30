#ifndef SENSORES_H
#define SENSORES_H

#include <Arduino.h>

void sensoresIniciar();
void sensoresAtualizar();   // chamar a cada loop() - não bloqueante

// DHT11
float getTemperatura();
float getUmidade();

// HC-SR04
float getNivelOcupadoCM();  // altura de grão no reservatório, em cm
bool  getNivelAlto();       // true = nível >= RESERVOIR_NIVEL_LIMIAR_CM

// Balança (HX711 + célula de carga)
float sensoresPeso();                       // gramas desde a última tara de dosagem
float sensoresPesoTotal();                  // gramas sobre a célula (zero = tara de boot)
void  sensoresTararDosagem();               // zera o peso líquido (feito ao iniciar cada dosagem)
void  sensoresTararZero();                  // define o zero absoluto (balança vazia); bloqueia até ~2 s
bool  sensoresCalibrada();                  // true se o fator vem de uma calibração salva
float sensoresFator();
bool  sensoresCalibrarComPeso(float gramas);// calibra com um peso conhecido sobre a balança
bool  sensoresDefinirFator(float novoFator); // define o fator direto e salva na memoria (comando f)
float sensoresRawMedio();                   // leitura bruta filtrada (para diagnóstico)

#endif
