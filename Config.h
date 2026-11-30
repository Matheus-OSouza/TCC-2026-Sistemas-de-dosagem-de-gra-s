#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ============================================================
// TOUCH
// ============================================================
static uint16_t calData[5] = { 152, 3722, 228, 3602, 5 };
#define DEBOUNCE_TOQUE_MS 250

// ============================================================
// BALANÇA (HX711 + célula de 1 kg)
// ============================================================
// Fator calibrado (contagens do HX711 por grama). O sinal negativo e normal:
// ele depende de como os fios da celula estao ligados.
// Se um fator ja foi salvo na memoria flash (comando 'c<peso>' ou 'f<fator>'),
// o salvo vale no lugar deste. Para forcar este valor: envie  f-817.3577  pela serial.
#define FATOR_CALIBRACAO_PADRAO  (-817.3577f)
#define FATOR_PADRAO_E_CALIBRADO 1   // 1 = este valor ja e calibrado (some o aviso "BALANCA NAO CALIBRADA")
#define HX711_AMOSTRAS           5        // média das últimas N leituras (descarta a maior e a menor)

#define PESO_SOBRECARGA_G        1000.0f  // acima disso a dosagem é abortada (proteção da célula)
#define PESO_MAX_RECIPIENTE_G    250.0f   // acima disso a balança é considerada ocupada

// ============================================================
// FAIXA DE DOSAGEM
// ============================================================
#define PESO_MIN_G 30
#define PESO_MAX_G 750

// ============================================================
// PRECISÃO
// ============================================================
#define TOLERANCIA_G             1.0f     // erro aceito para "dosagem OK"
#define MAX_COMPLEMENTOS         3        // giros extras para completar o que faltou
#define FATOR_COMPLEMENTO        0.8f     // cada complemento entrega 80% do que falta (nunca ultrapassa)
#define VOLTAS_MAX_COMPLEMENTO   1.0f     // limite de voltas por complemento

// ============================================================
// ESTABILIZAÇÃO (espera após o motor parar)
// ============================================================
#define STABILIZATION_TIME_MS        3000UL   // peso estável por este tempo = estabilizou
#define STABILIZATION_TOLERANCE_G    0.4f     // variação aceita dentro do tempo estável
#define TEMPO_MAX_ESTABILIZACAO_MS   15000UL  // desiste de esperar e avalia assim mesmo

// ============================================================
// FASE DE PRECISÃO (desaceleração)
// ============================================================
// A fase lenta começa quando faltam (1 - desaceleração do grão) x alvo gramas,
// limitado entre estes valores:
#define ZONA_LENTA_MIN_G  8.0f
#define ZONA_LENTA_MAX_G  40.0f

// ============================================================
// APRENDIZADO DA QUEDA DO MATERIAL (por grão, salvo na flash)
// ============================================================
#define QUEDA_ALPHA  0.5f    // peso da última dosagem na média (0 a 1)
#define QUEDA_MIN_G  0.0f
#define QUEDA_MAX_G  20.0f

// ============================================================
// MOTOR DE PASSO
// ============================================================
#define PASSOS_POR_VOLTA   200    // 1,8 grau por passo
#define MICROSTEP_RAPIDO   8      // 1, 2, 4, 8 ou 16
#define MICROSTEP_LENTO    16
#define MOTOR_DIRECAO      HIGH   // inverta para LOW se a rosca girar ao contrário

// ============================================================
// BUZZER ATIVO
// ============================================================
// Modulo "low level trigger" alimentado em 3.3V: toca com o pino em LOW.
// (se o buzzer ficar ligado em repouso, troque para HIGH)
#define BUZZER_NIVEL_LIGADO  LOW
#define BUZZER_CLIQUE_MS     60     // duracao do bip a cada toque na tela (bip curto)

// ============================================================
// SENSORES
// ============================================================
#define DHT_READ_INTERVAL_MS          2000UL
#define RESERVOIR_HEIGHT_CM           15.0f   // sensor até o fundo do reservatório vazio
#define RESERVOIR_NIVEL_LIMIAR_CM     6.0f    // >= 6 cm de grão = ALTO
#define ULTRASONIC_READ_INTERVAL_MS   1000UL

#endif
