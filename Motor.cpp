#include "Motor.h"
#include "Pinos.h"
#include "Config.h"
#include <soc/gpio_struct.h>

// Os pulsos usam o registrador do GPIO diretamente (rápido o bastante para a interrupção)
static_assert(STEP_PIN < 32, "STEP_PIN precisa ser um GPIO menor que 32");

// A API de timer mudou na versão 3 do pacote ESP32 para Arduino; este arquivo aceita as duas.
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  #define TIMER_API_V3 1
#endif

// Unidade de contagem = 1/16 de passo, para somar corretamente em qualquer microstepping
#define UNIDADES_POR_PASSO   16UL
#define UNIDADES_POR_VOLTA   ((uint32_t)PASSOS_POR_VOLTA * UNIDADES_POR_PASSO)
#define SEM_LIMITE           0xFFFFFFFFUL

static hw_timer_t* timerMotor = nullptr;
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

static volatile bool     girando          = false;
static volatile uint32_t unidadesContadas = 0;
static volatile uint32_t limiteUnidades   = SEM_LIMITE;
static volatile uint32_t unidadesPorPulso = UNIDADES_POR_PASSO / 8;
static uint32_t intervaloUs = 1000;

// ---------------- interrupção: um pulso de STEP por disparo ----------------
void IRAM_ATTR onTimerMotor() {
  if (!girando) return;

  GPIO.out_w1ts = (1UL << STEP_PIN);   // sobe o STEP
  delayMicroseconds(2);                // A4988 exige pelo menos 1 us
  GPIO.out_w1tc = (1UL << STEP_PIN);   // desce o STEP

  unidadesContadas += unidadesPorPulso;
  if (unidadesContadas >= limiteUnidades) girando = false;   // chegou no alvo: para exatamente aqui
}

// ---------------- timer (compatível com as duas versões da API) ----------------
static void timerArmar() {
#ifdef TIMER_API_V3
  timerAlarm(timerMotor, intervaloUs, true, 0);
#else
  timerAlarmWrite(timerMotor, intervaloUs, true);
  timerAlarmEnable(timerMotor);
#endif
}

static void timerIniciarContagem() {
  timerWrite(timerMotor, 0);
  timerArmar();
#ifdef TIMER_API_V3
  timerStart(timerMotor);
#endif
}

static void timerPararContagem() {
  if (!timerMotor) return;
#ifdef TIMER_API_V3
  timerStop(timerMotor);
#else
  timerAlarmDisable(timerMotor);
#endif
}

// ---------------- microstepping do A4988: MS1,MS2,MS3 ----------------
static void aplicarMicrostepping(int microstep) {
  bool ms1 = false, ms2 = false, ms3 = false;
  switch (microstep) {
    case 2:  ms1 = true; break;
    case 4:  ms2 = true; break;
    case 8:  ms1 = true; ms2 = true; break;
    case 16: ms1 = true; ms2 = true; ms3 = true; break;
    default: break;   // 1 = passo completo (LLL)
  }
  digitalWrite(MS1_PIN, ms1 ? HIGH : LOW);
  digitalWrite(MS2_PIN, ms2 ? HIGH : LOW);
  digitalWrite(MS3_PIN, ms3 ? HIGH : LOW);
}

// ---------------- API pública ----------------
void motorIniciar() {
  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);
  pinMode(MS1_PIN, OUTPUT);
  pinMode(MS2_PIN, OUTPUT);
  pinMode(MS3_PIN, OUTPUT);

  digitalWrite(STEP_PIN, LOW);
  digitalWrite(DIR_PIN, MOTOR_DIRECAO);
  aplicarMicrostepping(MICROSTEP_RAPIDO);

#ifdef TIMER_API_V3
  timerMotor = timerBegin(1000000);                  // contagem de 1 MHz (1 us por tique)
  timerAttachInterrupt(timerMotor, &onTimerMotor);
  timerStop(timerMotor);
#else
  timerMotor = timerBegin(0, 80, true);              // 80 MHz / 80 = 1 MHz
  timerAttachInterrupt(timerMotor, &onTimerMotor, true);
#endif
}

void motorConfigurar(float rpm, int microstep) {
  if (microstep != 1 && microstep != 2 && microstep != 4 && microstep != 8 && microstep != 16) microstep = 8;
  if (rpm < 1.0f) rpm = 1.0f;

  float pulsosPorSegundo = rpm / 60.0f * PASSOS_POR_VOLTA * microstep;
  uint32_t novoIntervalo = (uint32_t)(1000000.0f / pulsosPorSegundo);
  if (novoIntervalo < 200) novoIntervalo = 200;   // limite de segurança (5 kHz)

  aplicarMicrostepping(microstep);

  portENTER_CRITICAL(&mux);
  unidadesPorPulso = UNIDADES_POR_PASSO / microstep;
  portEXIT_CRITICAL(&mux);

  intervaloUs = novoIntervalo;
  if (girando) timerArmar();   // aplica a nova velocidade no meio do movimento
}

void motorZerarVoltas() {
  portENTER_CRITICAL(&mux);
  unidadesContadas = 0;
  portEXIT_CRITICAL(&mux);
}

void motorLigar(float voltasLimite) {
  if (voltasLimite > 0.0f) {
    limiteUnidades = unidadesContadas + (uint32_t)(voltasLimite * UNIDADES_POR_VOLTA + 0.5f);
  } else {
    limiteUnidades = SEM_LIMITE;
  }
  girando = true;
  timerIniciarContagem();
}

void motorParar() {
  girando = false;
  timerPararContagem();
}

bool motorGirando() {
  return girando;
}

float motorVoltasDadas() {
  return (float)unidadesContadas / (float)UNIDADES_POR_VOLTA;
}
