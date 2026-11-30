#ifndef PINOS_H
#define PINOS_H

// Display (CS 15, RST 4, D/C 2, MOSI 23, SCK 18, MISO 19) e touch (TCS 5) ficam
// fixos no User_Setup.h da biblioteca TFT_eSPI. PEN e ENABLE nao sao utilizados.
// Sem botao fisico de emergencia: a parada e pelo botao INTERROMPER da tela.

// DHT11 (modulo: temperatura e umidade)
#define DHT_PIN         14

// HC-SR04 (nivel do reservatorio)
#define TRIG_PIN        27
#define ECHO_PIN        34   // ATENCAO: divisor de tensao 5V -> 3.3V nesta linha

// Motor de passo NEMA 17 + driver A4988
#define STEP_PIN        25   // precisa ser GPIO < 32 (o codigo usa registrador direto)
#define DIR_PIN         26
#define MS1_PIN         21
#define MS2_PIN         22
#define MS3_PIN         16   // NAO usar o GPIO18 (SCK do display)

// Celula de carga + HX711
#define HX711_DOUT_PIN  32   // DT
#define HX711_SCK_PIN   33

// Buzzer (modulo low level trigger, alimentado em 3.3V)
#define BUZZER_PIN      13

#endif
