# Telluris AI

Sistema de monitoramento agrícola com inteligência artificial embarcado em ESP32. Coleta dados de solo e clima, exibe em painel web responsivo e gera análises agronômicas via modelos de linguagem (NVIDIA NIM / Google Gemini).

---

## Visão Geral

O Telluris AI transforma um ESP32 num hub de monitoramento de campo autônomo. Ele lê sensores de solo e ar, armazena um histórico de campanhas, serve um painel web via Wi-Fi e consulta LLMs para gerar recomendações de irrigação, alertas de saúde do solo e análises agronômicas contextualizadas.

**Principais funcionalidades:**
- Leitura de 5 parâmetros agronômicos com filtragem por mediana
- Painel web embutido (HTML/CSS/JS) servido pelo próprio ESP32
- Campanhas de monitoramento configuráveis (intervalo + duração)
- Histórico de 48 leituras em RAM RTC (sobrevive ao deep sleep)
- Previsão do tempo via Open-Meteo (sem chave de API)
- Alertas automáticos de irrigação baseados em umidade do solo + previsão de chuva
- Análise por IA: NVIDIA NIM ou Google Gemini 2.0 Flash
- Deep sleep entre leituras para uso em campo com bateria
- Display OLED com 3 páginas de informação

---

## Hardware

### Placa
**ESP32 DOIT DevKit v1** (ou equivalente com ESP32-WROOM-32)

### Pinagem Completa

| Componente | GPIO | Tipo | Observação |
|---|---|---|---|
| Sensor capacitivo de umidade do solo | **34** | ADC entrada (input-only) | ADC1_CH6 — 12 bits, 0–3,3 V |
| DS18B20 — temperatura do solo | **5** | OneWire data | Resistor 4,7 kΩ entre data e 3,3 V |
| Gate MOSFET — energia DS18B20 | **4** | Saída digital | LOW = sensor desligado |
| DHT11 — temperatura e umidade do ar | **17** | Digital (UART2 TX) | |
| Sensor CE / condutividade elétrica | **33** | ADC entrada | ADC1_CH5 |
| Gate MOSFET — energia sensor CE | **18** | Saída digital | Sensor energizado só durante amostragem |
| OLED SSD1306 128×64 — SDA | **21** | I2C SDA | Endereço 0x3C |
| OLED SSD1306 128×64 — SCL | **22** | I2C SCL | |
| Botão — mudar página OLED + wake | **15** | Entrada pull-up | Acorda o ESP32 do deep sleep (EXT0) |
| Botão — parar monitoramento | **23** | Entrada pull-up | |

> Todos os botões são **ativos em LOW** (pull-up interno habilitado).

### Diagrama de Conexão Simplificado

```
ESP32 DevKit v1
                        ┌─────────────────────┐
                 EN ────┤ EN             D23   ├──── BTN_MONITOR (parar)
   SOLO (ADC) ── D34 ───┤ VP/D36         D22   ├──── OLED SCL
                D39 ────┤ VN/D39         TX0   ├──
   (livre) ──── D35 ────┤ D34            RX0   ├──
   (livre) ──── D32 ────┤ D35            D21   ├──── OLED SDA
   CE (ADC) ─── D33 ────┤ D32            D19   ├──
                D25 ────┤ D33            D18   ├──── MOSFET CE
                D26 ────┤ D25            D5    ├──── DS18B20 DATA
                D27 ────┤ D26        TX2/D17   ├──── DHT11
                D14 ────┤ D27        RX2/D16   ├──
                D12 ────┤ D14            D4    ├──── MOSFET DS18B20
                D13 ────┤ D12            D2    ├──
                GND ────┤ D13            D15   ├──── BTN_PAGINA (wake EXT0)
                VIN ────┤ GND            3V3   ├──── 3V3 (sensores + OLED)
                        └─────────────────────┘
Lado direito (tudo o que é digital) → botões, OLED e MOSFETs.
Lado esquerdo → só os 2 sensores analógicos (SOLO/D34 e CE/D33),
que exigem ADC1 e por isso não podem ir para o outro lado.
```

---

## Software

### Pré-requisitos
- [PlatformIO](https://platformio.org/) (CLI ou extensão VS Code)
- Python 3.x (dependência do PlatformIO)

### Compilar e Gravar

```bash
# Clonar o repositório
git clone https://github.com/SEU_USUARIO/Telluris_AI.git
cd Telluris_AI

# Compilar
pio run

# Gravar na placa (ajuste a porta se necessário)
pio run --target upload

# Monitorar serial
pio device monitor --baud 115200
```

### Dependências (gerenciadas pelo PlatformIO)

| Biblioteca | Versão | Uso |
|---|---|---|
| bblanchon/ArduinoJson | ^7.2.2 | Serialização JSON (API, NVS, WebServer) |
| paulstoffregen/OneWire | ^2.3.8 | Protocolo 1-Wire para DS18B20 |
| milesburton/DallasTemperature | ^4.0.6 | Driver temperatura DS18B20 |
| adafruit/DHT sensor library | ^1.4.7 | Driver DHT11 |
| adafruit/Adafruit GFX Library | ^1.12.6 | Renderização gráfica OLED |
| adafruit/Adafruit SSD1306 | ^2.5.17 | Driver display SSD1306 |

---

## Primeiro Uso

1. **Grave o firmware** na placa.
2. **Ligue o ESP32.** Na inicialização ele cria a rede Wi-Fi `TellurisAI` com uma senha aleatória gerada uma única vez e salva na memória NVS.
3. **Veja a senha** no display OLED (página 2 — botão de página).
4. **Conecte** um celular ou computador ao Wi-Fi `TellurisAI`.
5. **Abra** `http://192.168.4.1` no navegador.
6. *(Opcional)* No painel, configure o Wi-Fi externo para obter previsão do tempo e acesso à IA pela internet.

### Configurar Chaves de API (IA)

No painel web, vá à seção **Configurações** e insira suas chaves:
- **NVIDIA NIM:** obtenha em [build.nvidia.com](https://build.nvidia.com)
- **Google Gemini:** obtenha em [aistudio.google.com](https://aistudio.google.com)

As chaves são armazenadas somente na memória flash NVS do ESP32, nunca no código-fonte.

### Calibrar Sensor de Umidade do Solo

1. Insira o sensor num local completamente **seco** → clique em **Calibrar Seco** no painel.
2. Insira o sensor em água ou solo **saturado** → clique em **Calibrar Úmido**.
3. Os valores são salvos na NVS e usados a partir da próxima leitura.

---

## Painel Web

O firmware serve um painel web completo diretamente do ESP32 (sem servidor externo).

### Funcionalidades do Painel

| Seção | Descrição |
|---|---|
| Gauges em tempo real | Umidade do solo, temperatura do solo, temperatura do ar, umidade do ar |
| Gráfico de tendência | Canvas JS — últimas 12 leituras de umidade do solo |
| Monitoramento | Configura intervalo (5 min–8 h) e duração (1 h–30 dias), inicia/para campanha |
| Previsão do tempo | Condição atual, previsão horária 24 h, previsão diária 7 dias (Open-Meteo) |
| Alertas de irrigação | Geração automática com base em umidade + chuva prevista |
| Histórico | Tabela expansível com todas as leituras da campanha |
| Análise IA | Botão para consultar LLM com contexto agronômico completo |
| Configurações | Wi-Fi externo, chaves de API, localização, calibração do solo |

### Endpoints REST

| Método | Rota | Descrição | Auth |
|---|---|---|---|
| GET | `/` | Painel HTML completo | — |
| GET | `/csrf` | Token de autenticação | — |
| GET | `/sensores` | Leitura atual (JSON) | — |
| GET | `/historico` | Histórico da campanha (JSON) | — |
| GET | `/previsao` | Previsão + alertas de irrigação | — |
| GET | `/wifi-status` | Status da conexão Wi-Fi | — |
| GET | `/status-monitoramento` | Progresso da campanha | — |
| GET | `/status-api` | Modelos de IA configurados | — |
| POST | `/ia` | Consulta ao LLM | X-Auth-Token |
| POST | `/config-monitoramento` | Configura intervalo e duração | X-Auth-Token |
| POST | `/parar-monitoramento` | Para campanha ativa | X-Auth-Token |
| POST | `/conectar-wifi` | Conecta ao Wi-Fi externo | X-Auth-Token |
| POST | `/config-api` | Salva chaves de IA | X-Auth-Token |
| POST | `/config-clima` | Define localização (cidade ou lat/lon) | X-Auth-Token |
| POST | `/calibrar-solo` | Captura ponto de calibração | X-Auth-Token |

---

## Display OLED

O display SSD1306 128×64 exibe três páginas, alternadas pelo botão **GPIO 15**.

| Página | Conteúdo |
|---|---|
| 1 — Leituras | Umidade e temp. do solo, umidade e temp. do ar, CE e horário da última leitura |
| 2 — Rede | SSID, senha, IP do AP e status do Wi-Fi |
| 3 — Monitoramento | Status da campanha, leituras (X/Y), intervalo, contagem regressiva |

O display apaga automaticamente após 60 segundos de inatividade. O botão **GPIO 15** religa e também acorda o ESP32 do deep sleep.

---

## Gerenciamento de Energia

O ESP32 entra em **deep sleep** entre leituras agendadas quando:
- O display está apagado
- Nenhum cliente Wi-Fi está conectado ao AP

Durante o deep sleep:
- Sensores são desligados via gates MOSFET
- Wi-Fi é desabilitado
- O histórico e a agenda são preservados na **RAM RTC**
- O dispositivo acorda pelo timer ou pelo botão GPIO 15

---

## Arquitetura do Firmware

```
Telluris_AI/
├── src/
│   └── main.cpp          # Firmware principal
├── include/
│   └── telluris_panel.h  # Painel web embutido (HTML/CSS/JS)
├── arduino ide/          # Versão para Arduino IDE
│   ├── Telluris_AI.ino   #   sketch (mesmo código do main.cpp)
│   └── telluris_panel.h  #   cópia do painel web
└── platformio.ini        # Configuração de build e dependências
```

**Fluxo principal:**
1. `setup()` — inicializa sensores, OLED, NVS, Wi-Fi AP, WebServer, rotas REST
2. `loop()` — gerencia botões, agenda de leituras, timeout do display, deep sleep
3. Leituras — 5 amostras com mediana, 12 s por ciclo completo
4. Campanhas — armazenadas em buffer circular na RAM RTC (máx. 48 leituras)
5. Análises IA — até 5 armazenadas na RAM RTC (800 chars cada)

---

## Segurança

- Senha do AP gerada aleatoriamente no primeiro boot (salva na NVS)
- Token CSRF gerado aleatoriamente no primeiro boot (salva na NVS)
- Rotas sensíveis protegidas pelo header `X-Auth-Token`
- Chaves de IA armazenadas na NVS, nunca hardcoded
- **Limitação conhecida:** validação de certificados TLS desabilitada nas chamadas HTTPS externas (`setInsecure()`). Adequado para rede local de campo; não recomendado para ambientes de alta segurança.

---

## Licença

MIT License — veja o arquivo [LICENSE](LICENSE) para detalhes.

---

## Autor

Desenvolvido por **Murilo Bech** — estudante de Ensino Médio com foco em tecnologia agrícola e sistemas embarcados.
