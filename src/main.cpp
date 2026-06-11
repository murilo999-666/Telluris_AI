// ═══════════════════════════════════════════════════════════════
//  Telluris AI — ESP32 · v2
//  Deep Sleep · OLED SSD1306 · Sensor CE · Mediana 5x · NVS
//
//  Pinos:
//    Umidade solo (ADC1) : GPIO 34  input-only, funciona com WiFi
//    CE sinal      (ADC1): GPIO 35  input-only, analógico 4095
//    DS18B20 pwr MOSFET  : GPIO  4
//    DS18B20 data        : GPIO  5
//    DHT11               : GPIO 17 (TX2)
//    CE pwr MOSFET       : GPIO 18
//    OLED I2C            : SDA=21  SCL=22 (padrão ESP32)
//
//  Botões (ligar entre o pino e o GND — pull-up interno, sem resistor):
//    DISPLAY GPIO 25 : liga/desliga o display · acorda do deep sleep (wake ext0)
//    LER     GPIO 19 : leitura imediata dos sensores (não conta na campanha)
//    PÁGINA  GPIO 23 : alterna páginas do OLED (Leituras → Rede → Monitor)
//    MONITOR GPIO 26 : toque = inicia monitoramento (última config)
//                      segurar 3s = PARA o monitoramento
//
//  ⚠ A pinagem acima reflete EXATAMENTE os #define abaixo e o pino de
//    wake (esp_sleep_enable_ext0_wakeup em GPIO 25). Confira a montagem
//    física: o botão que acorda o ESP32 fica no GPIO 25 (não no GPIO 0).
//  ⚠ Durante o deep sleep só o botão do GPIO 25 acorda o ESP32 (wake ext0).
//    Os demais botões funcionam com o aparelho acordado.
//  ⚠ ADC2 (GPIOs 0,2,4,12-15,25-27) NÃO funciona com WiFi ligado.
//    Por isso solo e CE ficam em ADC1 (32-39).
//
//  ⚠ SEGURANÇA: as chaves de API NÃO ficam mais no código. São gravadas
//    na NVS em runtime pela página de configuração (rota protegida por
//    token). Se você usou as chaves antigas que estavam aqui, REVOGUE-AS.
// ═══════════════════════════════════════════════════════════════

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <DHT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <time.h>
#include <math.h>
#include <Preferences.h>
#include "esp_sleep.h"
#include "driver/rtc_io.h"
#include "driver/gpio.h"    // gpio_hold_en / gpio_deep_sleep_hold_* (gates no sleep)
#include "esp_task_wdt.h"   // alimentar o watchdog durante operações longas
#include "esp_random.h"     // gerar senha de AP e token aleatórios
#include "telluris_panel.h"

// ── Pinos ────────────────────────────────────────────────────────
#define SOIL_MOIST_PIN  34   // ADC1_CH6 — sensor capacitivo (input-only)
#define DS18B20_PWR      4   // gate MOSFET — alimentação DS18B20
#define DS18B20_PIN      5   // data OneWire DS18B20
#define DHT_PIN         17   // TX2 — DHT11
#define DHTTYPE         DHT11
#define CE_PWR          18   // gate MOSFET — alimentação sensor CE
#define CE_PIN          35   // ADC1_CH7 — sinal CE analógico (input-only)
#define DISPLAY_TRIG    25   // botão — liga/desliga display + acorda do sleep (wake ext0)
#define BTN_LER         19   // botão — leitura imediata
#define BTN_PAGINA      23   // botão — alterna páginas do OLED
#define BTN_MONITOR     26   // botão — inicia (toque) / para (3s) monitoramento

#define DISPLAY_TIMEOUT_MS 60000UL   // OLED desliga sozinho após 60s

// ── OLED SSD1306 128×64 I2C ──────────────────────────────────────
#define OLED_W    128
#define OLED_H     64
#define OLED_ADDR 0x3C
Adafruit_SSD1306 oled(OLED_W, OLED_H, &Wire, -1);
bool oledIniciado = false;

// ── Calibração solo capacitivo (12 bits: 0–4095) ─────────────────
// Carregada da NVS em runtime — configurável pelo painel.
// Defaults = valores antigos de 10 bits (820/310) escalados ×4 p/ 12 bits.
// IMPORTANTE: como o ADC agora roda em 12 bits, RECALIBRE pelo painel
// (botões "capturar seco / úmido") para o seu sensor e solo.
int SOLO_SECO  = 3280;   // leitura ADC com o sensor no ar / solo seco
int SOLO_UMIDO = 1240;   // leitura ADC com o sensor em solo saturado

// ── AP ──────────────────────────────────────────────────────────
// SSID fixo; senha gerada aleatoriamente por dispositivo na 1ª inicialização
// e guardada na NVS. Mostrada apenas no OLED (acesso físico local).
const char* AP_SSID = "TellurisAI";
String      apPass  = "";

// ── Chaves de API (NUNCA no código) ──────────────────────────────
// Carregadas da NVS em runtime pela rota /config-api (protegida por token).
String NVIDIA_KEY = "";
String GEMINI_KEY = "";

// ── Token de autenticação (CSRF) ─────────────────────────────────
// Gerado por dispositivo na 1ª inicialização, guardado na NVS.
// Exigido no header X-Auth-Token das rotas que alteram estado / gastam API.
String authToken = "";

// ── Hardware ─────────────────────────────────────────────────────
OneWire           oneWire(DS18B20_PIN);
DallasTemperature sensors(&oneWire);
DHT               dht(DHT_PIN, DHTTYPE);
WebServer         server(80);

// ── RTC RAM — sobrevive deep sleep ───────────────────────────────
RTC_DATA_ATTR uint32_t intervaloMinutos  = 60;
RTC_DATA_ATTR uint32_t duracaoHoras      = 24;
RTC_DATA_ATTR uint32_t leiturasFeitasRTC = 0;
RTC_DATA_ATTR uint32_t leiturasTotaisRTC = 0;
RTC_DATA_ATTR bool     monitorandoRTC    = false;
RTC_DATA_ATTR time_t   proxLeituraEpoch  = 0;   // quando será a próxima leitura
                                                 // (sobrevive sleep — mantém o
                                                 //  cronograma se o botão acordar
                                                 //  o ESP32 antes da hora)

#define MAX_LEITURAS 48
#define MAX_ANALISES  5

struct Leitura {
  char  horario[16];
  float umidSolo;
  float tempSolo;
  float tempAr;
  float umidAr;
  float ce;
};

struct Analise {
  char horario[16];
  char texto[512];   // grande o bastante p/ a resposta da IA (truncada em UTF-8 seguro)
};

// Todos em RTC RAM — sobrevivem deep sleep
RTC_DATA_ATTR Leitura histLeituras[MAX_LEITURAS];
RTC_DATA_ATTR int     numLeituras  = 0;
RTC_DATA_ATTR int     idxLeituras  = 0;
RTC_DATA_ATTR Analise histAnalises[MAX_ANALISES];
RTC_DATA_ATTR int     numAnalises  = 0;
RTC_DATA_ATTR int     idxAnalises  = 0;

// Garante que o histórico cabe na RTC slow RAM (8 KB no ESP32 clássico).
// Se estourar, o linker falharia de forma confusa — melhor avisar aqui.
static_assert(sizeof(histLeituras) + sizeof(histAnalises) < 6144,
  "Historico em RTC RAM grande demais — reduza MAX_LEITURAS/MAX_ANALISES ou texto[]");

// ── Estado atual ─────────────────────────────────────────────────
float ultimaUmidSolo = -1, ultimaTempSolo = -1;
float ultimaTempAr   = -1, ultimaUmidAr   = -1;
float ultimaCE       = -1;

// ── Controle de monitoramento ─────────────────────────────────────
unsigned long ultimaLeituraMs = 0, proxLeituraMs = 0;
bool          monitorandoAtivo = false;
uint32_t      leiturasTotais   = 0;

// ── Display: páginas e mensagens temporárias ──────────────────────
uint8_t       paginaOLED     = 0;   // 0=Leituras 1=Rede 2=Monitoramento
unsigned long displayDesdeMs = 0;   // quando o OLED foi ligado
unsigned long oledRefreshMs  = 0;   // último redesenho periódico
unsigned long msgAteMs       = 0;   // mensagem temporária na tela até este ms

// ── Botões: leitura com debounce + pressão longa ──────────────────
struct Botao {
  uint8_t       pino;
  bool          estadoAnt;
  unsigned long ultimoMs;          // debounce
  unsigned long pressionadoDesde;  // p/ detectar pressão longa
  bool          longoDisparado;
};
Botao btnBoot    = {DISPLAY_TRIG, HIGH, 0, 0, false};
Botao btnLer     = {BTN_LER,      HIGH, 0, 0, false};
Botao btnPagina  = {BTN_PAGINA,   HIGH, 0, 0, false};
Botao btnMonitor = {BTN_MONITOR,  HIGH, 0, 0, false};

// Protótipos (evita problemas do pré-processador do Arduino)
uint8_t lerBotao(Botao& b, unsigned long msLongo);
void    realizarLeitura(bool contaCampanha);
void    mostrarMensagemOLED(const char* l1, const char* l2);
void    iniciarMonitoramentoComum();
void    iniciarSistemaCompleto(bool ligarOled);
void    safeDelay(uint32_t ms);
bool    valido(float v);
bool    autorizado();
void    carregarSeguranca();      // AP pass + token + chaves de API
void    carregarCalibracaoSolo();

// ── Clima ────────────────────────────────────────────────────────
Preferences   prefsClima;
float         climaLat       = -25.5469f;   // Foz do Iguaçu
float         climaLon       = -54.5882f;
String        climaCidade    = "Foz do Iguacu";
unsigned long climaCacheMs   = 0;
String        climaCacheJson = "";
#define CLIMA_CACHE_MS (30UL * 60UL * 1000UL)


// ════════════════════════════════════════════════════════════════
//  UTILITÁRIOS
// ════════════════════════════════════════════════════════════════

// Mediana de 5 floats — insertion sort, retorna índice central [2]
float mediana5f(float a[5]) {
  for (int i = 1; i < 5; i++) {
    float k = a[i]; int j = i - 1;
    while (j >= 0 && a[j] > k) { a[j+1] = a[j]; j--; }
    a[j+1] = k;
  }
  return a[2];
}

// Um valor é "válido" se não for NaN nem o antigo sentinela -999.
bool valido(float v) { return !isnan(v) && v > -900.0f; }

// Mediana ignorando amostras inválidas. Se todas forem inválidas → NAN.
// Evita que a leitura "vença" como -999 quando a maioria das amostras falha.
float medianaValida(float a[5]) {
  float v[5]; int n = 0;
  for (int i = 0; i < 5; i++) if (valido(a[i])) v[n++] = a[i];
  if (n == 0) return NAN;
  for (int i = 1; i < n; i++) {
    float k = v[i]; int j = i - 1;
    while (j >= 0 && v[j] > k) { v[j+1] = v[j]; j--; }
    v[j+1] = k;
  }
  return v[n / 2];
}

// delay() que alimenta o Task Watchdog. Usar em qualquer espera > ~500ms
// dentro de uma operação bloqueante (leitura de sensores, conexão WiFi).
// esp_task_wdt_reset() é seguro mesmo se a task atual não estiver inscrita.
void safeDelay(uint32_t ms) {
  uint32_t inicio = millis();
  while (millis() - inicio < ms) {
    esp_task_wdt_reset();
    delay(5);
  }
}

// Comprimento de corte que NÃO parte um caractere UTF-8 no meio.
// (acentos PT = 2 bytes, emojis = 4 bytes). Evita gerar UTF-8 inválido.
size_t utf8CorteSeguro(const char* s, size_t maxBytes) {
  size_t len = strlen(s);
  if (len <= maxBytes) return len;
  size_t corte = maxBytes;
  // Recua enquanto o byte for continuação (10xxxxxx)
  while (corte > 0 && ((unsigned char)s[corte] & 0xC0) == 0x80) corte--;
  return corte;
}

// ── Segurança: senha do AP, token e chaves de API (tudo na NVS) ──
void carregarSeguranca() {
  Preferences p; p.begin("seg", false);
  apPass    = p.getString("ap",  "");
  authToken = p.getString("tok", "");
  NVIDIA_KEY = p.getString("nv", "");
  GEMINI_KEY = p.getString("gm", "");

  const char* cs = "abcdefghijkmnpqrstuvwxyz23456789";  // sem 0/o/1/l (legível no OLED)
  if (apPass.length() < 8) {
    apPass = "";
    for (int i = 0; i < 10; i++) apPass += cs[esp_random() % 32];
    p.putString("ap", apPass);
    Serial.println("[SEG] Senha de AP gerada e salva na NVS.");
  }
  if (authToken.length() < 16) {
    authToken = "";
    for (int i = 0; i < 24; i++) authToken += cs[esp_random() % 32];
    p.putString("tok", authToken);
    Serial.println("[SEG] Token de autenticacao gerado e salvo na NVS.");
  }
  p.end();
}

void carregarCalibracaoSolo() {
  Preferences p; p.begin("calib", true);
  SOLO_SECO  = p.getInt("seco",  SOLO_SECO);
  SOLO_UMIDO = p.getInt("umido", SOLO_UMIDO);
  p.end();
}

// Confere o token nas rotas protegidas. Cabeçalho coletado em iniciarSistemaCompleto.
bool autorizado() {
  if (authToken.length() == 0) return true;   // antes de gerar (não deve ocorrer)
  return server.hasHeader("X-Auth-Token") &&
         server.header("X-Auth-Token") == authToken;
}

// Lê um botão (ativo em LOW, pull-up interno).
// Retorna: 0 = nada · 1 = clique curto (ao soltar) · 2 = pressão longa
// msLongo = 0 desativa a detecção de pressão longa.
uint8_t lerBotao(Botao& b, unsigned long msLongo) {
  bool agora = digitalRead(b.pino);
  uint8_t evento = 0;

  if (b.estadoAnt == HIGH && agora == LOW) {
    // Borda de descida (pressionou) com debounce de 200ms
    if (millis() - b.ultimoMs > 200) {
      b.pressionadoDesde = millis();
      b.longoDisparado   = false;
      b.ultimoMs         = millis();
    }
  } else if (agora == LOW && b.pressionadoDesde && !b.longoDisparado &&
             msLongo > 0 && millis() - b.pressionadoDesde >= msLongo) {
    // Segurando há mais de msLongo → dispara pressão longa (uma vez)
    b.longoDisparado = true;
    evento = 2;
  } else if (b.estadoAnt == LOW && agora == HIGH) {
    // Soltou: clique curto se não foi pressão longa
    if (b.pressionadoDesde && !b.longoDisparado &&
        millis() - b.pressionadoDesde >= 30) evento = 1;
    b.pressionadoDesde = 0;
  }

  b.estadoAnt = agora;
  return evento;
}

String urlEncode(const String& s) {
  String o; const char* h = "0123456789ABCDEF";
  for (unsigned i = 0; i < s.length(); i++) {
    char c = s[i];
    if (isalnum((unsigned char)c)||c=='-'||c=='.'||c=='_') o+=c;
    else if (c==' ') o+="%20";
    else { o+='%'; o+=h[(c>>4)&0xF]; o+=h[c&0xF]; }
  }
  return o;
}

String httpGetBody(const String& url, bool tls, uint16_t ms=15000) {
  HTTPClient http; WiFiClient c; WiFiClientSecure ct;
  // NOTA DE SEGURANÇA: setInsecure() NÃO valida o certificado do servidor,
  // o que deixa a conexão vulnerável a MITM. A correção completa (validar
  // cadeia via bundle de CAs do ESP-IDF, ou usar um backend proxy) não foi
  // aplicada aqui para não arriscar quebrar toda a conectividade do projeto
  // num ajuste que não dá para testar no hardware. Em produção real, troque
  // por esp_crt_bundle_attach()/setCACert() ou um proxy que guarde as chaves.
  if (tls) { ct.setInsecure(); if (!http.begin(ct,url)) return ""; }
  else      { if (!http.begin(c,url)) return ""; }
  http.setTimeout(ms);
  int code = http.GET();
  String body = (code==200) ? http.getString() : "";
  http.end(); return body;
}

void getHorario(char* buf, int sz) {
  time_t now = time(nullptr);
  if (now > 100000) strftime(buf, sz, "%d/%m %H:%M", localtime(&now));
  else { uint32_t s=millis()/1000; snprintf(buf,sz,"+%02u:%02u",(s/3600)%24,(s/60)%60); }
}


// ════════════════════════════════════════════════════════════════
//  NVS — persiste histórico mesmo após queda de energia total
// ════════════════════════════════════════════════════════════════
void salvarHistoricoNVS() {
  Preferences p; p.begin("hist", false);
  p.putBytes("lr", histLeituras, sizeof(histLeituras));
  p.putBytes("an", histAnalises, sizeof(histAnalises));
  p.putInt("nl", numLeituras); p.putInt("il", idxLeituras);
  p.putInt("na", numAnalises); p.putInt("ia", idxAnalises);
  p.end();
}

void carregarHistoricoNVS() {
  Preferences p; p.begin("hist", true);
  if (p.getBytesLength("lr") > 0) {
    p.getBytes("lr", histLeituras, sizeof(histLeituras));
    p.getBytes("an", histAnalises, sizeof(histAnalises));
    numLeituras = p.getInt("nl", 0); idxLeituras = p.getInt("il", 0);
    numAnalises = p.getInt("na", 0); idxAnalises = p.getInt("ia", 0);
    Serial.printf("[NVS] Histórico carregado: %d leituras, %d análises\n", numLeituras, numAnalises);
  }
  p.end();
}


// ════════════════════════════════════════════════════════════════
//  DISPLAY OLED
// ════════════════════════════════════════════════════════════════
bool iniciarDisplay() {
  if (oledIniciado) return true;
  Wire.begin(21, 22);
  if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("[OLED] Não encontrado em 0x3C");
    return false;
  }
  oledIniciado = true;
  oled.clearDisplay(); oled.display();
  Serial.println("[OLED] OK");
  return true;
}

void atualizarDisplay() {
  if (!oledIniciado) return;
  if (millis() < msgAteMs) return;   // mensagem temporária segura a tela

  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);

  // Cabeçalho com indicador de página
  oled.setCursor(0, 0);  oled.print("Telluris AI");
  oled.setCursor(104, 0); oled.printf("%d/3", paginaOLED + 1);
  oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

  if (paginaOLED == 0) {
    // ── PÁGINA 1: LEITURAS ─────────────────────────────────────
    String ip = (WiFi.status()==WL_CONNECTED)
      ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
    oled.setCursor(0, 14); oled.print("IP " + ip);

    oled.setCursor(0, 25);
    if (valido(ultimaUmidSolo) && valido(ultimaTempSolo))
      oled.printf("Solo %.0f%%  %.1fC", ultimaUmidSolo, ultimaTempSolo);
    else if (valido(ultimaUmidSolo))
      oled.printf("Solo %.0f%%  T:--", ultimaUmidSolo);
    else oled.print("Solo: --  (sem leitura)");

    oled.setCursor(0, 36);
    if (valido(ultimaTempAr) && valido(ultimaUmidAr))
      oled.printf("Ar   %.0f%%  %.0fC", ultimaUmidAr, ultimaTempAr);
    else oled.print("Ar:   --");

    oled.setCursor(0, 47);
    if (valido(ultimaCE)) oled.printf("CE(rel) %.0f", ultimaCE);
    else                  oled.print("CE:   --");

    oled.setCursor(0, 56);
    if (numLeituras > 0)
      oled.printf("Ultima: %s",
        histLeituras[(idxLeituras-1+MAX_LEITURAS)%MAX_LEITURAS].horario);
    else oled.print("Aperte LER p/ medir");

  } else if (paginaOLED == 1) {
    // ── PÁGINA 2: REDE ─────────────────────────────────────────
    oled.setCursor(0, 14); oled.printf("Rede:  %s", AP_SSID);
    oled.setCursor(0, 25); oled.printf("Senha: %s", apPass.c_str());
    oled.setCursor(0, 36); oled.print("IP AP: " + WiFi.softAPIP().toString());
    oled.setCursor(0, 47);
    if (WiFi.status()==WL_CONNECTED)
      oled.print("WiFi:  " + WiFi.localIP().toString());
    else
      oled.print("WiFi:  -- (sem internet)");
    oled.setCursor(0, 56);
    oled.printf("Conectados: %d", WiFi.softAPgetStationNum());

  } else {
    // ── PÁGINA 3: MONITORAMENTO ────────────────────────────────
    oled.setCursor(0, 14);
    oled.print(monitorandoAtivo ? "Estado: ATIVO" : "Estado: parado");
    oled.setCursor(0, 25);
    oled.printf("Leituras: %u/%u", leiturasFeitasRTC, leiturasTotaisRTC);
    oled.setCursor(0, 36);
    oled.printf("Intervalo: %u min", intervaloMinutos);
    oled.setCursor(0, 47);
    if (monitorandoAtivo && millis() < proxLeituraMs) {
      uint32_t s = (proxLeituraMs - millis()) / 1000UL;
      oled.printf("Proxima em %02u:%02u", s/60, s%60);
    } else if (monitorandoAtivo) {
      oled.print("Lendo em instantes");
    } else {
      oled.print("MON inicia campanha");
    }
    oled.setCursor(0, 56);
    oled.print(monitorandoAtivo ? "Segure MON 3s = parar" : "Config: painel web");
  }

  oled.display();
}

// Mostra uma mensagem de 2 linhas por 1.5s (sobrepõe as páginas)
void mostrarMensagemOLED(const char* l1, const char* l2) {
  if (!oledIniciado && !iniciarDisplay()) return;
  displayDesdeMs = millis();   // reseta o timeout do display
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setCursor(0, 20); oled.println(l1);
  if (l2[0]) { oled.setCursor(0, 36); oled.println(l2); }
  oled.display();
  msgAteMs = millis() + 1500;
}

void desligarDisplay() {
  if (!oledIniciado) return;
  oled.clearDisplay(); oled.display();
  oled.ssd1306_command(SSD1306_DISPLAYOFF);
  oledIniciado = false;
}


// ════════════════════════════════════════════════════════════════
//  SENSORES — MOSFET liga/desliga
// ════════════════════════════════════════════════════════════════
void ligarSensores() {
  digitalWrite(DS18B20_PWR, HIGH);
  // CE fica desligado — é energizado só durante cada amostra
  // (minimiza eletrólise nos eletrodos)
  safeDelay(300);
}

void desligarSensores() {
  digitalWrite(DS18B20_PWR, LOW);
  digitalWrite(CE_PWR, LOW);
}


// ════════════════════════════════════════════════════════════════
//  LEITURA — 5 amostras com mediana para cada variável
//  contaCampanha=true  → avança o contador do monitoramento
//  contaCampanha=false → leitura manual (botão LER / painel web),
//                        salva no histórico mas não conta na campanha
// ════════════════════════════════════════════════════════════════
void realizarLeitura(bool contaCampanha) {
  ligarSensores();
  sensors.begin();   // reinicializa OneWire após ligar MOSFET
  dht.begin();
  safeDelay(1700);   // 300ms (ligarSensores) + 1700ms = 2000ms total
                     // DHT11 precisa de ≥2s após energizar

  float aUS[5], aTS[5], aTA[5], aUA[5], aCE[5];

  for (int i = 0; i < 5; i++) {

    // ── Umidade solo — ADC1 no GPIO 34 (resolução definida no setup: 12 bits)
    int rawSolo = analogRead(SOIL_MOIST_PIN);
    aUS[i] = constrain(map(rawSolo, SOLO_UMIDO, SOLO_SECO, 100, 0), 0, 100);

    // ── DS18B20 — temperatura solo
    sensors.requestTemperatures();
    safeDelay(850);   // aguarda conversão DS18B20 (12-bit = 750ms + margem)
    float ts = sensors.getTempCByIndex(0);
    // inválido vira NAN (não -999) p/ não contaminar mediana/IA/JSON/OLED
    aTS[i] = (ts == DEVICE_DISCONNECTED_C || ts < -50 || ts > 125) ? NAN : ts;

    // ── DHT11 — temperatura e umidade do ar
    // DHT11 só tem resolução de 1°C / 1% — arredonda p/ inteiro (sem falsa precisão)
    float ta = dht.readTemperature();
    float ua = dht.readHumidity();
    aTA[i] = isnan(ta) ? NAN : roundf(ta);
    aUA[i] = isnan(ua) ? NAN : roundf(ua);

    // ── CE — analógico no GPIO 35 (ADC1), índice relativo bruto (0–4095)
    // Energiza só durante a amostra (~30ms) para minimizar a eletrólise.
    // NÃO é condutividade calibrada (µS/cm): é leitura DC relativa, só
    // serve para comparar tendências da mesma sonda no mesmo solo.
    digitalWrite(CE_PWR, HIGH);
    safeDelay(30);                        // estabiliza
    aCE[i] = (float)analogRead(CE_PIN);   // 0 = sem condução, 4095 = máx
    digitalWrite(CE_PWR, LOW);            // corta imediatamente

    // Aguarda completar ~2.2s de intervalo para o DHT11
    if (i < 4) safeDelay(1200);
  }

  // Mediana das 5 amostras — ignorando inválidos (NAN) nas variáveis
  // que podem falhar (DS18B20 e DHT11). Solo e CE são sempre numéricos.
  ultimaUmidSolo = mediana5f(aUS);
  ultimaTempSolo = medianaValida(aTS);   // pode ser NAN se todas falharem
  ultimaTempAr   = medianaValida(aTA);
  ultimaUmidAr   = medianaValida(aUA);
  ultimaCE       = mediana5f(aCE);

  desligarSensores();

  // Horário da leitura
  char hor[16]; getHorario(hor, sizeof(hor));

  // Salva no histórico circular (RTC RAM — sobrevive sleep)
  Leitura& l = histLeituras[idxLeituras % MAX_LEITURAS];
  strncpy(l.horario, hor, sizeof(l.horario)); l.horario[sizeof(l.horario)-1] = '\0';
  l.umidSolo = ultimaUmidSolo; l.tempSolo = ultimaTempSolo;
  l.tempAr   = ultimaTempAr;   l.umidAr   = ultimaUmidAr;
  l.ce       = ultimaCE;
  idxLeituras++;
  if (numLeituras < MAX_LEITURAS) numLeituras++;
  if (contaCampanha) leiturasFeitasRTC++;

  // Persistência em NVS — reduz desgaste da flash.
  // O histórico já sobrevive ao deep sleep na RTC RAM; a NVS só protege
  // contra queda TOTAL de energia. Por isso gravamos em checkpoints
  // (1 a cada N leituras) e sempre em leituras manuais / fim de campanha,
  // em vez de ~3,3 KB a cada amostra (que destruiria a flash em campanhas
  // de 5 min). Perda máxima em corte total de energia: N leituras recentes.
  const uint32_t CHECKPOINT_NVS = 6;
  bool fimCampanha = contaCampanha && (leiturasFeitasRTC >= leiturasTotaisRTC);
  if (!contaCampanha || fimCampanha || (leiturasFeitasRTC % CHECKPOINT_NVS) == 0)
    salvarHistoricoNVS();

  Serial.printf("[SENSOR] Solo=%.1f%% TSolo=%.1f TAr=%.1f UAr=%.1f CE=%.0f\n",
    ultimaUmidSolo, ultimaTempSolo, ultimaTempAr, ultimaUmidAr, ultimaCE);
}


// ════════════════════════════════════════════════════════════════
//  DEEP SLEEP — desliga tudo e dorme por N segundos
// ════════════════════════════════════════════════════════════════
void entrarDeepSleep(uint32_t segundos) {
  desligarSensores();   // garante gates em LOW antes de fixar
  desligarDisplay();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  Serial.printf("[SLEEP] Dormindo por %us (botao GPIO25 acorda)...\n", segundos);
  Serial.flush();

  // Fixa os gates dos MOSFETs em LOW durante o sono. Sem isto os GPIOs
  // flutuam no deep sleep → o MOSFET do CE/DS18B20 pode energizar o sensor
  // dormindo (corrente fantasma + eletrólise). Mantém o LOW retido.
  gpio_hold_en((gpio_num_t)DS18B20_PWR);
  gpio_hold_en((gpio_num_t)CE_PWR);
  gpio_deep_sleep_hold_en();

  // Acorda pelo timer OU pelo botão no GPIO 25 (nível LOW)
  esp_sleep_enable_timer_wakeup((uint64_t)segundos * 1000000ULL);
  rtc_gpio_pullup_en(GPIO_NUM_25);      // garante HIGH em repouso durante o sleep
  rtc_gpio_pulldown_dis(GPIO_NUM_25);
  esp_sleep_enable_ext0_wakeup(GPIO_NUM_25, 0);  // 0 = acorda no LOW (botão)

  esp_deep_sleep_start();
  // Não retorna — ESP32 reinicia do setup() após timer ou botão
}


// ════════════════════════════════════════════════════════════════
//  CLIMA (Open-Meteo)
// ════════════════════════════════════════════════════════════════
void carregarPrefsClima() {
  prefsClima.begin("clima", true);
  climaLat    = prefsClima.getFloat("lat",    -25.5469f);
  climaLon    = prefsClima.getFloat("lon",    -54.5882f);
  climaCidade = prefsClima.getString("cidade","Foz do Iguacu");
  prefsClima.end();
}

void salvarPrefsClima() {
  prefsClima.begin("clima", false);
  prefsClima.putFloat("lat", climaLat);
  prefsClima.putFloat("lon", climaLon);
  prefsClima.putString("cidade", climaCidade);
  prefsClima.end();
}

bool geocodificarCidade(const String& nome) {
  if (nome.length() < 2) return false;
  String url = "https://geocoding-api.open-meteo.com/v1/search?name=" +
               urlEncode(nome) + "&count=1&language=pt&format=json";
  String body = httpGetBody(url, true, 12000);
  if (body.length() < 10) return false;
  JsonDocument doc;
  if (deserializeJson(doc, body)) return false;
  if (!doc["results"].is<JsonArray>() || doc["results"].size()==0) return false;
  climaLat    = doc["results"][0]["latitude"].as<float>();
  climaLon    = doc["results"][0]["longitude"].as<float>();
  climaCidade = doc["results"][0]["name"].as<String>();
  const char* adm = doc["results"][0]["admin1"];
  if (adm && strlen(adm)>0) { climaCidade+=", "; climaCidade+=adm; }
  salvarPrefsClima(); climaCacheJson="";
  return true;
}

bool obterLocalPorIP() {
  String body = httpGetBody("http://ip-api.com/json/?fields=status,lat,lon,city,regionName", false, 8000);
  if (body.length() < 10) return false;
  JsonDocument doc;
  if (deserializeJson(doc, body)) return false;
  if (strcmp(doc["status"]|"fail","success")!=0) return false;
  climaLat = doc["lat"].as<float>(); climaLon = doc["lon"].as<float>();
  climaCidade = doc["city"].as<String>();
  const char* reg = doc["regionName"];
  if (reg && strlen(reg)>0) { climaCidade+=", "; climaCidade+=reg; }
  salvarPrefsClima(); return true;
}

void gerarAlertasIrrigacao(JsonArray alertas, float umidSolo,
  float chuva6h, float chuva12h, float probMax6h, float chuvaHoje, float chuvaAmanha) {
  if (umidSolo < 0) return;
  auto add = [&](const char* nv, const char* msg) {
    JsonObject a = alertas.add<JsonObject>(); a["nivel"]=nv; a["msg"]=msg;
  };
  bool chuvaProx = (chuva6h>=0.8f)||(probMax6h>=45.0f);
  if (umidSolo>=65.0f && chuvaProx)
    add("critico","Chuva prevista e solo umido. Nao irrigue.");
  if (umidSolo>=80.0f && (chuvaProx||chuvaHoje>=3.0f))
    add("critico","Solo encharcado com chuva prevista. Risco para raizes.");
  if (umidSolo>=55.0f && chuvaAmanha>=5.0f)
    add("aviso","Chuva forte amanha e solo umido. Adie irrigacao.");
  if (umidSolo<30.0f && chuva6h<0.5f && probMax6h<35.0f && chuvaAmanha<2.0f)
    add("info","Solo seco e pouca chuva prevista. Irrigacao recomendada.");
}

String montarJsonPrevisao() {
  if (WiFi.status()!=WL_CONNECTED) return "{\"ok\":false,\"erro\":\"sem_internet\"}";
  static float umidCacheAlerta = -1;
  bool umidMudou = (fabsf(ultimaUmidSolo - umidCacheAlerta) > 2.0f);
  if (!umidMudou && millis()-climaCacheMs<CLIMA_CACHE_MS && climaCacheJson.length()>20)
    return climaCacheJson;
  umidCacheAlerta = ultimaUmidSolo;

  String url = "https://api.open-meteo.com/v1/forecast?latitude=" + String(climaLat,4) +
               "&longitude=" + String(climaLon,4) +
               "&current=temperature_2m,relative_humidity_2m,precipitation,weather_code,wind_speed_10m" +
               "&hourly=temperature_2m,precipitation_probability,precipitation,weather_code" +
               "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_sum" +
               "&forecast_days=7&timezone=America%2FSao_Paulo";
  String body = httpGetBody(url, true, 25000);
  if (body.length()<50) return "{\"ok\":false,\"erro\":\"api_falhou\"}";
  JsonDocument src;
  if (deserializeJson(src,body)) return "{\"ok\":false,\"erro\":\"parse\"}";

  JsonDocument out;
  out["ok"]=true; out["cidade"]=climaCidade;
  out["umidSolo"]=(ultimaUmidSolo>=0)?ultimaUmidSolo:-1.0f;
  JsonObject atual=out["atual"].to<JsonObject>();
  atual["temp"]  =src["current"]["temperature_2m"]       |0.0f;
  atual["umid"]  =src["current"]["relative_humidity_2m"] |0.0f;
  atual["chuva"] =src["current"]["precipitation"]        |0.0f;
  atual["vento"] =src["current"]["wind_speed_10m"]       |0.0f;
  atual["codigo"]=src["current"]["weather_code"]         |0;

  JsonArray horasOut=out["horas"].to<JsonArray>();
  JsonArray hTime=src["hourly"]["time"].as<JsonArray>();
  JsonArray hTemp=src["hourly"]["temperature_2m"].as<JsonArray>();
  JsonArray hProb=src["hourly"]["precipitation_probability"].as<JsonArray>();
  JsonArray hChuva=src["hourly"]["precipitation"].as<JsonArray>();
  JsonArray hCode=src["hourly"]["weather_code"].as<JsonArray>();
  int idxInicio=0;
  time_t now=time(nullptr);
  if (now>100000 && hTime.size()>0) {
    struct tm* ti=localtime(&now); char alvo[14];
    snprintf(alvo,sizeof(alvo),"%04d-%02d-%02dT%02d",
      ti->tm_year+1900,ti->tm_mon+1,ti->tm_mday,ti->tm_hour);
    for(int i=0;i<(int)hTime.size();i++){
      const char* t=hTime[i]|"";
      if(strncmp(t,alvo,13)>=0){idxInicio=i;break;}
    }
  }
  float chuva6h=0,chuva12h=0,probMax6h=0;
  for(int i=0;i<24;i++){
    int ix=idxInicio+i; if(ix>=(int)hTime.size()) break;
    float ch=hChuva[ix]|0.0f; float pb=hProb[ix]|0.0f;
    if(i<6){chuva6h+=ch;if(pb>probMax6h)probMax6h=pb;} if(i<12)chuva12h+=ch;
    JsonObject h=horasOut.add<JsonObject>();
    const char* t=hTime[ix]|""; char hora[6]="--:--";
    if(strlen(t)>=16) snprintf(hora,sizeof(hora),"%.2s:%.2s",t+11,t+14);
    h["hora"]=hora; h["temp"]=hTemp[ix]|0.0f; h["prob"]=pb;
    h["chuva"]=ch;  h["codigo"]=hCode[ix]|0;
  }
  JsonArray diasOut=out["dias"].to<JsonArray>();
  JsonArray timeArr=src["daily"]["time"].as<JsonArray>();
  JsonArray maxArr =src["daily"]["temperature_2m_max"].as<JsonArray>();
  JsonArray minArr =src["daily"]["temperature_2m_min"].as<JsonArray>();
  JsonArray chArr  =src["daily"]["precipitation_sum"].as<JsonArray>();
  JsonArray codArr =src["daily"]["weather_code"].as<JsonArray>();
  float chuvaHoje=0,chuvaAmanha=0;
  int n=min(7,(int)timeArr.size());
  for(int i=0;i<n;i++){
    JsonObject d=diasOut.add<JsonObject>();
    const char* df=timeArr[i]|""; char dc[6]="--/--";
    if(strlen(df)>=10) snprintf(dc,sizeof(dc),"%.2s/%.2s",df+8,df+5);
    float ch=chArr[i]|0.0f;
    if(i==0)chuvaHoje=ch; if(i==1)chuvaAmanha=ch;
    d["dia"]=dc; d["max"]=maxArr[i]|0.0f; d["min"]=minArr[i]|0.0f;
    d["chuva"]=ch; d["codigo"]=codArr[i]|0;
  }
  JsonArray alertas=out["alertas"].to<JsonArray>();
  gerarAlertasIrrigacao(alertas,ultimaUmidSolo,chuva6h,chuva12h,probMax6h,chuvaHoje,chuvaAmanha);
  String json; serializeJson(out,json);
  climaCacheJson=json; climaCacheMs=millis();
  Serial.printf("[CLIMA] OK (%u alertas)\n", alertas.size());
  return json;
}


// ════════════════════════════════════════════════════════════════
//  HISTÓRICO E IA
// ════════════════════════════════════════════════════════════════
// Resumo do histórico para a IA: estatísticas (média/mín/máx/tendência)
// + as últimas leituras. Em vez de mandar TODAS as leituras cruas (custo,
// latência e tokens crescem sem limite), envia um resumo enxuto e estável.
// Valores inválidos (NAN) são ignorados, nunca "-999" vai para o modelo.
String montarHistoricoPrompt() {
  if (numLeituras == 0) return "Sem histórico de leituras ainda.";
  int total  = min(numLeituras, MAX_LEITURAS);
  int inicio = (idxLeituras - total + MAX_LEITURAS) % MAX_LEITURAS;

  // Acumula estatísticas de umidade do solo (a variável mais confiável)
  float sMin = 1e9, sMax = -1e9, sSoma = 0, primeira = NAN, ultima = NAN;
  int nVal = 0;
  for (int i = 0; i < total; i++) {
    Leitura& l = histLeituras[(inicio + i) % MAX_LEITURAS];
    if (!valido(l.umidSolo)) continue;
    if (nVal == 0) primeira = l.umidSolo;
    ultima = l.umidSolo;
    sSoma += l.umidSolo;
    if (l.umidSolo < sMin) sMin = l.umidSolo;
    if (l.umidSolo > sMax) sMax = l.umidSolo;
    nVal++;
  }

  String h; h.reserve(640);
  h = "RESUMO DO HISTÓRICO (" + String(total) + " leituras";
  h += (numLeituras >= MAX_LEITURAS) ? ", janela cheia):\n" : "):\n";
  if (nVal > 0) {
    float media = sSoma / nVal;
    const char* tend = "estável";
    if (valido(primeira) && valido(ultima)) {
      if (ultima - primeira > 5) tend = "subindo";
      else if (primeira - ultima > 5) tend = "caindo";
    }
    h += "Umidade do solo: media " + String(media, 0) + "%, min " +
         String(sMin, 0) + "%, max " + String(sMax, 0) + "%, tendencia " + tend + "\n";
  } else {
    h += "Umidade do solo: sem leituras válidas.\n";
  }

  // Últimas até 6 leituras, em detalhe, omitindo campos inválidos
  int n = min(total, 6);
  h += "Ultimas " + String(n) + " leituras:\n";
  for (int i = total - n; i < total; i++) {
    Leitura& l = histLeituras[(inicio + i) % MAX_LEITURAS];
    h += String(l.horario) + ": Solo " +
         (valido(l.umidSolo) ? String(l.umidSolo, 0) + "%" : String("--"));
    if (valido(l.tempSolo)) h += ", TSolo " + String(l.tempSolo, 1) + "C";
    if (valido(l.tempAr))   h += ", TAr "   + String(l.tempAr, 0)   + "C";
    if (valido(l.umidAr))   h += ", UAr "   + String(l.umidAr, 0)   + "%";
    if (valido(l.ce))       h += ", CE(rel) " + String(l.ce, 0);
    h += "\n";
  }
  return h;
}

void salvarAnalise(const char* texto) {
  char hor[16]; getHorario(hor, sizeof(hor));
  Analise& a = histAnalises[idxAnalises % MAX_ANALISES];
  strncpy(a.horario, hor, sizeof(a.horario)); a.horario[sizeof(a.horario)-1]='\0';
  // Trunca em fronteira UTF-8 — nunca parte um acento/emoji ao meio
  size_t corte = utf8CorteSeguro(texto, sizeof(a.texto)-1);
  memcpy(a.texto, texto, corte); a.texto[corte] = '\0';
  idxAnalises++;
  if (numAnalises < MAX_ANALISES) numAnalises++;
  salvarHistoricoNVS(); // persiste análise em NVS imediatamente
}

void handleIA() {
  if (!autorizado()) { server.send(401,"application/json","{\"ok\":false,\"erro\":\"nao_autorizado\"}"); return; }

  // Sem chaves configuradas → não há o que chamar; o painel cai p/ regras locais
  if (NVIDIA_KEY.length() == 0 && GEMINI_KEY.length() == 0) {
    server.send(503,"application/json","{\"ok\":false,\"erro\":\"sem_chave_api\"}");
    return;
  }

  String historico = montarHistoricoPrompt();
  String blocoClima = "";
  if (WiFi.status()==WL_CONNECTED) {
    String cj=montarJsonPrevisao(); JsonDocument cd;
    if (!deserializeJson(cd,cj) && cd["ok"].as<bool>()) {
      blocoClima = "\nPREVISAO (" + climaCidade + "):\n";
      blocoClima += "Agora: "+String(cd["atual"]["temp"].as<float>(),0)+"C, umid.ar "+
                   String(cd["atual"]["umid"].as<float>(),0)+"%, chuva "+
                   String(cd["atual"]["chuva"].as<float>(),1)+"mm\n";
      if (cd["dias"].is<JsonArray>() && cd["dias"].size()>1)
        blocoClima += "Amanha: max "+String(cd["dias"][1]["max"].as<float>(),0)+"C, chuva "+
                     String(cd["dias"][1]["chuva"].as<float>(),1)+"mm\n";
      if (cd["alertas"].is<JsonArray>())
        for (JsonObject al : cd["alertas"].as<JsonArray>()) {
          const char* m=al["msg"]; if(m) blocoClima+="ALERTA: "+String(m)+"\n";
        }
      blocoClima += "Cruze previsao e umidade do solo para irrigacao.\n";
    }
  }

  // Leitura atual — omite variáveis inválidas (nunca manda -999/NaN ao modelo)
  String atual = "\n\nLEITURA ATUAL:\n";
  atual += "Umidade Solo: " + (valido(ultimaUmidSolo)?String(ultimaUmidSolo,0)+"%":String("indisponivel")) + "\n";
  atual += "Temp. Solo: "   + (valido(ultimaTempSolo)?String(ultimaTempSolo,1)+"C":String("indisponivel")) + "\n";
  atual += "Temp. Ar: "     + (valido(ultimaTempAr)?String(ultimaTempAr,0)+"C":String("indisponivel")) + "\n";
  atual += "Umidade Ar: "   + (valido(ultimaUmidAr)?String(ultimaUmidAr,0)+"%":String("indisponivel")) + "\n";
  atual += "CE (indice relativo, nao calibrado): " + (valido(ultimaCE)?String(ultimaCE,0):String("indisponivel")) + "\n\n";
  atual += "Analise tendencias, previsao e leitura atual. Formato:\n"
           "SITUACAO DO SOLO / CLIMA E IRRIGACAO / O QUE PLANTAR / O QUE FAZER AGORA / ALERTAS";

  String prompt; prompt.reserve(historico.length()+blocoClima.length()+atual.length()+16);
  prompt = historico + blocoClima + atual;

  const char* SYS = "Assistente agricola do Telluris AI para pequenos produtores. "
    "Analise os dados e identifique tendencias. Seja honesto sobre incertezas: "
    "os sensores sao de baixo custo e o CE nao e calibrado. "
    "Portugues simples. Maximo 12 linhas curtas.";

  // Escapa string para JSON (uma vez só, reutilizado)
  auto esc = [](const String& in)->String {
    String o; o.reserve(in.length()+16);
    for (unsigned i=0;i<in.length();i++){
      char c=in[i];
      if(c=='\\')o+="\\\\"; else if(c=='"')o+="\\\""; else if(c=='\n')o+="\\n";
      else if(c=='\r'){} else if(c=='\t')o+="\\t"; else o+=c;
    }
    return o;
  };
  String ep = esc(prompt);
  String es = esc(String(SYS));

  WiFiClientSecure client; client.setInsecure();   // ver nota de segurança em httpGetBody()
  HTTPClient http;
  String resposta = "";
  const size_t MAX_RESP = 12000;   // guarda contra payload anormal (OOM)

  // 1ª tentativa: 1 modelo NVIDIA (em vez de 3 em série — corta latência/bloqueio)
  if (NVIDIA_KEY.length() > 0) {
    if (http.begin(client,"https://integrate.api.nvidia.com/v1/chat/completions")) {
      http.addHeader("Content-Type","application/json");
      http.addHeader("Authorization",String("Bearer ")+NVIDIA_KEY);
      http.setTimeout(15000);   // 15s (antes 30s × 3)
      String body; body.reserve(ep.length()+es.length()+160);
      body = "{\"model\":\"meta/llama-3.1-8b-instruct\",\"messages\":["
        "{\"role\":\"system\",\"content\":\""+es+"\"},"
        "{\"role\":\"user\",\"content\":\""+ep+"\"}],"
        "\"max_tokens\":350,\"temperature\":0.7,\"stream\":false}";
      if (http.POST(body)==200) {
        String payload = http.getString();
        if (payload.length() <= MAX_RESP) {
          JsonDocument resp;
          if (!deserializeJson(resp,payload,DeserializationOption::NestingLimit(10))) {
            const char* txt=resp["choices"][0]["message"]["content"];
            if (txt) { resposta=String(txt); resposta.trim(); }
          }
        }
      }
      http.end();
    }
  }

  // Fallback: Gemini
  if (resposta=="" && GEMINI_KEY.length() > 0) {
    if (http.begin(client,String("https://generativelanguage.googleapis.com/v1beta/models/gemini-2.0-flash:generateContent?key=")+GEMINI_KEY)) {
      http.addHeader("Content-Type","application/json"); http.setTimeout(15000);
      String body; body.reserve(ep.length()+es.length()+120);
      body = "{\"contents\":[{\"parts\":[{\"text\":\""+es+"\\n\\n"+ep+"\"}]}],\"generationConfig\":{\"maxOutputTokens\":350,\"temperature\":0.7}}";
      if (http.POST(body)==200) {
        String payload = http.getString();
        if (payload.length() <= MAX_RESP) {
          JsonDocument resp;
          if (!deserializeJson(resp,payload)) {
            const char* txt=resp["candidates"][0]["content"]["parts"][0]["text"];
            if (txt) { resposta=String(txt); resposta.trim(); }
          }
        }
      }
      http.end();
    }
  }

  if (resposta=="") { server.send(503,"application/json","{\"ok\":false,\"erro\":\"sem_resposta\"}"); return; }

  // Remove tags <think> do DeepSeek (caso o modelo mude no futuro)
  int ts=resposta.indexOf("<think>"), te=resposta.indexOf("</think>");
  while (ts>=0&&te>ts) {
    resposta=resposta.substring(0,ts)+resposta.substring(te+8);
    ts=resposta.indexOf("<think>"); te=resposta.indexOf("</think>");
  }
  resposta.trim();

  // Trunca em fronteira UTF-8 ANTES de salvar E de responder, p/ que o
  // texto exibido na hora seja EXATAMENTE o que fica salvo no histórico.
  size_t corte = utf8CorteSeguro(resposta.c_str(), sizeof(histAnalises[0].texto) - 1);
  if (corte < resposta.length()) resposta = resposta.substring(0, corte);

  salvarAnalise(resposta.c_str());
  JsonDocument doc; doc["ok"]=true; doc["resposta"]=resposta;
  String out; serializeJson(doc,out);
  server.send(200,"application/json",out);
}


// ════════════════════════════════════════════════════════════════
//  ROTAS HTTP
// ════════════════════════════════════════════════════════════════
void handleRoot() { server.send(200,"text/html; charset=utf-8",FPSTR(HTML)); }

// Entrega o token CSRF ao painel. SEM cabeçalho CORS de propósito: uma página
// maliciosa em outra origem até consegue disparar o fetch, mas o navegador
// bloqueia a LEITURA da resposta (same-origin policy) — então não rouba o token.
void handleCsrf() {
  JsonDocument d; d["token"] = authToken;
  String out; serializeJson(d,out);
  server.send(200,"application/json",out);
}

void handleSensores() {
  if (!autorizado()) { server.send(401,"application/json","{\"ok\":false}"); return; }
  realizarLeitura(false);   // manual: salva no histórico, não conta na campanha
  ultimaLeituraMs = millis();
  if (oledIniciado) atualizarDisplay();
  JsonDocument doc;
  // null em vez de -999/NaN para variáveis inválidas
  if (valido(ultimaUmidSolo)) doc["umidSolo"]=ultimaUmidSolo; else doc["umidSolo"]=nullptr;
  if (valido(ultimaTempSolo)) doc["tempSolo"]=ultimaTempSolo; else doc["tempSolo"]=nullptr;
  if (valido(ultimaTempAr))   doc["tempAr"]=ultimaTempAr;     else doc["tempAr"]=nullptr;
  if (valido(ultimaUmidAr))   doc["umidAr"]=ultimaUmidAr;     else doc["umidAr"]=nullptr;
  if (valido(ultimaCE))       doc["ce"]=ultimaCE;             else doc["ce"]=nullptr;
  // leitura bruta do ADC do solo (ajuda na calibração pelo painel)
  doc["soloRaw"] = analogRead(SOIL_MOIST_PIN);
  String json; serializeJson(doc,json);
  server.send(200,"application/json",json);
}

void handleHistorico() {
  // formata um float como número ou "null" (campos inválidos viram null, não "nan")
  auto fnum = [](char* b, size_t n, float v, int casas) {
    if (!valido(v)) { snprintf(b, n, "null"); return; }
    if (casas == 0) snprintf(b, n, "%.0f", v);
    else            snprintf(b, n, "%.1f", v);
  };
  String json = "{\"leituras\":[";
  int total  = min(numLeituras, MAX_LEITURAS);
  int inicio = (idxLeituras - total + MAX_LEITURAS) % MAX_LEITURAS;
  for (int i=0; i<total; i++) {
    Leitura& l = histLeituras[(inicio+i) % MAX_LEITURAS];
    if (i>0) json += ",";
    char us[12], ts[12], ta[12], ua[12], ce[12];
    fnum(us,sizeof(us),l.umidSolo,1); fnum(ts,sizeof(ts),l.tempSolo,1);
    fnum(ta,sizeof(ta),l.tempAr,0);   fnum(ua,sizeof(ua),l.umidAr,0);
    fnum(ce,sizeof(ce),l.ce,0);
    char buf[200];
    snprintf(buf,sizeof(buf),
      "{\"h\":\"%s\",\"us\":%s,\"ts\":%s,\"ta\":%s,\"ua\":%s,\"ce\":%s}",
      l.horario,us,ts,ta,ua,ce);
    json += buf;
  }
  json += "],\"analises\":[";
  int totalA  = min(numAnalises, MAX_ANALISES);
  int inicioA = (idxAnalises - totalA + MAX_ANALISES) % MAX_ANALISES;
  for (int i=0; i<totalA; i++) {
    Analise& a = histAnalises[(inicioA+i) % MAX_ANALISES];
    if (i>0) json += ",";
    JsonDocument tmp; tmp["h"]=a.horario; tmp["txt"]=a.texto;
    String part; serializeJson(tmp,part); json += part;
  }
  json += "]}";
  server.send(200,"application/json",json);
}

// Inicia campanha de monitoramento com a config atual
// (chamada pelo painel web E pelo botão MONITOR)
void iniciarMonitoramentoComum() {
  // Protege contra valores inválidos (divisão por zero / campanhas absurdas)
  intervaloMinutos = constrain(intervaloMinutos, 1u, 1440u);
  duracaoHoras     = constrain(duracaoHoras,     1u, 720u);
  leiturasTotaisRTC = max(1u, (duracaoHoras * 60) / intervaloMinutos);
  leiturasFeitasRTC = 0;
  monitorandoRTC    = true;
  monitorandoAtivo  = true;
  leiturasTotais    = leiturasTotaisRTC;
  realizarLeitura(true);   // leitura 1 da campanha
  if (oledIniciado) atualizarDisplay();
  ultimaLeituraMs  = millis();
  proxLeituraMs    = millis() + (unsigned long)intervaloMinutos * 60000UL;
  proxLeituraEpoch = time(nullptr) + (time_t)intervaloMinutos * 60;
  Serial.printf("[MON] Iniciado: %umin / %uh / %u leituras\n",
    intervaloMinutos, duracaoHoras, leiturasTotaisRTC);
}

void handleConfigMonitoramento() {
  if (!autorizado()) { server.send(401,"application/json","{\"ok\":false,\"erro\":\"nao_autorizado\"}"); return; }
  if (!server.hasArg("plain")) { server.send(400,"application/json","{\"ok\":false}"); return; }
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) {
    server.send(400,"application/json","{\"ok\":false,\"erro\":\"json_invalido\"}"); return;
  }
  long iv = doc["intervaloMinutos"] | 0;
  long dh = doc["duracaoHoras"]     | 0;
  // Rejeita explicitamente valores fora de faixa (mata a divisão por zero)
  if (iv < 1 || iv > 1440 || dh < 1 || dh > 720) {
    server.send(400,"application/json","{\"ok\":false,\"erro\":\"valores_invalidos\"}"); return;
  }
  intervaloMinutos = (uint32_t)iv;
  duracaoHoras     = (uint32_t)dh;

  // Salva a config na flash — o botão MONITOR usa esses valores
  // mesmo depois de queda total de energia
  Preferences pc; pc.begin("cfg", false);
  pc.putUInt("intMin", intervaloMinutos);
  pc.putUInt("durH",   duracaoHoras);
  pc.end();

  iniciarMonitoramentoComum();
  server.send(200,"application/json","{\"ok\":true}");
}

void handlePararMonitoramento() {
  if (!autorizado()) { server.send(401,"application/json","{\"ok\":false,\"erro\":\"nao_autorizado\"}"); return; }
  monitorandoRTC = false; monitorandoAtivo = false;
  server.send(200,"application/json","{\"ok\":true}");
  Serial.println("[MON] Parado pelo usuário.");
}

void handleStatusMonitoramento() {
  long faltamS = 0;
  if (monitorandoAtivo && millis() < proxLeituraMs)
    faltamS = (long)((proxLeituraMs - millis()) / 1000UL);
  bool concluido = monitorandoAtivo && (leiturasFeitasRTC >= leiturasTotaisRTC);
  JsonDocument doc;
  doc["monitorando"]    = monitorandoAtivo && !concluido;
  doc["leiturasFeit"]   = leiturasFeitasRTC;
  doc["leiturasTotal"]  = leiturasTotaisRTC;
  doc["faltamSegundos"] = (int)faltamS;
  String out; serializeJson(doc,out);
  server.send(200,"application/json",out);
}

void handlePrevisao() {
  server.send(200,"application/json", montarJsonPrevisao());
}

void handleConfigClima() {
  if (!autorizado()) { server.send(401,"application/json","{\"ok\":false,\"erro\":\"nao_autorizado\"}"); return; }
  if (!server.hasArg("plain")) { server.send(400,"application/json","{\"ok\":false}"); return; }
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) {
    server.send(400,"application/json","{\"ok\":false}"); return;
  }
  bool ok = false;
  if (doc["cidade"].is<const char*>()) ok = geocodificarCidade(doc["cidade"].as<String>());
  if (!ok && doc["lat"].is<float>() && doc["lon"].is<float>()) {
    climaLat = doc["lat"]; climaLon = doc["lon"];
    if (doc["cidade"].is<const char*>()) climaCidade = doc["cidade"].as<String>();
    salvarPrefsClima(); climaCacheJson=""; ok=true;
  }
  JsonDocument resp; resp["ok"]=ok;
  if (ok) resp["cidade"]=climaCidade; else resp["erro"]="cidade_nao_encontrada";
  String out; serializeJson(resp,out);
  server.send(ok?200:404,"application/json",out);
}

void handleWifiStatus() {
  bool c = (WiFi.status()==WL_CONNECTED);
  String json = "{\"conectado\":"+String(c?"true":"false");
  if (c) json += ",\"ip\":\""+WiFi.localIP().toString()+"\"";
  json += "}";
  server.send(200,"application/json",json);
}

void handleConectarWifi() {
  if (!autorizado()) { server.send(401,"application/json","{\"ok\":false,\"erro\":\"nao_autorizado\"}"); return; }
  if (!server.hasArg("plain")) { server.send(400,"application/json","{\"ok\":false}"); return; }
  // Usa ArduinoJson (o parser manual antigo quebrava com senhas que contêm
  // aspas/barras) e valida a presença dos dois campos.
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) {
    server.send(400,"application/json","{\"ok\":false,\"erro\":\"json_invalido\"}"); return;
  }
  if (!doc["ssid"].is<const char*>() || !doc["senha"].is<const char*>()) {
    server.send(400,"application/json","{\"ok\":false,\"erro\":\"campos_faltando\"}"); return;
  }
  String ssid = doc["ssid"].as<String>();
  String senha = doc["senha"].as<String>();
  if (ssid.length() == 0) { server.send(400,"application/json","{\"ok\":false,\"erro\":\"ssid_vazio\"}"); return; }

  WiFi.begin(ssid.c_str(), senha.c_str());
  // ~8s de espera (antes 20s). safeDelay alimenta o watchdog.
  int t=0; while (WiFi.status()!=WL_CONNECTED && t<16) { safeDelay(500); t++; }
  if (WiFi.status()==WL_CONNECTED) {
    configTime(-3*3600, 0, "pool.ntp.org", "time.google.com");
    climaCacheJson = "";
    if (climaCidade=="Foz do Iguacu" || climaCidade.length()<3) obterLocalPorIP();
    if (oledIniciado) atualizarDisplay();
    server.send(200,"application/json","{\"ok\":true,\"ip\":\""+WiFi.localIP().toString()+"\"}");
  } else {
    server.send(200,"application/json","{\"ok\":false}");
  }
}

// Define as chaves de API em runtime (gravadas na NVS). Protegido por token.
// As chaves NUNCA ficam no código nem trafegam em GET/URL.
void handleConfigApi() {
  if (!autorizado()) { server.send(401,"application/json","{\"ok\":false,\"erro\":\"nao_autorizado\"}"); return; }
  if (!server.hasArg("plain")) { server.send(400,"application/json","{\"ok\":false}"); return; }
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) {
    server.send(400,"application/json","{\"ok\":false,\"erro\":\"json_invalido\"}"); return;
  }
  Preferences p; p.begin("seg", false);
  if (doc["nvidia"].is<const char*>()) {
    NVIDIA_KEY = doc["nvidia"].as<String>(); NVIDIA_KEY.trim();
    p.putString("nv", NVIDIA_KEY);
  }
  if (doc["gemini"].is<const char*>()) {
    GEMINI_KEY = doc["gemini"].as<String>(); GEMINI_KEY.trim();
    p.putString("gm", GEMINI_KEY);
  }
  p.end();
  JsonDocument r; r["ok"]=true; r["nvidia"]=(NVIDIA_KEY.length()>0); r["gemini"]=(GEMINI_KEY.length()>0);
  String out; serializeJson(r,out);
  server.send(200,"application/json",out);
}

// Diz ao painel se cada chave já está configurada — sem revelar os segredos.
void handleStatusApi() {
  JsonDocument r;
  r["nvidia"] = (NVIDIA_KEY.length() > 0);
  r["gemini"] = (GEMINI_KEY.length() > 0);
  String out; serializeJson(r,out);
  server.send(200,"application/json",out);
}

// Calibração de solo por dispositivo (gravada na NVS). Protegido por token.
// Aceita {"seco":N,"umido":N} OU {"capturar":"seco"|"umido"} para usar a
// leitura ADC atual do sensor como ponto de calibração.
void handleCalibrarSolo() {
  if (!autorizado()) { server.send(401,"application/json","{\"ok\":false,\"erro\":\"nao_autorizado\"}"); return; }
  if (!server.hasArg("plain")) { server.send(400,"application/json","{\"ok\":false}"); return; }
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) {
    server.send(400,"application/json","{\"ok\":false,\"erro\":\"json_invalido\"}"); return;
  }
  if (doc["capturar"].is<const char*>()) {
    int raw = analogRead(SOIL_MOIST_PIN);   // 12 bits: 0–4095
    String alvo = doc["capturar"].as<String>();
    if (alvo == "seco")  SOLO_SECO  = raw;
    else if (alvo == "umido") SOLO_UMIDO = raw;
    else { server.send(400,"application/json","{\"ok\":false,\"erro\":\"alvo_invalido\"}"); return; }
  } else {
    if (doc["seco"].is<int>())  SOLO_SECO  = doc["seco"].as<int>();
    if (doc["umido"].is<int>()) SOLO_UMIDO = doc["umido"].as<int>();
  }
  // Sanidade: seco deve ser > úmido (sensor capacitivo lê MAIS no seco)
  SOLO_SECO  = constrain(SOLO_SECO,  0, 4095);
  SOLO_UMIDO = constrain(SOLO_UMIDO, 0, 4095);
  Preferences p; p.begin("calib", false);
  p.putInt("seco", SOLO_SECO); p.putInt("umido", SOLO_UMIDO);
  p.end();
  JsonDocument r; r["ok"]=true; r["seco"]=SOLO_SECO; r["umido"]=SOLO_UMIDO;
  String out; serializeJson(r,out);
  server.send(200,"application/json",out);
}


// ════════════════════════════════════════════════════════════════
//  INICIA SISTEMA COMPLETO (WiFi AP + rotas + display)
// ════════════════════════════════════════════════════════════════
void iniciarSistemaCompleto(bool ligarOled) {
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_SSID, apPass.c_str());   // senha aleatória por dispositivo
  Serial.println("📡 AP: "+String(AP_SSID)+" | IP: "+WiFi.softAPIP().toString());
  // NOTA: o AP é mantido no ar mesmo após conectar ao WiFi da casa porque o
  // PAINEL é servido NO AP — derrubá-lo desconectaria o navegador do usuário.
  // Para economia máxima de bateria em campo, o ideal seria um botão no painel
  // p/ encerrar o AP após a configuração (deixado como melhoria futura).

  // Coleta o header de autenticação ANTES de registrar as rotas/iniciar.
  const char* headerKeys[] = { "X-Auth-Token" };
  server.collectHeaders(headerKeys, 1);

  server.on("/",                          handleRoot);
  server.on("/csrf",                      handleCsrf);
  server.on("/sensores",                  handleSensores);
  server.on("/historico",                 handleHistorico);
  server.on("/wifi-status",               handleWifiStatus);
  server.on("/conectar-wifi",  HTTP_POST, handleConectarWifi);
  server.on("/ia",             HTTP_POST, handleIA);
  server.on("/config-monitoramento", HTTP_POST, handleConfigMonitoramento);
  server.on("/parar-monitoramento",  HTTP_POST, handlePararMonitoramento);
  server.on("/status-monitoramento",  handleStatusMonitoramento);
  server.on("/previsao",               handlePrevisao);
  server.on("/config-clima",  HTTP_POST, handleConfigClima);
  server.on("/config-api",    HTTP_POST, handleConfigApi);
  server.on("/status-api",                handleStatusApi);
  server.on("/calibrar-solo", HTTP_POST, handleCalibrarSolo);
  server.begin();
  Serial.println("✅ Servidor OK");

  // Liga display se solicitado (ex: usuário apertou o botão)
  if (ligarOled) {
    iniciarDisplay();
    atualizarDisplay();
    displayDesdeMs = millis();
  }

  // Retoma monitoramento se estava ativo antes do reset
  if (monitorandoRTC && leiturasFeitasRTC < leiturasTotaisRTC) {
    monitorandoAtivo = true;
    leiturasTotais   = leiturasTotaisRTC;
    ultimaLeituraMs  = millis();

    // Mantém o cronograma original usando o epoch salvo em RTC RAM.
    // (o relógio interno continua contando durante o deep sleep)
    time_t agora = time(nullptr);
    long restam = (proxLeituraEpoch > agora) ? (long)(proxLeituraEpoch - agora) : 0;
    proxLeituraMs = millis() + (unsigned long)restam * 1000UL;
    Serial.printf("[MON] Retomado: %u/%u leituras · próxima em %lds\n",
      leiturasFeitasRTC, leiturasTotaisRTC, restam);
  }
}


// ════════════════════════════════════════════════════════════════
//  SETUP
// ════════════════════════════════════════════════════════════════
void setup() {
  // ── Primeiro: libera os gates que foram "fixados" antes do deep sleep
  // (gpio_hold_en). Sem isto não conseguiríamos voltar a controlá-los.
  gpio_deep_sleep_hold_dis();
  gpio_hold_dis((gpio_num_t)DS18B20_PWR);
  gpio_hold_dis((gpio_num_t)CE_PWR);

  // Pinos de potência LOW (antes de qualquer coisa)
  pinMode(DS18B20_PWR, OUTPUT); digitalWrite(DS18B20_PWR, LOW);
  pinMode(CE_PWR,      OUTPUT); digitalWrite(CE_PWR,      LOW);

  // Botões: ativos em LOW, pull-up interno (fio direto pino → GND)
  pinMode(DISPLAY_TRIG, INPUT_PULLUP);
  pinMode(BTN_LER,      INPUT_PULLUP);
  pinMode(BTN_PAGINA,   INPUT_PULLUP);
  pinMode(BTN_MONITOR,  INPUT_PULLUP);

  // ADC em 12 bits (0–4095), definido UMA vez (era chamado a cada amostra,
  // e antes em 10 bits — o que conflitava com a escala "/4095" exibida).
  analogReadResolution(12);

  Serial.begin(115200);
  Serial.println("\n🌱 Telluris AI v3 iniciando...");

  // Segurança (senha de AP, token, chaves de API) e calibração do solo — NVS
  carregarSeguranca();
  carregarCalibracaoSolo();

  // Última config de monitoramento salva (usada pelo botão MONITOR)
  Preferences pc; pc.begin("cfg", true);
  intervaloMinutos = pc.getUInt("intMin", intervaloMinutos);
  duracaoHoras     = pc.getUInt("durH",   duracaoHoras);
  pc.end();

  esp_sleep_wakeup_cause_t wk = esp_sleep_get_wakeup_cause();
  bool wakeTimer = (wk == ESP_SLEEP_WAKEUP_TIMER);  // hora da leitura
  bool wakeBotao = (wk == ESP_SLEEP_WAKEUP_EXT0);   // usuário apertou BOOT

  if (wakeTimer && monitorandoRTC && leiturasFeitasRTC < leiturasTotaisRTC) {
    // ── Acordou pelo TIMER: faz a leitura e volta a dormir ────────
    Serial.printf("[WAKE] Timer — leitura %u/%u\n",
      leiturasFeitasRTC+1, leiturasTotaisRTC);
    carregarPrefsClima();
    realizarLeitura(true);   // leitura agendada: conta na campanha

    bool concluido = (leiturasFeitasRTC >= leiturasTotaisRTC);
    if (concluido) {
      // Monitoramento terminou → liga o sistema para o usuário acessar
      monitorandoRTC = false;
      iniciarSistemaCompleto(false);
      // Continua no loop()
    } else {
      // Agenda a PRÓXIMA leitura a partir do alvo anterior (não de "agora"),
      // compensando o tempo que a leitura levou (~12s). Sem isto, cada ciclo
      // atrasaria ~12s, acumulando desvio ao longo da campanha.
      proxLeituraEpoch += (time_t)intervaloMinutos * 60;
      long dorme = (long)(proxLeituraEpoch - time(nullptr));
      if (dorme < 5) dorme = 5;   // se ficou para trás, dorme o mínimo e recupera
      entrarDeepSleep((uint32_t)dorme);
      // Nunca retorna daqui
    }

  } else if (wakeBotao) {
    // ── Acordou pelo BOTÃO: usuário quer ver o display ────────────
    Serial.println("[WAKE] Botão — ligando display e AP");
    carregarPrefsClima();
    // RTC RAM intacta (histórico preservado), não precisa ler NVS
    iniciarSistemaCompleto(true);   // true = liga o OLED com IP e leituras
    // Continua no loop() — se ninguém conectar e o display apagar,
    // o loop coloca de volta em deep sleep mantendo o cronograma

  } else {
    // ── Boot normal (power-on / reset manual) ─────────────────────
    carregarHistoricoNVS();   // restaura histórico salvo na flash
    carregarPrefsClima();
    iniciarSistemaCompleto(false);
  }
}


// ════════════════════════════════════════════════════════════════
//  LOOP
// ════════════════════════════════════════════════════════════════
void loop() {
  server.handleClient();

  // ════ BOTÕES ═══════════════════════════════════════════════════

  // ── BOOT: liga/desliga o display
  if (lerBotao(btnBoot, 0) == 1) {
    if (oledIniciado) {
      desligarDisplay();
    } else {
      paginaOLED = 0;
      iniciarDisplay();
      atualizarDisplay();
      displayDesdeMs = millis();
    }
  }

  // ── LER: leitura imediata (não conta na campanha)
  if (lerBotao(btnLer, 0) == 1) {
    Serial.println("[BTN] Leitura manual");
    paginaOLED = 0;
    mostrarMensagemOLED("Lendo sensores...", "aguarde ~12s");
    realizarLeitura(false);
    msgAteMs = 0;            // libera a tela
    atualizarDisplay();
  }

  // ── PAGINA: alterna paginas do OLED (liga se estiver apagado)
  if (lerBotao(btnPagina, 0) == 1) {
    if (!oledIniciado) { paginaOLED = 0; iniciarDisplay(); }
    else paginaOLED = (paginaOLED + 1) % 3;
    displayDesdeMs = millis();
    atualizarDisplay();
  }

  // ── MONITOR: toque inicia · segurar 3s para
  uint8_t evMon = lerBotao(btnMonitor, 3000);
  if (evMon == 1) {
    if (!monitorandoAtivo) {
      Serial.println("[BTN] Iniciando monitoramento");
      char cfg[24];
      snprintf(cfg, sizeof(cfg), "%umin / %uh", intervaloMinutos, duracaoHoras);
      mostrarMensagemOLED("Iniciando campanha", cfg);
      iniciarMonitoramentoComum();
      paginaOLED = 2;
      msgAteMs = 0;
      atualizarDisplay();
    } else {
      // Já monitorando: mostra a página de status
      paginaOLED = 2;
      if (!oledIniciado) iniciarDisplay();
      displayDesdeMs = millis();
      atualizarDisplay();
    }
  } else if (evMon == 2 && monitorandoAtivo) {
    Serial.println("[BTN] Monitoramento PARADO (pressão longa)");
    monitorandoAtivo = false;
    monitorandoRTC   = false;
    mostrarMensagemOLED("Monitoramento", "PARADO");
  }

  // ── Refresh periódico do OLED (contagem regressiva, leituras novas)
  if (oledIniciado && millis() - oledRefreshMs > 1000) {
    oledRefreshMs = millis();
    atualizarDisplay();
  }

  // ── Timeout: OLED desliga sozinho para economizar bateria ─────
  if (oledIniciado && millis() - displayDesdeMs > DISPLAY_TIMEOUT_MS) {
    Serial.println("[OLED] Timeout — desligando display");
    desligarDisplay();
  }

  // ════ MONITORAMENTO ════════════════════════════════════════════
  if (monitorandoAtivo) {

    // Hora de nova leitura?
    if (millis() >= proxLeituraMs && leiturasFeitasRTC < leiturasTotaisRTC) {
      Serial.printf("[AUTO] Leitura %u/%u\n", leiturasFeitasRTC+1, leiturasTotaisRTC);
      realizarLeitura(true);   // agendada: conta na campanha
      if (oledIniciado) atualizarDisplay();
      ultimaLeituraMs  = millis();
      proxLeituraMs    = millis() + (unsigned long)intervaloMinutos * 60000UL;
      proxLeituraEpoch = time(nullptr) + (time_t)intervaloMinutos * 60;
    }

    // Monitoramento concluído?
    if (leiturasFeitasRTC >= leiturasTotaisRTC) {
      monitorandoAtivo = false;
      monitorandoRTC   = false;
      Serial.println("[MON] Concluído.");
      if (oledIniciado) atualizarDisplay();
    }

    // Deep sleep: display apagado e ninguém conectado no AP
    if (monitorandoAtivo && !oledIniciado) {
      long falta = (long)(proxLeituraMs - millis());
      if (falta > 10000 && WiFi.softAPgetStationNum() == 0) {
        proxLeituraEpoch = time(nullptr) + falta / 1000;
        entrarDeepSleep((uint32_t)(falta / 1000));
        // Não retorna — acorda no setup() por timer ou botão BOOT
      }
    }
  }
}
