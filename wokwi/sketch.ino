#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <LiquidCrystal_I2C.h>
#include <ArduinoJson.h>

// ===== WIFI =====
const char* ssid     = "Wokwi-GUEST";
const char* password = "";

// ===== MQTT — HiveMQ Cloud =====
const char* mqtt_server = "c9d03d6e4bf24b29b2a8b4fa3572a6b3.s1.eu.hivemq.cloud";
const int   mqtt_port   = 8883;
const char* mqtt_user   = "rm563719";
const char* mqtt_pass   = "Fiapinhos12@";
const char* client_id   = "orbitalert-estacao-001";

// ===== ID DA ESTACAO (fixo para simulacao) =====
const int ID_ESTACAO = 1;

// ===== TOPICOS =====
char topic_temp[60];
char topic_chuva[60];
char topic_alerta[60];
char topic_status[60];

// ===== PINOS =====
#define DHT_PIN       14   // DHT22 — temperatura + umidade
#define BTN_CHUVA_PIN 12   // Botao — simula chuva intensa (2 mm por ciclo)
#define LED_VERDE     26   // Risco 1-2 (ok)
#define LED_VERMELHO  27   // Risco 3-5 (alerta)

// ===== SENSORES =====
#define DHT_TYPE DHT22
DHT dht(DHT_PIN, DHT_TYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ===== ESTADO =====
float   g_temperatura  = 0.0;
float   g_umidade      = 0.0;
float   g_chuva_mm     = 0.0;
int     g_risco        = 1;
int     leituras_alto  = 0;          // consecutivas com risco >= 4
const int LIMITE_CRITICO = 3;        // 3 leituras seguidas → alerta critico

// ===== CLIENTES =====
WiFiClientSecure espClient;
PubSubClient client(espClient);

// ===== LCD pagina atual =====
int lcdPagina = 0;
unsigned long ultimaLcd = 0;

// ============================================================
// WIFI
// ============================================================
void setup_wifi() {
  Serial.print("Conectando WiFi");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi OK — IP: " + WiFi.localIP().toString());
}

// ============================================================
// MQTT
// ============================================================
void reconnect() {
  while (!client.connected()) {
    Serial.print("Conectando MQTT...");
    if (client.connect(client_id, mqtt_user, mqtt_pass)) {
      Serial.println(" conectado!");
      // publica status online ao conectar
      client.publish(topic_status, "{\"status\":\"online\",\"estacao\":1}");
    } else {
      Serial.print(" falha rc=");
      Serial.print(client.state());
      Serial.println(" tentando em 3s");
      delay(3000);
    }
  }
}

// ============================================================
// CALCULO DE RISCO 1-5
// Espelha o RiscoCalculationService.java do backend
// ============================================================
int calcularRisco(float temp, float umid, float chuva) {
  int pontos = 0;

  // Fator chuva (peso 40)
  if      (chuva > 100) pontos += 40;
  else if (chuva > 50)  pontos += 35;
  else if (chuva > 30)  pontos += 25;
  else if (chuva > 15)  pontos += 15;
  else if (chuva > 5)   pontos += 5;

  // Fator umidade (peso 35)
  if      (umid > 95) pontos += 35;
  else if (umid > 85) pontos += 28;
  else if (umid > 75) pontos += 18;
  else if (umid > 65) pontos += 8;

  // Fator temperatura (peso 15)
  if (temp < 0 || temp > 40) pontos += 3;
  else if (temp > 30)        pontos += 2;

  // Correlacao chuva + umidade (peso 10)
  if      (chuva > 20 && umid > 85) pontos += 10;
  else if (chuva > 10 && umid > 75) pontos += 5;

  if      (pontos <= 15) return 1;
  else if (pontos <= 30) return 2;
  else if (pontos <= 50) return 3;
  else if (pontos <= 70) return 4;
  else                   return 5;
}

// ============================================================
// PUBLICAR TEMPERATURA / UMIDADE
// ============================================================
void publicarTemperatura(float temp, float umid) {
  StaticJsonDocument<200> doc;
  doc["id_estacao"] = ID_ESTACAO;
  doc["sensor"]     = "dht22";
  doc["temperatura"] = serialized(String(temp, 1));
  doc["umidade"]    = serialized(String(umid, 1));
  doc["unidade"]    = "C/%";

  char buffer[200];
  serializeJson(doc, buffer);
  client.publish(topic_temp, buffer);

  Serial.println("[TEMP] " + String(buffer));
}

// ============================================================
// PUBLICAR CHUVA + RISCO
// ============================================================
void publicarChuva(float chuva, int risco) {
  StaticJsonDocument<200> doc;
  doc["id_estacao"]   = ID_ESTACAO;
  doc["sensor"]       = "pluviometro";
  doc["chuva_mm"]     = serialized(String(chuva, 1));
  doc["indice_risco"] = risco;
  doc["unidade"]      = "mm";

  char buffer[200];
  serializeJson(doc, buffer);
  client.publish(topic_chuva, buffer);

  Serial.println("[CHUVA] " + String(buffer));
}

// ============================================================
// PUBLICAR ALERTA
// ============================================================
void publicarAlerta(const char* tipo, float valor, const char* descricao) {
  StaticJsonDocument<256> doc;
  doc["id_estacao"] = ID_ESTACAO;
  doc["tipo"]       = tipo;
  doc["valor"]      = serialized(String(valor, 1));
  doc["descricao"]  = descricao;

  char buffer[256];
  serializeJson(doc, buffer);
  client.publish(topic_alerta, buffer);

  Serial.println("[ALERTA] " + String(buffer));
}

// ============================================================
// VERIFICAR ALERTAS
// ============================================================
void verificarAlertas(float temp, float umid, float chuva, int risco) {

  // Alerta de chuva extrema
  if (chuva > 50.0) {
    publicarAlerta("CHUVA_EXTREMA", chuva,
      "Precipitacao acima de 50mm/h. Risco de deslizamento.");
  }

  // Alerta de umidade critica
  if (umid > 95.0) {
    publicarAlerta("UMIDADE_CRITICA", umid,
      "Umidade acima de 95%. Solo com baixa coesao.");
  }

  // Alerta de temperatura anomala
  if (temp > 40.0 || temp < 0.0) {
    publicarAlerta("TEMPERATURA_ANOMALA", temp,
      "Temperatura fora da faixa normal. Verificar sensor.");
  }

  // Alerta de risco critico persistente (3 leituras seguidas >= 4)
  if (risco >= 4) {
    leituras_alto++;
    if (leituras_alto >= LIMITE_CRITICO) {
      publicarAlerta("RISCO_CRITICO", (float)risco,
        "Indice de risco critico por 3 ciclos consecutivos. EVACUAR AREA.");
      leituras_alto = 0; // reset para nao ficar spamando
    }
  } else {
    leituras_alto = 0;
  }
}

// ============================================================
// LEDS
// ============================================================
void atualizarLeds(int risco) {
  if (risco <= 2) {
    digitalWrite(LED_VERDE,    HIGH);
    digitalWrite(LED_VERMELHO, LOW);
  } else {
    digitalWrite(LED_VERDE,    LOW);
    digitalWrite(LED_VERMELHO, HIGH);
  }
}

// ============================================================
// LCD
// ============================================================
const char* riscoStr(int r) {
  switch (r) {
    case 1: return "1-BAIXO ";
    case 2: return "2-LEVE  ";
    case 3: return "3-MOD   ";
    case 4: return "4-ALTO  ";
    case 5: return "5-CRIT! ";
    default: return "---     ";
  }
}

void atualizarLcd(float temp, float umid, float chuva, int risco) {
  if (millis() - ultimaLcd < 3000) return;
  ultimaLcd = millis();
  lcdPagina = (lcdPagina + 1) % 3;

  lcd.clear();
  switch (lcdPagina) {
    case 0:
      lcd.setCursor(0, 0); lcd.printf("Temp: %.1fC", temp);
      lcd.setCursor(0, 1); lcd.printf("Umid: %.1f%%", umid);
      break;
    case 1:
      lcd.setCursor(0, 0); lcd.printf("Chuva:%.1fmm", chuva);
      lcd.setCursor(0, 1); lcd.printf("Risco:%s", riscoStr(risco));
      break;
    case 2:
      lcd.setCursor(0, 0); lcd.print("OrbitAlert IoT");
      lcd.setCursor(0, 1); lcd.print("FIAP GS 2026/1");
      break;
  }
}

// ============================================================
// SETUP
// ============================================================
void setup() {
  Serial.begin(115200);
  delay(500);

  // Monta topicos com id_estacao
  sprintf(topic_temp,   "orbitalert/estacao/%d/temperatura", ID_ESTACAO);
  sprintf(topic_chuva,  "orbitalert/estacao/%d/chuva",       ID_ESTACAO);
  sprintf(topic_alerta, "orbitalert/estacao/%d/alerta",      ID_ESTACAO);
  sprintf(topic_status, "orbitalert/estacao/%d/status",      ID_ESTACAO);

  Serial.println("=== OrbitAlert Estacao IoT ===");
  Serial.println("Topicos MQTT:");
  Serial.println("  " + String(topic_temp));
  Serial.println("  " + String(topic_chuva));
  Serial.println("  " + String(topic_alerta));
  Serial.println("  " + String(topic_status));

  // GPIO
  pinMode(BTN_CHUVA_PIN, INPUT_PULLUP);
  pinMode(LED_VERDE,     OUTPUT);
  pinMode(LED_VERMELHO,  OUTPUT);

  // LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0); lcd.print("OrbitAlert IoT");
  lcd.setCursor(0, 1); lcd.print("Iniciando...");

  // DHT22
  dht.begin();

  // WiFi + MQTT
  setup_wifi();
  espClient.setInsecure(); // TLS sem verificacao de certificado (ok para dev)
  client.setServer(mqtt_server, mqtt_port);
}

// ============================================================
// LOOP
// ============================================================
void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // Ler DHT22
  float temp = dht.readTemperature();
  float umid = dht.readHumidity();
  if (isnan(temp)) temp = 24.0;
  if (isnan(umid)) umid = 70.0;

  // Botao simula chuva intensa (acumula 2mm/ciclo pressionado)
  bool btnPressionado = (digitalRead(BTN_CHUVA_PIN) == LOW);
  if (btnPressionado) {
    g_chuva_mm += 2.0;
    if (g_chuva_mm > 100.0) g_chuva_mm = 100.0;
  } else {
    if (g_chuva_mm > 0) g_chuva_mm -= 0.5;
    if (g_chuva_mm < 0) g_chuva_mm = 0;
  }

  // Salvar estado global
  g_temperatura = temp;
  g_umidade     = umid;
  g_risco       = calcularRisco(temp, umid, g_chuva_mm);

  Serial.println("-----");
  publicarTemperatura(temp, umid);
  publicarChuva(g_chuva_mm, g_risco);
  verificarAlertas(temp, umid, g_chuva_mm, g_risco);

  atualizarLeds(g_risco);
  atualizarLcd(temp, umid, g_chuva_mm, g_risco);

  delay(3000); // publica a cada 3 segundos (igual ao PetTrack)
}
