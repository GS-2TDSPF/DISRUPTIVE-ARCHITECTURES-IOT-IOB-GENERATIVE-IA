// ============================================================
//  OrbitAlert — Estação IoT de Campo
//  ESP32 + DHT22 + Rain Sensor + LED RGB + Buzzer + LCD I2C
//  MQTT: broker.hivemq.com
//  FIAP Global Solution 2026/1 — Turma 2TDS
// ============================================================

#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <LiquidCrystal_I2C.h>
#include <ArduinoJson.h>
#include <WiFiClientSecure.h>

// ------------------------------------------------------------
//  CONFIGURAÇÕES — edite aqui
// ------------------------------------------------------------
const char* WIFI_SSID     = "Wokwi-GUEST";   // rede simulada Wokwi (sem senha)
const char* WIFI_PASSWORD = "";

const char* MQTT_BROKER   = "";
const int   MQTT_PORT     = 8883;
const char* MQTT_CLIENT   = "orbitalert-esp32-001";
const char* MQTT_USER     = "";   // deixe vazio para broker público
const char* MQTT_PASSWORD = "";   // deixe vazio para broker público
const char* ZONA_ID       = "SP-001";

// Tópicos MQTT
String TOPIC_LEITURA;   // pub: orbitalert/zona/SP-001/leitura
String TOPIC_ALERTA;    // sub: orbitalert/zona/SP-001/alerta
const char* TOPIC_STATUS = "orbitalert/sistema/status";

// ------------------------------------------------------------
//  PINOS
// ------------------------------------------------------------
#define DHTPIN        4
#define DHTTYPE       DHT22
#define RAIN_PIN      34   // analógico (potenciômetro no Wokwi)
#define LED_VERDE     27
#define LED_AMARELO   26
#define LED_VERMELHO  25
#define BUZZER_PIN    32

// LCD I2C: SDA=21, SCL=22 (padrão ESP32)
LiquidCrystal_I2C lcd(0x27, 16, 2);
DHT dht(DHTPIN, DHTTYPE);

WiFiClientSecure espClient;
PubSubClient mqtt(espClient);

// ------------------------------------------------------------
//  ESTADO GLOBAL
// ------------------------------------------------------------
float    temperatura   = 0;
float    umidade       = 0;
int      chuvaRaw      = 0;
float    chuvaMm       = 0;
int      nivelRisco    = 1;     // 1-5 calculado localmente
int      nivelAlerta   = 0;     // 1-5 recebido via MQTT da API
bool     alertaAtivo   = false;
unsigned long ultimaLeitura  = 0;
unsigned long ultimaStatus   = 0;
unsigned long ultimaBuzzer   = 0;
bool     buzzerEstado  = false;

// Intervalo de publicação (ms)
const unsigned long INTERVALO_LEITURA = 10000;   // 10s
const unsigned long INTERVALO_STATUS  = 60000;   // 60s
const unsigned long INTERVALO_BUZZER  = 600;     // beep a cada 600ms

// ------------------------------------------------------------
//  PROTÓTIPOS
// ------------------------------------------------------------
void conectarWifi();
void conectarMQTT();
void callbackMQTT(char* topic, byte* payload, unsigned int length);
void publicarLeitura();
void publicarStatus();
void calcularRiscoLocal();
void atualizarLEDs(int nivel);
void atualizarLCD();
void gerenciarBuzzer();
float rawParaMm(int raw);

// ------------------------------------------------------------
//  SETUP
// ------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  Serial.println("\n[OrbitAlert] Iniciando estacao IoT...");

  // Monta nomes dos tópicos com zona_id
  TOPIC_LEITURA = "orbitalert/zona/" + String(ZONA_ID) + "/leitura";
  TOPIC_ALERTA  = "orbitalert/zona/" + String(ZONA_ID) + "/alerta";

  // Pinos de saída
  pinMode(LED_VERDE,    OUTPUT);
  pinMode(LED_AMARELO,  OUTPUT);
  pinMode(LED_VERMELHO, OUTPUT);
  pinMode(BUZZER_PIN,   OUTPUT);
  digitalWrite(LED_VERDE,    LOW);
  digitalWrite(LED_AMARELO,  LOW);
  digitalWrite(LED_VERMELHO, LOW);
  digitalWrite(BUZZER_PIN,   LOW);

  // LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("OrbitAlert v1.0 ");
  lcd.setCursor(0, 1);
  lcd.print("Inicializando...");
  delay(1500);

  // Sensor DHT22
  dht.begin();

  // Wi-Fi
  conectarWifi();

  // Configuração TLS
  espClient.setInsecure();

  // MQTT
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setCallback(callbackMQTT);
  conectarMQTT();

  // LED de boot: acende verde por 1s
  atualizarLEDs(1);
  Serial.println("[OrbitAlert] Setup concluido.");
}

// ------------------------------------------------------------
//  LOOP
// ------------------------------------------------------------
void loop() {
  // Mantém conexões ativas
  if (!mqtt.connected()) conectarMQTT();
  mqtt.loop();

  unsigned long agora = millis();

  // Leitura e publicação a cada INTERVALO_LEITURA
  if (agora - ultimaLeitura >= INTERVALO_LEITURA) {
    ultimaLeitura = agora;

    // Lê sensores
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t)) temperatura = t;
    if (!isnan(h)) umidade     = h;

    chuvaRaw = analogRead(RAIN_PIN);
    chuvaMm  = rawParaMm(chuvaRaw);

    // Calcula risco local e atualiza saídas
    calcularRiscoLocal();
    atualizarLEDs(alertaAtivo ? nivelAlerta : nivelRisco);
    atualizarLCD();
    publicarLeitura();

    // Log serial
    Serial.printf("[Sensor] Temp: %.1f°C | Umidade: %.1f%% | Chuva: %.1f mm (raw %d) | Risco local: %d\n",
                  temperatura, umidade, chuvaMm, chuvaRaw, nivelRisco);
  }

  // Heartbeat a cada INTERVALO_STATUS
  if (agora - ultimaStatus >= INTERVALO_STATUS) {
    ultimaStatus = agora;
    publicarStatus();
  }

  // Buzzer intermitente quando alerta ativo nível >= 4
  gerenciarBuzzer();
}

// ------------------------------------------------------------
//  WI-FI
// ------------------------------------------------------------
void conectarWifi() {
  Serial.printf("[WiFi] Conectando a %s", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  lcd.setCursor(0, 1);
  lcd.print("Conectando WiFi ");

  int tentativas = 0;
  while (WiFi.status() != WL_CONNECTED && tentativas < 20) {
    delay(500);
    Serial.print(".");
    tentativas++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\n[WiFi] Conectado! IP: %s\n", WiFi.localIP().toString().c_str());
    lcd.setCursor(0, 1);
    lcd.print("WiFi OK!        ");
    delay(800);
  } else {
    Serial.println("\n[WiFi] Falha na conexao. Continuando sem WiFi.");
    lcd.setCursor(0, 1);
    lcd.print("WiFi FALHOU     ");
    delay(800);
  }
}

// ------------------------------------------------------------
//  MQTT — CONEXÃO
// ------------------------------------------------------------
void conectarMQTT() {
  int tentativas = 0;

  while (!mqtt.connected() && tentativas < 5) {

    Serial.printf("[MQTT] Conectando ao broker %s...\n", MQTT_BROKER);

    lcd.setCursor(0, 1);
    lcd.print("Conectando MQTT ");

    if (mqtt.connect(MQTT_CLIENT, MQTT_USER, MQTT_PASSWORD)) {

      Serial.println("[MQTT] Conectado!");

      // Assina o tópico de alertas
      mqtt.subscribe(TOPIC_ALERTA.c_str());

      Serial.printf("[MQTT] Assinando: %s\n", TOPIC_ALERTA.c_str());

      // ==========================
      // MENSAGEM DE TESTE
      // ==========================
      bool enviado = mqtt.publish(
        "orbitalert/teste",
        "ESP32 conectado com sucesso!"
      );

      Serial.printf(
        "[MQTT] Publicacao de teste: %s\n",
        enviado ? "SUCESSO" : "FALHOU"
      );

      lcd.setCursor(0, 1);
      lcd.print("MQTT OK!        ");

      delay(600);

    } else {

      Serial.printf(
        "[MQTT] Falha (rc=%d). Tentando novamente em 3s...\n",
        mqtt.state()
      );

      delay(3000);
      tentativas++;
    }
  }
}

// ------------------------------------------------------------
//  MQTT — CALLBACK (mensagens recebidas)
// ------------------------------------------------------------
void callbackMQTT(char* topic, byte* payload, unsigned int length) {
  String mensagem = "";
  for (unsigned int i = 0; i < length; i++) mensagem += (char)payload[i];

  Serial.printf("[MQTT] Mensagem recebida em [%s]: %s\n", topic, mensagem.c_str());

  // Processa alerta da API
  if (String(topic) == TOPIC_ALERTA) {
    StaticJsonDocument<256> doc;
    DeserializationError err = deserializeJson(doc, mensagem);

    if (!err) {
      int nivel = doc["nivel_risco"] | 0;
      const char* tipo = doc["tipo_alerta"] | "desconhecido";
      const char* msg  = doc["mensagem"]    | "";

      if (nivel >= 1 && nivel <= 5) {
        nivelAlerta  = nivel;
        alertaAtivo  = (nivel >= 3);
        Serial.printf("[ALERTA] Nivel %d — %s\n", nivel, tipo);

        atualizarLEDs(nivel);
        atualizarLCD();

        // Exibe mensagem de alerta no Serial
        if (nivel >= 4) {
          Serial.println("!!! ALERTA CRITICO — ACIONAR EVACUACAO !!!");
        }
      }
    } else {
      Serial.printf("[MQTT] Erro ao parsear JSON: %s\n", err.c_str());
    }
  }
}

// ------------------------------------------------------------
//  PUBLICAR — LEITURA DOS SENSORES (Tópico 1)
// ------------------------------------------------------------
void publicarLeitura() {
  if (!mqtt.connected()) return;

  StaticJsonDocument<256> doc;
  doc["zona_id"]          = ZONA_ID;
  doc["temperatura_c"]    = serialized(String(temperatura, 1));
  doc["umidade_pct"]      = serialized(String(umidade, 1));
  doc["chuva_mm"]         = serialized(String(chuvaMm, 1));
  doc["chuva_raw"]        = chuvaRaw;
  doc["nivel_risco_local"]= nivelRisco;
  doc["dispositivo"]      = MQTT_CLIENT;

  char buffer[256];
  serializeJson(doc, buffer);
  mqtt.publish(TOPIC_LEITURA.c_str(), buffer);

  Serial.printf("[MQTT] Publicado em %s\n", TOPIC_LEITURA.c_str());
  Serial.println(buffer);
}

// ------------------------------------------------------------
//  PUBLICAR — HEARTBEAT (Tópico 3)
// ------------------------------------------------------------
void publicarStatus() {
  if (!mqtt.connected()) return;

  StaticJsonDocument<192> doc;
  doc["dispositivo"] = MQTT_CLIENT;
  doc["zona_id"]     = ZONA_ID;
  doc["status"]      = "online";
  doc["uptime_s"]    = millis() / 1000;
  doc["rssi_dbm"]    = WiFi.RSSI();

  char buffer[192];
  serializeJson(doc, buffer);
  mqtt.publish(TOPIC_STATUS, buffer);

  Serial.printf("[MQTT] Status publicado. Uptime: %lus\n", millis() / 1000);
}

// ------------------------------------------------------------
//  CALCULAR RISCO LOCAL (sem depender da API)
//  Lógica simples baseada nos sensores de campo
// ------------------------------------------------------------
void calcularRiscoLocal() {
  int risco = 1;

  // Chuva forte + umidade alta → risco alto
  if (chuvaMm > 50 && umidade > 90) {
    risco = 5;
  } else if (chuvaMm > 30 && umidade > 85) {
    risco = 4;
  } else if (chuvaMm > 15 && umidade > 75) {
    risco = 3;
  } else if (chuvaMm > 5 || umidade > 70) {
    risco = 2;
  } else {
    risco = 1;
  }

  nivelRisco = risco;
}

// ------------------------------------------------------------
//  ATUALIZAR LEDs conforme nível de risco
// ------------------------------------------------------------
void atualizarLEDs(int nivel) {
  digitalWrite(LED_VERDE,    LOW);
  digitalWrite(LED_AMARELO,  LOW);
  digitalWrite(LED_VERMELHO, LOW);

  switch (nivel) {
    case 1:
    case 2:
      digitalWrite(LED_VERDE, HIGH);
      break;
    case 3:
      digitalWrite(LED_AMARELO, HIGH);
      break;
    case 4:
    case 5:
      digitalWrite(LED_VERMELHO, HIGH);
      break;
    default:
      digitalWrite(LED_VERDE, HIGH);
  }
}

// ------------------------------------------------------------
//  ATUALIZAR LCD
// ------------------------------------------------------------
void atualizarLCD() {
  lcd.clear();

  // Linha 0: temperatura e umidade
  lcd.setCursor(0, 0);
  char linha0[17];
  snprintf(linha0, sizeof(linha0), "T:%.1fC U:%.0f%%  ", temperatura, umidade);
  lcd.print(linha0);

  // Linha 1: risco e status
  lcd.setCursor(0, 1);
  int nivelAtual = alertaAtivo ? nivelAlerta : nivelRisco;

  switch (nivelAtual) {
    case 1: lcd.print("RISCO 1 BAIXO   "); break;
    case 2: lcd.print("RISCO 2 BAIXO   "); break;
    case 3: lcd.print("RISCO 3 MODERADO"); break;
    case 4: lcd.print("RISCO 4 ALTO!!! "); break;
    case 5: lcd.print("RISCO 5 CRITICO!"); break;
    default: lcd.print("AGUARDANDO...   "); break;
  }
}

// ------------------------------------------------------------
//  BUZZER — beep intermitente em nível 4-5
// ------------------------------------------------------------
void gerenciarBuzzer() {
  int nivelAtual = alertaAtivo ? nivelAlerta : nivelRisco;

  if (nivelAtual >= 4) {
    unsigned long agora = millis();
    if (agora - ultimaBuzzer >= INTERVALO_BUZZER) {
      ultimaBuzzer  = agora;
      buzzerEstado  = !buzzerEstado;
      digitalWrite(BUZZER_PIN, buzzerEstado ? HIGH : LOW);
    }
  } else {
    // Garante que buzzer fica desligado fora de alerta
    if (buzzerEstado) {
      buzzerEstado = false;
      digitalWrite(BUZZER_PIN, LOW);
    }
  }
}

// ------------------------------------------------------------
//  CONVERSÃO: raw do ADC (0-4095) → mm de chuva estimados
//  Sensor FC-37: valor alto = seco, valor baixo = molhado
// ------------------------------------------------------------
float rawParaMm(int raw) {
  // Inverte: 4095 = seco (0 mm), 0 = muito molhado (~80 mm)
  float normalizado = 1.0 - (raw / 4095.0);
  return normalizado * 80.0;
}
