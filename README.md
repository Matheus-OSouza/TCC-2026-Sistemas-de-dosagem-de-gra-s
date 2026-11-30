# Dispenser Automático de Grãos — programa completo

## 1. Instalação
1. Coloque **todos** os arquivos desta pasta numa pasta chamada exatamente `DispenserDosador`
   (o nome da pasta precisa ser igual ao do `.ino`). Não misture com arquivos de versões antigas
   (`Simulador.*`, `Motor.*` antigos etc.).
2. Bibliotecas (Gerenciador de Bibliotecas): **TFT_eSPI** (já configurada), **HX711** (Bogdan Necula),
   **DHT sensor library** (Adafruit) + **Adafruit Unified Sensor**. A `Preferences` já vem com o pacote ESP32.
3. Placa: ESP32 Dev Module. O código funciona com as versões 2.x e 3.x do pacote ESP32.

## 2. Calibração da balança
O fator calibrado já está no `Config.h` (`FATOR_CALIBRACAO_PADRAO`, sinal negativo é normal).
Se um fator já tinha sido salvo na memória flash, ele vale no lugar do `Config.h`. Para garantir este valor,
envie uma vez pelo Monitor Serial (115200, "Nova linha"):

    f-817.3577

Confira com `p`: coloque um objeto de peso conhecido e veja se o peso bate. Para recalibrar, deixe a balança
vazia, envie `t`, coloque um peso conhecido e envie `c<peso>` (ex.: `c100`).

## 3. Como a dosagem funciona
1. **Escolha o grão** → digite a quantidade (30 a 750 g) → **ENVIAR**.
   Coloque o recipiente na balança **antes** de enviar: ela é zerada ao iniciar.
2. **Fase rápida** até faltar uma pequena margem; depois **fase de precisão** (rosca mais lenta, microstepping 1/16).
3. O motor para **antes** do alvo, descontando a **queda** do material que ainda está caindo.
4. Espera o peso estabilizar (3 s). Se ficar a mais de ±1 g do alvo e tiver faltado material, faz até
   **3 complementos** (pequenos giros calculados a partir dos g/volta medidos na própria dosagem, sem nunca ultrapassar).
5. **Aprendizado:** a cada dosagem o sistema mede quanto ainda caiu depois que o motor parou e ajusta a queda
   daquele grão (salva na flash). As primeiras dosagens de cada grão são as menos precisas.

Se a rosca girar sem o peso subir (reservatório vazio ou travada), ela continua girando até você tocar em
**INTERROMPER**. Há uma proteção de sobrecarga: acima de 1000 g sobre a célula a dosagem é abortada.

## 4. Comandos pela serial (`h` mostra a lista)
| Comando | Função |
|---|---|
| `p` | peso, leitura bruta e fator |
| `t` | tara (balança vazia) |
| `c<peso>` | calibra com peso conhecido (ex.: `c100`) |
| `q` | queda aprendida de cada grão |
| `z` | volta as quedas ao valor inicial |
| `m<voltas>` | gira a rosca N voltas (teste do motor, ex.: `m2`) |

## 5. Registro para o TCC
Cada dosagem imprime uma linha começando com `CSV,` (o cabeçalho sai ao ligar, como `CSV_HEADER,`):
grão, alvo, obtido, erro, duração, complementos, queda usada, queda nova, temperatura, umidade e motivo.
Copie essas linhas para uma planilha e calcule o erro médio por grão.

## 6. O que ajustar na bancada
- `Graos.cpp`: velocidades (RPM) e queda inicial de cada grão — valores iniciais são **estimativas**.
- `Config.h`: `MICROSTEP_RAPIDO`, `TOLERANCIA_G`, `ZONA_LENTA_*`, `STABILIZATION_*`, limites de peso.
- `MOTOR_DIRECAO`: inverta para `LOW` se a rosca girar ao contrário.
- `BUZZER_NIVEL_LIGADO`: `LOW` para módulo low level trigger (o seu). `BUZZER_CLIQUE_MS`: duração do bip a cada toque.

## 7. Pontos de atenção
- **Buzzer:** módulo low level trigger alimentado em **3.3V** (em 5V ele ficava ligado o tempo todo).
- **Sem pino ENABLE:** o motor fica sempre energizado (segura torque e esquenta). Ajuste o Vref do A4988
  à corrente do seu motor.
- O texto do painel direito foi encurtado ("Temp:" e "Umid:") para caber nos 200 px sem cortar.
- **Pinagem:** o `Pinos.h` segue o mapa fechado: DHT11 GPIO14, HC-SR04 TRIG 27 / ECHO 34, HX711 DT 32 / SCK 33,
  buzzer GPIO13. Não há botão físico de emergência.
