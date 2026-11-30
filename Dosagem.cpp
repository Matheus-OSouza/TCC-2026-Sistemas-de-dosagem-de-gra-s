#include "Dosagem.h"
#include "Config.h"
#include "Sensores.h"
#include "Motor.h"
#include "Graos.h"
#include <math.h>

static FaseDosagem fase = FASE_PARADA;
static ResultadoDosagem res;

static uint8_t grao = 0;
static float alvo = 0.0f;
static float queda = 0.0f;          // queda usada nesta dosagem
static float quedaNova = 0.0f;      // queda aprendida nesta dosagem
static float limiteFaseLenta = 0.0f;
static float rpmLento = 0.0f;
static unsigned long inicioMs = 0;

static float pesoParada = 0.0f;     // peso no instante em que o motor parou pela 1a vez
static float gramasPorVolta = 0.0f; // medido na própria dosagem (peso final / voltas dadas)
static bool  primeiraAvaliacao = true;
static uint8_t complementos = 0;

static bool estabAtiva = false;
static float estabRef = 0.0f;
static unsigned long estabInicio = 0;
static unsigned long estabEntrada = 0;

static float pesoAtual = 0.0f;
static char textoFase[24] = "";

static const char* nomeMotivo(MotivoFim m) {
  switch (m) {
    case FIM_OK:              return "OK";
    case FIM_FORA_TOLERANCIA: return "FORA_TOLERANCIA";
    case FIM_INTERROMPIDA:    return "INTERROMPIDA";
    case FIM_SOBRECARGA:      return "SOBRECARGA";
  }
  return "?";
}

static void finalizar(MotivoFim motivo, float obtido) {
  motorParar();
  fase = FASE_CONCLUIDA;

  res.motivo = motivo;
  res.alvo = alvo;
  res.obtido = obtido;
  res.erro = obtido - alvo;
  res.complementos = complementos;
  res.quedaUsada = queda;
  res.quedaNova = quedaNova;
  res.duracaoMs = millis() - inicioMs;

  Serial.printf("[RESULTADO] %s - obtido: %.1f g | solicitado: %.0f g | erro: %+.1f g | complementos: %u\n",
                nomeMotivo(motivo), obtido, alvo, res.erro, (unsigned)complementos);

  // Linha para planilha (TCC): copie as linhas que começam com CSV,
  Serial.printf("CSV,%s,%.0f,%.1f,%+.1f,%.1f,%u,%.2f,%.2f,%.0f,%.0f,%s\n",
                graoPerfil(grao).nome, alvo, obtido, res.erro, res.duracaoMs / 1000.0f,
                (unsigned)complementos, queda, quedaNova, getTemperatura(), getUmidade(),
                nomeMotivo(motivo));
}

static void entrarEstabilizando() {
  fase = FASE_ESTABILIZANDO;
  estabAtiva = false;
  estabEntrada = millis();
}

static void pararMotorEEstabilizar() {
  pesoParada = pesoAtual;
  motorParar();
  entrarEstabilizando();
  Serial.printf("[DOSAGEM] Motor parado em %.1f g - aguardando o material cair e o peso estabilizar...\n", pesoAtual);
}

static void avaliar(float pesoEst) {
  // Aprendizado da queda: o que ainda caiu depois que o motor parou (só na primeira parada)
  if (primeiraAvaliacao) {
    primeiraAvaliacao = false;

    float quedaMedida = pesoEst - pesoParada;
    if (quedaMedida < 0.0f) quedaMedida = 0.0f;
    quedaNova = (1.0f - QUEDA_ALPHA) * queda + QUEDA_ALPHA * quedaMedida;
    quedaNova = constrain(quedaNova, QUEDA_MIN_G, QUEDA_MAX_G);
    graoSalvarQueda(grao, quedaNova);

    float voltas = motorVoltasDadas();
    gramasPorVolta = (voltas > 0.05f && pesoEst > 1.0f) ? pesoEst / voltas : 0.0f;

    Serial.printf("[APRENDIZADO] Queda medida: %.2f g | usada: %.2f g | nova: %.2f g | g/volta: %.2f\n",
                  quedaMedida, queda, quedaNova, gramasPorVolta);
  }

  float erro = pesoEst - alvo;
  Serial.printf("[DOSAGEM] Peso estabilizado: %.1f g (erro %+.1f g)\n", pesoEst, erro);

  if (fabsf(erro) <= TOLERANCIA_G) {
    finalizar(FIM_OK, pesoEst);
    return;
  }

  // Faltou material: complemento em giros pequenos, sem nunca ultrapassar o alvo
  if (erro < 0.0f && complementos < MAX_COMPLEMENTOS && gramasPorVolta > 0.0f) {
    float voltas = FATOR_COMPLEMENTO * (-erro) / gramasPorVolta;
    if (voltas > VOLTAS_MAX_COMPLEMENTO) voltas = VOLTAS_MAX_COMPLEMENTO;
    if (voltas < 0.01f) voltas = 0.01f;

    complementos++;
    motorConfigurar(rpmLento, MICROSTEP_LENTO);
    motorZerarVoltas();
    motorLigar(voltas);
    fase = FASE_COMPLEMENTO;
    Serial.printf("[DOSAGEM] Complemento %u/%u: faltam %.1f g -> %.2f volta(s)\n",
                  (unsigned)complementos, (unsigned)MAX_COMPLEMENTOS, -erro, voltas);
    return;
  }

  finalizar(FIM_FORA_TOLERANCIA, pesoEst);
}

// ======================= API =======================
void dosagemIniciar(float alvoG, uint8_t g) {
  const PerfilGrao& perfil = graoPerfil(g);

  grao = g;
  alvo = alvoG;
  queda = graoQueda(g);
  quedaNova = queda;
  rpmLento = perfil.rpmLento;

  float zona = alvo * (1.0f - perfil.desaceleracao);
  zona = constrain(zona, ZONA_LENTA_MIN_G, ZONA_LENTA_MAX_G);
  limiteFaseLenta = alvo - zona;

  complementos = 0;
  primeiraAvaliacao = true;
  pesoParada = 0.0f;
  gramasPorVolta = 0.0f;
  pesoAtual = 0.0f;
  res = ResultadoDosagem();

  sensoresTararDosagem();

  motorConfigurar(perfil.rpmRapido, MICROSTEP_RAPIDO);
  motorZerarVoltas();
  motorLigar(0);   // sem limite de voltas: quem manda parar é o peso medido

  fase = FASE_RAPIDA;
  inicioMs = millis();

  Serial.printf("[DOSAGEM] Grao: %s | alvo: %.0f g | queda: %.2f g | fase lenta a partir de %.1f g\n",
                perfil.nome, alvo, queda, limiteFaseLenta);
  Serial.println("[DOSAGEM] Fase rapida");
}

void dosagemAtualizar() {
  if (fase == FASE_PARADA || fase == FASE_CONCLUIDA) return;

  pesoAtual = sensoresPeso();
  unsigned long agora = millis();

  if (sensoresPesoTotal() > PESO_SOBRECARGA_G) {
    Serial.println("[ERRO] Sobrecarga na balanca - dosagem abortada");
    finalizar(FIM_SOBRECARGA, pesoAtual);
    return;
  }

  switch (fase) {

    case FASE_RAPIDA:
    case FASE_PRECISAO:
      if (pesoAtual >= alvo - queda) {
        pararMotorEEstabilizar();
      } else if (fase == FASE_RAPIDA && pesoAtual >= limiteFaseLenta) {
        fase = FASE_PRECISAO;
        motorConfigurar(rpmLento, MICROSTEP_LENTO);
        Serial.printf("[DOSAGEM] Fase de precisao em %.1f g: rosca desacelerando (microstepping 1/%d)\n",
                      pesoAtual, MICROSTEP_LENTO);
      }
      break;

    case FASE_COMPLEMENTO:
      if (!motorGirando()) {
        motorParar();
        entrarEstabilizando();
      }
      break;

    case FASE_ESTABILIZANDO: {
      bool estavel = false;

      if (!estabAtiva || fabsf(pesoAtual - estabRef) > STABILIZATION_TOLERANCE_G) {
        estabAtiva = true;
        estabRef = pesoAtual;
        estabInicio = agora;
      } else if (agora - estabInicio >= STABILIZATION_TIME_MS) {
        estavel = true;
      }

      if (estavel || (agora - estabEntrada >= TEMPO_MAX_ESTABILIZACAO_MS)) {
        if (!estavel) Serial.println("[DOSAGEM] Peso oscilando: avaliando pelo ultimo valor");
        avaliar(pesoAtual);
      }
      break;
    }

    default:
      break;
  }
}

void dosagemInterromper() {
  if (fase == FASE_PARADA || fase == FASE_CONCLUIDA) return;
  Serial.println("[DOSAGEM] Interrompida pelo usuario");
  finalizar(FIM_INTERROMPIDA, sensoresPeso());
}

bool dosagemConcluida()    { return fase == FASE_CONCLUIDA; }
FaseDosagem dosagemFase()  { return fase; }
float dosagemPesoAtual()   { return pesoAtual; }
float dosagemAlvo()        { return alvo; }
const ResultadoDosagem& dosagemResultado() { return res; }

const char* dosagemTextoFase() {
  switch (fase) {
    case FASE_RAPIDA:        return "Dosagem rapida";
    case FASE_PRECISAO:      return "Dosagem de precisao";
    case FASE_ESTABILIZANDO: return "Estabilizando...";
    case FASE_COMPLEMENTO:
      snprintf(textoFase, sizeof(textoFase), "Complemento %u/%u", (unsigned)complementos, (unsigned)MAX_COMPLEMENTOS);
      return textoFase;
    case FASE_CONCLUIDA:     return "Concluido";
    default:                 return "Aguardando";
  }
}
