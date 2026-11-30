#include "Comandos.h"
#include "Config.h"
#include "Sensores.h"
#include "Motor.h"
#include "Graos.h"
#include <ctype.h>
#include <stdlib.h>

static char linha[24];
static uint8_t tamanho = 0;
static bool testandoMotor = false;

static void ajuda() {
  Serial.println("---- COMANDOS ----");
  Serial.println("h          esta ajuda");
  Serial.println("p          mostra peso, leitura bruta e fator");
  Serial.println("t          tara (balanca VAZIA) - define o zero");
  Serial.println("c<peso>    calibra com um peso conhecido sobre a balanca. Ex.: c100");
  Serial.println("f<fator>   define o fator de calibracao direto e salva. Ex.: f-817.3577");
  Serial.println("q          mostra a queda aprendida de cada grao");
  Serial.println("z          volta as quedas aprendidas ao valor inicial");
  Serial.println("m<voltas>  gira a rosca N voltas (teste do motor). Ex.: m2");
  Serial.println("------------------");
}

static void executar(const char* cmd, bool ocioso) {
  switch (tolower(cmd[0])) {

    case 'h':
      ajuda();
      break;

    case 'p':
      Serial.printf("[BALANCA] liquido: %.1f g | total: %.1f g | bruto: %.0f | fator: %.3f (%s)\n",
                    sensoresPeso(), sensoresPesoTotal(), sensoresRawMedio(), sensoresFator(),
                    sensoresCalibrada() ? "calibrado" : "PROVISORIO");
      break;

    case 't':
      if (!ocioso) { Serial.println("[ERRO] Aguarde o fim da dosagem"); break; }
      sensoresTararZero();
      Serial.printf("[BALANCA] Tara feita. Leitura agora: %.1f g\n", sensoresPesoTotal());
      break;

    case 'c': {
      if (!ocioso) { Serial.println("[ERRO] Aguarde o fim da dosagem"); break; }
      float gramas = atof(cmd + 1);
      if (sensoresCalibrarComPeso(gramas)) {
        Serial.printf("[CALIBRACAO] OK! Fator = %.3f (salvo na memoria). Leitura agora: %.1f g\n",
                      sensoresFator(), sensoresPesoTotal());
      } else {
        Serial.println("[CALIBRACAO] Falhou: informe o peso (ex.: c100) e coloque-o na balanca depois da tara");
      }
      break;
    }

    case 'f': {
      if (!ocioso) { Serial.println("[ERRO] Aguarde o fim da dosagem"); break; }
      float f = atof(cmd + 1);
      if (sensoresDefinirFator(f)) {
        Serial.printf("[CALIBRACAO] Fator definido: %.4f (salvo na memoria). Leitura agora: %.1f g\n",
                      sensoresFator(), sensoresPesoTotal());
      } else {
        Serial.println("[ERRO] Use f<fator>. Ex.: f-817.3577");
      }
      break;
    }

    case 'q':
      for (uint8_t i = 0; i < N_GRAOS; i++) {
        Serial.printf("[QUEDA] %-9s %.2f g\n", graoPerfil(i).nome, graoQueda(i));
      }
      break;

    case 'z':
      graosRestaurarQuedas();
      Serial.println("[QUEDA] Valores iniciais restaurados");
      break;

    case 'm': {
      if (!ocioso) { Serial.println("[ERRO] Aguarde o fim da dosagem"); break; }
      float voltas = atof(cmd + 1);
      if (voltas <= 0.0f || voltas > 50.0f) { Serial.println("[ERRO] Use m<voltas> entre 0 e 50. Ex.: m2"); break; }
      motorConfigurar(graoPerfil(0).rpmLento, MICROSTEP_LENTO);
      motorZerarVoltas();
      motorLigar(voltas);
      testandoMotor = true;
      Serial.printf("[MOTOR] Girando %.2f volta(s)...\n", voltas);
      break;
    }

    default:
      Serial.println("[ERRO] Comando desconhecido. Envie 'h' para a lista");
      break;
  }
}

void comandosAtualizar(bool ocioso) {
  if (testandoMotor) {
    if (!ocioso) {
      testandoMotor = false;   // uma dosagem começou: ela assume o motor
    } else if (!motorGirando()) {
      motorParar();
      testandoMotor = false;
      Serial.println("[MOTOR] Teste concluido");
    }
  }

  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (tamanho > 0) {
        linha[tamanho] = '\0';
        executar(linha, ocioso);
        tamanho = 0;
      }
    } else if (tamanho < sizeof(linha) - 1) {
      linha[tamanho++] = c;
    }
  }
}
