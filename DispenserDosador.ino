#include "Pinos.h"
#include "Config.h"
#include "Armazenamento.h"
#include "Sensores.h"
#include "Motor.h"
#include "Buzzer.h"
#include "Graos.h"
#include "Dosagem.h"
#include "Comandos.h"
#include "Tela.h"

// Fluxo das telas:
//   GRAOS (escolha do grão) -> ENTRADA (quantidade) -> DOSANDO -> RESULTADO
//   "NOVA DOSAGEM" volta para ENTRADA com o mesmo grão; o botão do grão leva de volta à escolha.

#define INTERVALO_STATUS_MS        500UL   // atualização de nível / temperatura / umidade na tela
#define INTERVALO_DESENHO_PESO_MS  150UL   // atualização do peso e da barra durante a dosagem
#define DURACAO_AVISO_MS           3000UL  // tempo que um aviso fica na tela de entrada

static EstadoApp estado = ESTADO_GRAOS;
static int graoAtual = 0;

static unsigned long ultimoStatus = 0;
static unsigned long ultimoDesenhoPeso = 0;
static bool avisoAtivo = false;
static unsigned long avisoAte = 0;

// ------------------------------------------------------------
// Transições entre telas
// ------------------------------------------------------------
static void irParaGraos() {
  estado = ESTADO_GRAOS;
  telaDesenharGraos(buzzerCliqueAtivo(), sensoresCalibrada());
  Serial.println("[GRAOS] Aguardando a escolha do grao");
}

static void irParaEntrada() {
  estado = ESTADO_ENTRADA;
  avisoAtivo = false;
  telaDesenharEntrada(graoAtual);
  Serial.printf("[ENTRADA] Grao: %s - aguardando a quantidade (%d a %d g)\n",
                graoPerfil(graoAtual).nome, PESO_MIN_G, PESO_MAX_G);
}

static void irParaResultado() {
  const ResultadoDosagem& r = dosagemResultado();

  estado = ESTADO_RESULTADO;
  telaDesenharResultado(r.motivo, r.obtido, r.alvo, r.complementos, graoAtual);

  switch (r.motivo) {
    case FIM_OK:              buzzerSucesso(); break;
    case FIM_FORA_TOLERANCIA: buzzerAtencao(); break;
    case FIM_INTERROMPIDA:    buzzerCurto();   break;
    case FIM_SOBRECARGA:      buzzerErro();    break;
  }
}

static void mostrarAviso(const char* msg) {
  telaMostrarAvisoEntrada(msg, true);
  avisoAtivo = true;
  avisoAte = millis() + DURACAO_AVISO_MS;
  buzzerAtencao();
  Serial.printf("[ENTRADA] Aviso: %s\n", msg);
}

static void tentarIniciarDosagem(int valor) {
  char msg[40];

  if (valor < PESO_MIN_G || valor > PESO_MAX_G) {
    snprintf(msg, sizeof(msg), "Use valores de %d a %d g", PESO_MIN_G, PESO_MAX_G);
    mostrarAviso(msg);
    return;
  }

  float sobreABalanca = sensoresPesoTotal();   // recipiente já posicionado
  if (sobreABalanca > PESO_MAX_RECIPIENTE_G) {
    mostrarAviso("Balanca ocupada: retire o excesso");
    return;
  }
  if (sobreABalanca + valor > PESO_SOBRECARGA_G) {
    mostrarAviso("Excede a capacidade da balanca");
    return;
  }

  Serial.printf("[ENTRADA] Quantidade solicitada: %d g (recipiente: %.1f g)\n", valor, sobreABalanca);

  estado = ESTADO_DOSANDO;
  ultimoDesenhoPeso = 0;
  telaDesenharDosagem((float)valor, graoAtual);
  dosagemIniciar((float)valor, (uint8_t)graoAtual);   // tara a balança e liga o motor
}

// ------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(300);

  armazenamentoIniciar();
  sensoresIniciar();
  motorIniciar();
  buzzerIniciar();
  graosIniciar();
  buzzerDefinirClique(armazenamentoLerClique(true));

  telaIniciar();
  telaDesenharAbertura();
  sensoresTararZero();   // balança VAZIA ao ligar: este é o zero

  Serial.println();
  Serial.println("=== DISPENSER AUTOMATICO DE GRAOS ===");
  Serial.printf("Balanca: %s (fator %.3f)\n",
                sensoresCalibrada() ? "calibrada" : "NAO CALIBRADA - veja o README",
                sensoresFator());
  Serial.println("Envie 'h' para a lista de comandos.");
  Serial.println("CSV_HEADER,grao,alvo_g,obtido_g,erro_g,duracao_s,complementos,queda_usada_g,queda_nova_g,temp_c,umid_pct,motivo");

  irParaGraos();
}

void loop() {
  sensoresAtualizar();
  buzzerAtualizar();
  comandosAtualizar(estado != ESTADO_DOSANDO);

  // Nível, temperatura e umidade
  unsigned long agora = millis();
  if (agora - ultimoStatus >= INTERVALO_STATUS_MS) {
    ultimoStatus = agora;
    telaAtualizarStatusBar();
  }

  switch (estado) {

    // ---------------- ESCOLHA DO GRÃO ----------------
    case ESTADO_GRAOS: {
      int grao = 0;
      int acao = telaLerToqueGraos(grao);

      if (acao == 1) {
        graoAtual = grao;
        buzzerClique();
        irParaEntrada();
      } else if (acao == 2) {
        bool novo = !buzzerCliqueAtivo();
        buzzerDefinirClique(novo);
        armazenamentoSalvarClique(novo);
        telaAtualizarBotaoClique(novo);
        buzzerClique();   // só soa se o clique acabou de ser ligado
        Serial.printf("[SOM] Clique %s\n", novo ? "ligado" : "desligado");
      }
      break;
    }

    // ---------------- QUANTIDADE ----------------
    case ESTADO_ENTRADA: {
      if (avisoAtivo && millis() > avisoAte) {
        avisoAtivo = false;
        char faixa[32];
        snprintf(faixa, sizeof(faixa), "Faixa: %d a %d g", PESO_MIN_G, PESO_MAX_G);
        telaMostrarAvisoEntrada(faixa, false);
      }

      int valor = 0;
      int acao = telaLerToqueEntrada(valor);

      if (acao != 0) buzzerClique();

      if (acao == 4) {
        tentarIniciarDosagem(valor);
      } else if (acao == 5) {
        irParaGraos();
      }
      break;
    }

    // ---------------- DOSAGEM ----------------
    case ESTADO_DOSANDO: {
      dosagemAtualizar();

      if (!dosagemConcluida() && telaBotaoInterromperPressionado()) {
        buzzerClique();
        dosagemInterromper();
      }

      if (dosagemConcluida()) {
        irParaResultado();
        break;
      }

      if (agora - ultimoDesenhoPeso >= INTERVALO_DESENHO_PESO_MS) {
        ultimoDesenhoPeso = agora;
        telaAtualizarPesoDosagem(dosagemPesoAtual(), dosagemAlvo(), dosagemTextoFase());
      }
      break;
    }

    // ---------------- RESULTADO ----------------
    case ESTADO_RESULTADO: {
      if (telaBotaoNovaDosagemPressionado()) {
        buzzerClique();
        Serial.println("[RESULTADO] Nova dosagem");
        irParaEntrada();
      }
      break;
    }
  }
}
