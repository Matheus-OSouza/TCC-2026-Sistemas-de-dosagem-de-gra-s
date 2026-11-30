#include "Tela.h"

#include "Pinos.h"
#include "Config.h"
#include "Sensores.h"
#include "Graos.h"

#include <TFT_eSPI.h>
#include <string.h>

static TFT_eSPI tft = TFT_eSPI();

// ============================================================
// DIMENSÕES — ILI9488 3,5" em modo horizontal
// ============================================================
#define TELA_W 480
#define TELA_H 320

// Painel esquerdo = teclado / peso
#define ESQ_W 280

// Painel direito = informações / ações
#define DIR_X 280
#define DIR_W 200

// ============================================================
// CORES
// ============================================================
#define FUNDO            TFT_BLACK
#define PAINEL           0x2104
#define CINZA_BOTAO      TFT_DARKGREY
#define BRANCO           TFT_WHITE
#define VERDE            TFT_GREEN
#define VERDE_OK         0x4C00
#define VERMELHO         TFT_RED
#define AMARELO          TFT_YELLOW
#define AZUL             TFT_BLUE
#define CINZA_ESCURO     0x1082
#define CINZA_CLARO      0xD6BA
#define CINZA_TEXTO      0xBDF7

// ============================================================
// BOTÕES
// ============================================================
struct Botao {
    int x;
    int y;
    int w;
    int h;
    const char* rotulo;
};

static Botao teclado[12];
static Botao botaoEnviar;
static Botao botaoInterromper;
static Botao botaoNovaDosagem;
static Botao botaoTrocarGrao;
static Botao botaoClique;
static Botao botoesGraos[N_GRAOS];

static char rotuloGrao[24] = "";
static char valorDigitado[4] = "";   // até 3 dígitos (máximo 750)

static unsigned long ultimoToqueGraos = 0;
static unsigned long ultimoToqueEntrada = 0;
static unsigned long ultimoToqueDosagem = 0;
static unsigned long ultimoToqueResultado = 0;

static int ultimoPreenchido = -1;

// ============================================================
// FUNÇÕES AUXILIARES
// ============================================================

// 'padding' limpa a área do texto anterior sem piscar a tela
static void texto(
    const char* str,
    int x,
    int y,
    uint16_t cor,
    uint16_t fundo,
    int tamanho,
    uint8_t datum = TL_DATUM,
    int padding = 0
) {
    tft.setTextDatum(datum);
    tft.setTextColor(cor, fundo);
    tft.setTextSize(tamanho);
    tft.setTextPadding(padding);
    tft.drawString(str, x, y);
    tft.setTextPadding(0);
}

static void botao(
    const Botao& b,
    uint16_t cor,
    uint16_t corTexto = BRANCO,
    int tamanhoTexto = 2
) {
    tft.fillRoundRect(b.x, b.y, b.w, b.h, 10, cor);
    tft.drawRoundRect(b.x, b.y, b.w, b.h, 10, BRANCO);
    texto(b.rotulo, b.x + b.w / 2, b.y + b.h / 2, corTexto, cor, tamanhoTexto, MC_DATUM);
}

static bool toqueDentroDe(const Botao& b, int tx, int ty) {
    return (tx >= b.x && tx <= b.x + b.w && ty >= b.y && ty <= b.y + b.h);
}

// ============================================================
// PAINEL DIREITO
// ============================================================
static void desenharPainelDireito() {
    tft.fillRect(DIR_X, 0, DIR_W, TELA_H, PAINEL);
    tft.drawLine(DIR_X, 0, DIR_X, TELA_H, 0x5AEB);
}

// Atualiza somente os valores dos sensores.
// O .ino chama esta função periodicamente em todas as telas.
void telaAtualizarStatusBar() {
    char buf[32];

    // Nível
    bool nivelAlto = getNivelAlto();
    snprintf(buf, sizeof(buf), "Nivel: %s", nivelAlto ? "Alto" : "Baixo");
    texto(buf, DIR_X + 18, 145, nivelAlto ? VERDE : VERMELHO, PAINEL, 2, TL_DATUM, DIR_W - 30);

    // Temperatura
    snprintf(buf, sizeof(buf), "Temp: %.0f C", getTemperatura());
    texto(buf, DIR_X + 18, 192, BRANCO, PAINEL, 2, TL_DATUM, DIR_W - 30);

    // Umidade
    snprintf(buf, sizeof(buf), "Umid: %.0f%%", getUmidade());
    texto(buf, DIR_X + 18, 222, BRANCO, PAINEL, 2, TL_DATUM, DIR_W - 30);
}

// ============================================================
// CONFIGURAÇÃO DOS BOTÕES
// ============================================================
void telaIniciar() {
    tft.init();

    // 480 x 320
    tft.setRotation(1);
    tft.setTouch(calData);
    tft.fillScreen(FUNDO);

    // Teclado numérico (painel esquerdo)
    const int margem = 8;
    const int topo = 24;
    const int largura = 82;
    const int altura = 58;
    const int espaco = 8;

    const char* rotulos[12] = {
        "1", "2", "3",
        "4", "5", "6",
        "7", "8", "9",
        "C", "0", "<"
    };

    for (int i = 0; i < 12; i++) {
        int coluna = i % 3;
        int linha = i / 3;
        teclado[i].x = margem + coluna * (largura + espaco);
        teclado[i].y = topo + linha * (altura + espaco);
        teclado[i].w = largura;
        teclado[i].h = altura;
        teclado[i].rotulo = rotulos[i];
    }

    // Botões do painel direito
    botaoEnviar      = { DIR_X + 14, 258, DIR_W - 28, 50, "ENVIAR" };
    botaoInterromper = { DIR_X + 14, 258, DIR_W - 28, 50, "INTERROMPER" };
    botaoNovaDosagem = { DIR_X + 14, 258, DIR_W - 28, 50, "NOVA DOSAGEM" };
    botaoClique      = { DIR_X + 14, 258, DIR_W - 28, 50, "CLIQUE" };
    botaoTrocarGrao  = { DIR_X + 14, 6,   DIR_W - 28, 32, rotuloGrao };

    // Botões dos grãos (grade 2 x 2 no painel esquerdo)
    for (int i = 0; i < N_GRAOS; i++) {
        botoesGraos[i].x = 8 + (i % 2) * 140;
        botoesGraos[i].y = 40 + (i / 2) * 122;
        botoesGraos[i].w = 124;
        botoesGraos[i].h = 110;
        botoesGraos[i].rotulo = graoPerfil(i).nome;
    }
}

void telaDesenharAbertura() {
    tft.fillScreen(FUNDO);
    texto("DISPENSER DE GRAOS", TELA_W / 2, 125, BRANCO, FUNDO, 3, MC_DATUM);
    texto("Iniciando balanca...", TELA_W / 2, 180, CINZA_TEXTO, FUNDO, 2, MC_DATUM);
}

// ============================================================
// TELA 0 — ESCOLHA DO GRÃO
// ============================================================
void telaAtualizarBotaoClique(bool cliqueAtivo) {
    botaoClique.rotulo = cliqueAtivo ? "CLIQUE: ON" : "CLIQUE: OFF";
    botao(botaoClique, cliqueAtivo ? VERDE_OK : CINZA_BOTAO, BRANCO, 2);
}

void telaDesenharGraos(bool cliqueAtivo, bool balancaCalibrada) {
    tft.fillScreen(FUNDO);
    desenharPainelDireito();

    texto("ESCOLHA O GRAO", ESQ_W / 2, 20, BRANCO, FUNDO, 2, MC_DATUM);

    for (int i = 0; i < N_GRAOS; i++) {
        const PerfilGrao& p = graoPerfil(i);
        const Botao& b = botoesGraos[i];
        tft.fillRoundRect(b.x, b.y, b.w, b.h, 14, p.cor);
        tft.drawRoundRect(b.x, b.y, b.w, b.h, 14, BRANCO);
        texto(p.nome, b.x + b.w / 2, b.y + b.h / 2, p.corTexto, p.cor, 2, MC_DATUM);
    }

    texto("SELECAO", DIR_X + 18, 18, BRANCO, PAINEL, 2);
    texto("Toque em um grao", DIR_X + 18, 58, CINZA_TEXTO, PAINEL, 1);

    if (!balancaCalibrada) {
        texto("BALANCA NAO CALIBRADA", DIR_X + 18, 90, AMARELO, PAINEL, 1);
        texto("Veja o README", DIR_X + 18, 104, CINZA_TEXTO, PAINEL, 1);
    }

    telaAtualizarStatusBar();
    telaAtualizarBotaoClique(cliqueAtivo);
}

int telaLerToqueGraos(int &grao) {
    uint16_t tx, ty;
    if (!tft.getTouch(&tx, &ty)) return 0;
    if (millis() - ultimoToqueGraos < DEBOUNCE_TOQUE_MS) return 0;

    for (int i = 0; i < N_GRAOS; i++) {
        if (toqueDentroDe(botoesGraos[i], tx, ty)) {
            ultimoToqueGraos = millis();
            grao = i;
            return 1;
        }
    }

    if (toqueDentroDe(botaoClique, tx, ty)) {
        ultimoToqueGraos = millis();
        return 2;
    }

    return 0;
}

// ============================================================
// VISOR DA QUANTIDADE
// ============================================================
static void atualizarVisorValor() {
    tft.fillRoundRect(DIR_X + 12, 58, DIR_W - 24, 52, 14, CINZA_CLARO);
    tft.drawRoundRect(DIR_X + 12, 58, DIR_W - 24, 52, 14, BRANCO);

    texto(
        valorDigitado[0] ? valorDigitado : "0",
        DIR_X + DIR_W / 2,
        84,
        TFT_BLACK,
        CINZA_CLARO,
        3,
        MC_DATUM
    );
}

void telaMostrarAvisoEntrada(const char* msg, bool erro) {
    texto(msg, DIR_X + DIR_W / 2, 124, erro ? VERMELHO : CINZA_TEXTO, PAINEL, 1, MC_DATUM, DIR_W - 16);
}

// ============================================================
// TELA 1 — ENTRADA
// ============================================================
void telaDesenharEntrada(int grao) {
    const PerfilGrao& perfil = graoPerfil(grao);

    tft.fillScreen(FUNDO);
    desenharPainelDireito();

    // Grão escolhido (toque para trocar)
    snprintf(rotuloGrao, sizeof(rotuloGrao), "%s >", perfil.nome);
    botao(botaoTrocarGrao, perfil.cor, perfil.corTexto, 2);

    texto("Quantidade (g):", DIR_X + 12, 44, BRANCO, PAINEL, 1);

    valorDigitado[0] = '\0';
    atualizarVisorValor();

    char faixa[32];
    snprintf(faixa, sizeof(faixa), "Faixa: %d a %d g", PESO_MIN_G, PESO_MAX_G);
    telaMostrarAvisoEntrada(faixa, false);

    telaAtualizarStatusBar();

    // Teclado
    for (int i = 0; i < 12; i++) {
        uint16_t cor = CINZA_BOTAO;
        uint16_t corTexto = BRANCO;

        if (i == 9) {            // C = amarelo
            cor = AMARELO;
            corTexto = TFT_BLACK;
        }
        if (i == 11) {           // Apagar = vermelho
            cor = VERMELHO;
        }
        botao(teclado[i], cor, corTexto, 2);
    }

    // Enviar = verde
    botao(botaoEnviar, VERDE_OK, BRANCO, 2);
}

// ============================================================
// LEITURA DO TOUCH — ENTRADA
// ============================================================
int telaLerToqueEntrada(int &valor) {
    uint16_t tx, ty;
    if (!tft.getTouch(&tx, &ty)) return 0;
    if (millis() - ultimoToqueEntrada < DEBOUNCE_TOQUE_MS) return 0;

    size_t n = strlen(valorDigitado);

    // 1 a 9
    for (int i = 0; i < 9; i++) {
        if (toqueDentroDe(teclado[i], tx, ty)) {
            ultimoToqueEntrada = millis();
            valor = i + 1;
            if (n < 3) {
                valorDigitado[n] = (char)('1' + i);
                valorDigitado[n + 1] = '\0';
            }
            atualizarVisorValor();
            return 1;
        }
    }

    // C
    if (toqueDentroDe(teclado[9], tx, ty)) {
        ultimoToqueEntrada = millis();
        valorDigitado[0] = '\0';
        atualizarVisorValor();
        return 2;
    }

    // 0
    if (toqueDentroDe(teclado[10], tx, ty)) {
        ultimoToqueEntrada = millis();
        valor = 0;
        if (n > 0 && n < 3) {
            valorDigitado[n] = '0';
            valorDigitado[n + 1] = '\0';
        }
        atualizarVisorValor();
        return 1;
    }

    // Apagar
    if (toqueDentroDe(teclado[11], tx, ty)) {
        ultimoToqueEntrada = millis();
        if (n > 0) valorDigitado[n - 1] = '\0';
        atualizarVisorValor();
        return 3;
    }

    // Enviar
    if (toqueDentroDe(botaoEnviar, tx, ty) && n > 0) {
        ultimoToqueEntrada = millis();
        valor = atoi(valorDigitado);
        return 4;
    }

    // Trocar grão
    if (toqueDentroDe(botaoTrocarGrao, tx, ty)) {
        ultimoToqueEntrada = millis();
        return 5;
    }

    return 0;
}

// ============================================================
// TELA 2 — DOSAGEM
// ============================================================
void telaDesenharDosagem(float pesoAlvo, int grao) {
    tft.fillScreen(FUNDO);
    ultimoPreenchido = -1;

    // Painel direito
    desenharPainelDireito();

    texto("DOSAGEM", DIR_X + 18, 18, BRANCO, PAINEL, 2);
    texto("Alvo:", DIR_X + 18, 58, BRANCO, PAINEL, 2);

    char alvo[24];
    snprintf(alvo, sizeof(alvo), "%.0f g", pesoAlvo);
    texto(alvo, DIR_X + 88, 58, VERDE, PAINEL, 2);

    texto(graoPerfil(grao).nome, DIR_X + 18, 92, BRANCO, PAINEL, 2);

    telaAtualizarStatusBar();

    // Botão parar
    botao(botaoInterromper, VERMELHO, BRANCO, 2);

    // Painel esquerdo
    texto("DOSANDO...", ESQ_W / 2, 25, BRANCO, FUNDO, 2, MC_DATUM);
    texto("Peso atual", ESQ_W / 2, 65, CINZA_TEXTO, FUNDO, 2, MC_DATUM);
    texto("0.0 g", ESQ_W / 2, 120, BRANCO, FUNDO, 4, MC_DATUM, ESQ_W - 20);

    // Barra vazia
    tft.drawRoundRect(25, 165, ESQ_W - 50, 30, 10, BRANCO);

    texto("Iniciando...", ESQ_W / 2, 220, CINZA_TEXTO, FUNDO, 2, MC_DATUM, ESQ_W - 20);

    tft.drawLine(0, 250, ESQ_W, 250, 0x39E7);
    texto("Toque em INTERROMPER para parar", ESQ_W / 2, 280, CINZA_TEXTO, FUNDO, 1, MC_DATUM);
}

// ============================================================
// ATUALIZA PESO DURANTE A DOSAGEM
// ============================================================
void telaAtualizarPesoDosagem(float pesoAtual, float pesoAlvo, const char* fase) {
    float exibido = pesoAtual < 0.0f ? 0.0f : pesoAtual;

    // Peso
    char peso[24];
    snprintf(peso, sizeof(peso), "%.1f g", exibido);
    texto(peso, ESQ_W / 2, 120, BRANCO, FUNDO, 4, MC_DATUM, ESQ_W - 20);

    // Progresso
    float progresso = 0.0f;
    if (pesoAlvo > 0) {
        progresso = constrain(exibido / pesoAlvo, 0.0f, 1.0f);
    }

    const int barraX = 25;
    const int barraY = 165;
    const int barraW = ESQ_W - 50;
    const int barraH = 30;
    int preenchido = (int)((barraW - 4) * progresso);

    // A barra só é redesenhada quando muda (evita piscar)
    if (preenchido != ultimoPreenchido) {
        ultimoPreenchido = preenchido;

        tft.fillRoundRect(barraX, barraY, barraW, barraH, 10, CINZA_ESCURO);
        tft.drawRoundRect(barraX, barraY, barraW, barraH, 10, BRANCO);

        if (preenchido > 0) {
            tft.fillRoundRect(barraX + 2, barraY + 2, preenchido, barraH - 4, 8, VERDE);
        }

        char porcentagem[16];
        snprintf(porcentagem, sizeof(porcentagem), "%.0f%%", progresso * 100.0f);
        texto(porcentagem, ESQ_W / 2, 180, BRANCO, FUNDO, 1, MC_DATUM);
    }

    // Fase
    texto(fase, ESQ_W / 2, 220, pesoAtual >= pesoAlvo ? VERDE : CINZA_TEXTO, FUNDO, 2, MC_DATUM, ESQ_W - 20);
}

// ============================================================
// BOTÃO INTERROMPER
// ============================================================
bool telaBotaoInterromperPressionado() {
    uint16_t tx, ty;
    if (!tft.getTouch(&tx, &ty)) return false;
    if (millis() - ultimoToqueDosagem < DEBOUNCE_TOQUE_MS) return false;

    if (toqueDentroDe(botaoInterromper, tx, ty)) {
        ultimoToqueDosagem = millis();
        return true;
    }
    return false;
}

// ============================================================
// TELA 3 — RESULTADO
// ============================================================
void telaDesenharResultado(MotivoFim motivo, float obtido, float solicitado, int complementos, int grao) {
    bool ok = (motivo == FIM_OK);

    const char* titulo = "DOSAGEM FINALIZADA";
    const char* status = "Status: OK";
    const char* nota = "";
    uint16_t corTitulo = VERDE;
    char notaBuf[40];

    switch (motivo) {
        case FIM_OK:
            snprintf(notaBuf, sizeof(notaBuf), "Dentro da tolerancia (+/- %.0f g)", TOLERANCIA_G);
            nota = notaBuf;
            break;
        case FIM_FORA_TOLERANCIA:
            status = "Status: ATENCAO";
            corTitulo = AMARELO;
            snprintf(notaBuf, sizeof(notaBuf), "Fora da tolerancia de +/- %.0f g", TOLERANCIA_G);
            nota = notaBuf;
            break;
        case FIM_INTERROMPIDA:
            titulo = "DOSAGEM INTERROMPIDA";
            status = "Status: PARADO";
            corTitulo = AMARELO;
            nota = "Dosagem parada pelo usuario";
            break;
        case FIM_SOBRECARGA:
            titulo = "SOBRECARGA NA BALANCA";
            status = "Status: ERRO";
            corTitulo = VERMELHO;
            nota = "Peso acima do limite da celula";
            break;
    }

    tft.fillScreen(FUNDO);

    // Painel direito
    desenharPainelDireito();

    texto("RESULTADO", DIR_X + 18, 18, BRANCO, PAINEL, 2);
    texto(status, DIR_X + 18, 65, ok ? VERDE : corTitulo, PAINEL, 2);
    texto(graoPerfil(grao).nome, DIR_X + 18, 92, BRANCO, PAINEL, 2);

    if (complementos > 0) {
        char c[24];
        snprintf(c, sizeof(c), "Complementos: %d", complementos);
        texto(c, DIR_X + 18, 118, CINZA_TEXTO, PAINEL, 1);
    }

    telaAtualizarStatusBar();

    // Botão nova dosagem
    botao(botaoNovaDosagem, AZUL, BRANCO, 1);

    // Painel esquerdo
    texto(titulo, ESQ_W / 2, 28, corTitulo, FUNDO, 2, MC_DATUM);
    texto("Peso obtido", ESQ_W / 2, 75, CINZA_TEXTO, FUNDO, 2, MC_DATUM);

    char buf[40];
    snprintf(buf, sizeof(buf), "%.1f g", obtido < 0.0f ? 0.0f : obtido);
    texto(buf, ESQ_W / 2, 115, BRANCO, FUNDO, 4, MC_DATUM);

    snprintf(buf, sizeof(buf), "Solicitado: %.0f g", solicitado);
    texto(buf, ESQ_W / 2, 165, BRANCO, FUNDO, 2, MC_DATUM);

    snprintf(buf, sizeof(buf), "Variacao: %+.1f g", obtido - solicitado);
    texto(buf, ESQ_W / 2, 200, ok ? VERDE : AMARELO, FUNDO, 2, MC_DATUM);

    tft.drawLine(20, 235, ESQ_W - 20, 235, 0x39E7);
    texto(nota, ESQ_W / 2, 270, CINZA_TEXTO, FUNDO, 1, MC_DATUM);
}

// ============================================================
// BOTÃO NOVA DOSAGEM
// ============================================================
bool telaBotaoNovaDosagemPressionado() {
    uint16_t tx, ty;
    if (!tft.getTouch(&tx, &ty)) return false;
    if (millis() - ultimoToqueResultado < DEBOUNCE_TOQUE_MS) return false;

    if (toqueDentroDe(botaoNovaDosagem, tx, ty)) {
        ultimoToqueResultado = millis();
        return true;
    }
    return false;
}
