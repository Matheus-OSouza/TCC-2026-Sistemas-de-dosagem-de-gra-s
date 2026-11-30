#include "Sensores.h"
#include "Pinos.h"
#include "Config.h"
#include "Armazenamento.h"
#include <HX711.h>
#include <DHT.h>
#include <math.h>

// ======================= DHT11 =======================
static DHT dht(DHT_PIN, DHT11);
static float temperaturaAtual = 0.0f;
static float umidadeAtual = 0.0f;
static unsigned long ultimaLeituraDHT = 0;

// ======================= HC-SR04 =======================
static float nivelOcupadoAtual = 0.0f;
static unsigned long ultimaLeituraUltrassonico = 0;

// ======================= BALANÇA =======================
static HX711 balanca;
static long  amostras[HX711_AMOSTRAS];
static uint8_t numAmostras = 0;
static uint8_t proxAmostra = 0;

static float rawFiltrado  = 0.0f;
static float offsetZero   = 0.0f;   // zero absoluto (balança vazia)
static float offsetDosagem = 0.0f;  // zero da dosagem atual (recipiente na balança)
static float fator = FATOR_CALIBRACAO_PADRAO;
static bool  calibrada = false;

static float pesoLiquido = 0.0f;
static float pesoTotal   = 0.0f;

// Média das últimas leituras, descartando a maior e a menor (corta picos de ruído)
static float calcularRawFiltrado() {
  long soma = 0;
  long menor = amostras[0];
  long maior = amostras[0];
  for (uint8_t i = 0; i < numAmostras; i++) {
    soma += amostras[i];
    if (amostras[i] < menor) menor = amostras[i];
    if (amostras[i] > maior) maior = amostras[i];
  }
  if (numAmostras >= 5) {
    return (float)(soma - menor - maior) / (float)(numAmostras - 2);
  }
  return (float)soma / (float)numAmostras;
}

static void recalcularPesos() {
  pesoTotal   = (rawFiltrado - offsetZero) / fator;
  pesoLiquido = (rawFiltrado - offsetDosagem) / fator;
}

// Lê o HX711 só quando há conversão pronta (nunca trava o loop)
static void atualizarBalanca() {
  if (!balanca.is_ready()) return;

  amostras[proxAmostra] = balanca.read();
  proxAmostra = (proxAmostra + 1) % HX711_AMOSTRAS;
  if (numAmostras < HX711_AMOSTRAS) numAmostras++;

  rawFiltrado = calcularRawFiltrado();
  recalcularPesos();
}

// ======================= HC-SR04 =======================
static float medirDistanciaCM() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duracao = pulseIn(ECHO_PIN, HIGH, 30000UL);
  if (duracao == 0) return RESERVOIR_HEIGHT_CM;   // sem eco -> assume reservatório vazio

  return duracao * 0.0343f / 2.0f;
}

// ======================= API =======================
void sensoresIniciar() {
  dht.begin();

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);

  bool fatorSalvo = false;
  fator = armazenamentoLerFator(FATOR_CALIBRACAO_PADRAO, &fatorSalvo);
  if (fator == 0.0f) fator = FATOR_CALIBRACAO_PADRAO;
  calibrada = fatorSalvo || (FATOR_PADRAO_E_CALIBRADO != 0);

  balanca.begin(HX711_DOUT_PIN, HX711_SCK_PIN);
}

void sensoresAtualizar() {
  unsigned long agora = millis();

  atualizarBalanca();

  if (agora - ultimaLeituraDHT >= DHT_READ_INTERVAL_MS) {
    ultimaLeituraDHT = agora;
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t)) temperaturaAtual = t;
    if (!isnan(h)) umidadeAtual = h;
  }

  if (agora - ultimaLeituraUltrassonico >= ULTRASONIC_READ_INTERVAL_MS) {
    ultimaLeituraUltrassonico = agora;
    float distancia = medirDistanciaCM();
    nivelOcupadoAtual = constrain(RESERVOIR_HEIGHT_CM - distancia, 0.0f, RESERVOIR_HEIGHT_CM);
  }
}

float getTemperatura()    { return temperaturaAtual; }
float getUmidade()        { return umidadeAtual; }
float getNivelOcupadoCM() { return nivelOcupadoAtual; }
bool  getNivelAlto()      { return nivelOcupadoAtual >= RESERVOIR_NIVEL_LIMIAR_CM; }

float sensoresPeso()      { return pesoLiquido; }
float sensoresPesoTotal() { return pesoTotal; }
bool  sensoresCalibrada() { return calibrada; }
float sensoresFator()     { return fator; }
float sensoresRawMedio()  { return rawFiltrado; }

void sensoresTararDosagem() {
  offsetDosagem = rawFiltrado;
  recalcularPesos();
}

void sensoresTararZero() {
  // espera o buffer de leituras encher (cerca de 0,5 s a 10 leituras por segundo)
  unsigned long inicio = millis();
  while (numAmostras < HX711_AMOSTRAS && millis() - inicio < 2000UL) {
    atualizarBalanca();
    delay(5);
  }
  offsetZero = rawFiltrado;
  offsetDosagem = rawFiltrado;
  recalcularPesos();
}

bool sensoresCalibrarComPeso(float gramas) {
  float diferenca = rawFiltrado - offsetZero;
  if (gramas <= 0.0f || fabsf(diferenca) < 100.0f) return false;   // sem peso sobre a balança

  fator = diferenca / gramas;
  calibrada = true;
  armazenamentoSalvarFator(fator);
  recalcularPesos();
  return true;
}

bool sensoresDefinirFator(float novoFator) {
  if (novoFator == 0.0f || isnan(novoFator)) return false;
  fator = novoFator;
  calibrada = true;
  armazenamentoSalvarFator(fator);
  recalcularPesos();
  return true;
}
