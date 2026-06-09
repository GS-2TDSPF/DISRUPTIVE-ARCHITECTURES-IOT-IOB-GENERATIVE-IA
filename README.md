# DISRUPTIVE-ARCHITECTURES-IOT-IOB-GENERATIVE-IA

<div align="center">

<img src="https://raw.githubusercontent.com/orbitalert-gs/orbitalert-geral-/main/assets/logoORBITALERT.png" width="280" alt="OrbitAlert Logo"/>

# 🛰️ OrbitAlert — IoT Station
### Disruptive Architectures: IoT, IoB & Generative IA
**FIAP — Global Solution 2026/1 · Turma 2TDS**

[![Wokwi Simulation](https://img.shields.io/badge/Wokwi-Simulação%20Online-green?style=for-the-badge&logo=arduino)](https://wokwi.com)
[![MQTT](https://img.shields.io/badge/MQTT-HiveMQ%20Cloud-purple?style=for-the-badge)](https://www.hivemq.com/mqtt/public-mqtt-broker/)
[![ESP32](https://img.shields.io/badge/Hardware-ESP32-blue?style=for-the-badge)](https://www.espressif.com/en/products/socs/esp32)
[![License](https://img.shields.io/badge/License-MIT-yellow?style=for-the-badge)](LICENSE)

</div>

---

## 📌 Sobre este repositório

Este repositório contém o **módulo IoT** da plataforma **OrbitAlert** — uma estação de campo baseada em **ESP32** que coleta dados ambientais em tempo real (umidade, temperatura, precipitação) e os publica via **MQTT** para a API central da solução.

A estação IoT é o **elo físico** entre os dados orbitais do satélite Sentinel-1 e a realidade no solo: enquanto o satélite detecta variações de umidade no macronível, o ESP32 valida essas anomalias localmente, tornando os alertas mais precisos e confiáveis.

> **Repositório central do projeto:** [orbitalert-gs/orbitalert-geral](https://github.com/orbitalert-gs/orbitalert-geral-)

---

## 👥 Equipe

| Nome | RM |
|---|---|
| Gabriel Sbrana Campos | RM 565849 |
| Moisés Waidemann | RM 563719 |
| Thiago Rodrigues da Mota | RM 563765 |
| Richard Freitas | RM 566127 |

---

## 🎥 Vídeo Demonstrativo

| Conteúdo | Link | Duração |
|---|---|---|
| Demo do sistema IoT | [▶ Assistir no YouTube](#) | até 3 min |

---

## 🔗 Links Úteis

| Recurso | Link |
|---|---|
| 🔴 Simulação Wokwi | [Abrir simulação](#) |
| 🌐 Broker MQTT (HiveMQ) | [broker.hivemq.com](https://broker.hivemq.com) |
| 📡 API Java (backend) | [orbitalert-java](#) |
| 📱 App Mobile | [orbitalert-mobile](#) |
| 🗄️ Banco de Dados | [orbitalert-database](#) |

---

## 🏗️ Arquitetura da Estação IoT

```
┌───────────────────────────────────────────────────────────────┐
│                    ESTAÇÃO ORBITALERT — ESP32                 │
│                                                               │
│   ENTRADAS                        SAÍDAS                      │
│   ─────────────────────           ─────────────────────────   │
│   DHT22 (GPIO 4)                  LED RGB (GPIO 25/26/27)     │
│   → Temperatura (°C)              → Verde  = Risco 1-2        │
│   → Umidade relativa (%)          → Amarelo = Risco 3         │
│                                   → Vermelho = Risco 4-5      │
│   Rain Sensor (GPIO 34)                                       │
│   → Nível de chuva (mm)           Buzzer (GPIO 32)            │
│   → Sensor analógico              → Alarme sonoro (Risco 4-5) │
│                                                               │
│   INTERFACE LOCAL                 COMUNICAÇÃO                 │
│   ─────────────────────           ─────────────────────────   │
│   LCD I2C 16x2                    Wi-Fi → Broker MQTT         │
│   SDA: GPIO 21 / SCL: GPIO 22     Pub: leituras dos sensores  │
│   → Exibe: risco, temp, umidade   Sub: nível de risco da API  │
└───────────────────────────────────────────────────────────────┘
                            │ MQTT
                            ▼
              ┌─────────────────────────┐
              │   Broker HiveMQ Cloud   │
              └────────────┬────────────┘
                           │
                           ▼
              ┌─────────────────────────┐
              │   API REST — Java       │
              │   (subscriber MQTT)     │
              │   → Grava TB_LEITURA_IOT│
              │   → Cruza com dados SAR │
              │   → Atualiza TB_ALERTA  │
              └─────────────────────────┘
```

---

## 🔧 Hardware — Componentes

| Componente | Função | Pino ESP32 |
|---|---|---|
| **ESP32 DevKit v1** | Microcontrolador principal | — |
| **DHT22** | Sensor de temperatura e umidade | GPIO 4 |
| **Rain Sensor (FC-37)** | Sensor analógico de precipitação | GPIO 34 |
| **LED RGB (cátodo comum)** | Indicador visual de nível de risco | GPIO 25 / 26 / 27 |
| **Buzzer passivo** | Alarme sonoro em nível 4-5 | GPIO 32 |
| **LCD 16x2 I2C** | Interface local de exibição | SDA 21 / SCL 22 |
| **Resistores 220Ω** | Proteção dos LEDs | — |

> A implementação pode ser realizada com **montagem física em protoboard** ou via **simulação no Wokwi**.

---

## 📡 Tópicos MQTT Documentados

A estação utiliza o broker público **`broker.hivemq.com`** na porta **`1883`**.

### Tópico 1 — Publicação de leituras dos sensores

```
orbitalert/zona/{zona_id}/leitura
```

**Direção:** ESP32 → Broker (PUBLISH)  
**Frequência:** a cada 10 segundos  
**QoS:** 1

**Payload exemplo:**
```json
{
  "zona_id": "SP-001",
  "timestamp": "2026-06-03T10:30:00Z",
  "temperatura_c": 22.3,
  "umidade_pct": 87.5,
  "chuva_mm": 14.2,
  "chuva_raw": 2048,
  "nivel_risco_local": 3,
  "dispositivo": "orbitalert-esp32-001"
}
```

---

### Tópico 2 — Recebimento de alerta da API

```
orbitalert/zona/{zona_id}/alerta
```

**Direção:** API → Broker → ESP32 (SUBSCRIBE)  
**Descrição:** A API publica o índice de risco calculado após cruzar os dados IoT com as imagens SAR do Sentinel-1. O ESP32 assina esse tópico e reage alterando o LED e o buzzer.  
**QoS:** 2

**Payload exemplo:**
```json
{
  "zona_id": "SP-001",
  "nivel_risco": 4,
  "tipo_alerta": "deslizamento",
  "mensagem": "RISCO ALTO - POSSÍVEL DESLIZAMENTO EM 48H",
  "timestamp": "2026-06-03T10:35:00Z",
  "fonte": "sentinel-1-sar + iot-fusion"
}
```

**Ação do ESP32 por nível:**
| Nível | LED | Buzzer | LCD |
|---|---|---|---|
| 1–2 | 🟢 Verde | Desligado | `RISCO BAIXO` |
| 3 | 🟡 Amarelo | Desligado | `RISCO MODERADO` |
| 4–5 | 🔴 Vermelho | Ligado (beep intermitente) | `⚠ ALERTA! EVACUAR` |

---

### Tópico 3 — Heartbeat / status da estação

```
orbitalert/sistema/status
```

**Direção:** ESP32 → Broker (PUBLISH)  
**Frequência:** a cada 60 segundos  
**QoS:** 0

**Payload exemplo:**
```json
{
  "dispositivo": "orbitalert-esp32-001",
  "zona_id": "SP-001",
  "status": "online",
  "uptime_s": 3600,
  "rssi_dbm": -65,
  "timestamp": "2026-06-03T10:30:00Z"
}
```

---

## 🗂️ Estrutura do Repositório

```
orbitalert-iot/
├── firmware/
│   └── orbitalert_esp32/
│       └── orbitalert_esp32.ino    ← código principal Arduino
├── wokwi/
│   ├── diagram.json                ← circuito simulado (Wokwi)
│   └── wokwi.toml                  ← configuração do projeto Wokwi
├── dashboard/
│   └── index.html                  ← dashboard web de visualização
├── docs/
│   ├── arquitetura-iot.png         ← diagrama do hardware
│   ├── mqtt-topics.md              ← documentação detalhada dos tópicos
│   └── wiring-diagram.png          ← esquema de ligação dos componentes
└── README.md
```

---

## ▶️ Como rodar — Simulação no Wokwi

### Pré-requisitos

- Conta gratuita em [wokwi.com](https://wokwi.com)
- Nenhuma instalação necessária para simulação

### Passo a passo

**1. Clone o repositório**
```bash
git clone https://github.com/orbitalert-gs/orbitalert-iot.git
cd orbitalert-iot
```

**2. Abra a simulação no Wokwi**

Acesse o link da simulação: [🔴 Abrir no Wokwi](#)

Ou importe manualmente:
- Acesse [wokwi.com](https://wokwi.com) → **New Project** → **Import**
- Faça upload do arquivo `wokwi/diagram.json`
- Faça upload do arquivo `firmware/orbitalert_esp32/orbitalert_esp32.ino`

**3. Configure as credenciais Wi-Fi e MQTT**

No arquivo `orbitalert_esp32.ino`, edite as linhas:
```cpp
const char* WIFI_SSID     = "Wokwi-GUEST";     // rede simulada do Wokwi
const char* WIFI_PASSWORD = "";                  // sem senha na rede simulada
const char* MQTT_BROKER   = "broker.hivemq.com";
const int   MQTT_PORT     = 1883;
const char* ZONA_ID       = "SP-001";            // ID da zona monitorada
```

**4. Execute a simulação**
- Clique em **▶ Start Simulation**
- Observe o LCD exibindo as leituras em tempo real
- Ajuste o potenciômetro do sensor de chuva para simular precipitação
- Monitore as mensagens MQTT no painel **Serial Monitor**

**5. Visualize os dados no dashboard**
- Abra `dashboard/index.html` no navegador
- Os dados chegam via WebSocket do broker público

---

## ▶️ Como rodar — Hardware Físico

### Pré-requisitos

- [Arduino IDE 2.x](https://www.arduino.cc/en/software) instalado
- Placa **ESP32** configurada na IDE ([tutorial de instalação](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html))

### Bibliotecas necessárias

Instale via **Arduino IDE → Tools → Manage Libraries**:

| Biblioteca | Versão | Instalação |
|---|---|---|
| `DHT sensor library` | ≥ 1.4.4 | Adafruit DHT |
| `Adafruit Unified Sensor` | ≥ 1.1.9 | Adafruit |
| `PubSubClient` | ≥ 2.8.0 | Nick O'Leary |
| `LiquidCrystal I2C` | ≥ 1.1.2 | Frank de Brabander |
| `WiFi` | — | Built-in ESP32 |
| `ArduinoJson` | ≥ 7.0.0 | Benoit Blanchon |

### Montagem do circuito

Siga o esquema em `docs/wiring-diagram.png`. Conexões resumidas:

```
DHT22     VCC → 3.3V | GND → GND | DATA → GPIO 4
Rain Sensor AO → GPIO 34 | VCC → 3.3V | GND → GND
LED R     → resistor 220Ω → GPIO 25
LED G     → resistor 220Ω → GPIO 26
LED B     → resistor 220Ω → GPIO 27
Buzzer    (+) → GPIO 32 | (-) → GND
LCD I2C   VCC → 5V | GND → GND | SDA → GPIO 21 | SCL → GPIO 22
```

### Upload do firmware

```bash
# Na Arduino IDE:
# 1. Selecione: Tools → Board → ESP32 Dev Module
# 2. Selecione: Tools → Port → (porta COM do seu ESP32)
# 3. Abra: firmware/orbitalert_esp32/orbitalert_esp32.ino
# 4. Edite WIFI_SSID e WIFI_PASSWORD para sua rede
# 5. Clique em → Upload (Ctrl+U)
```

---

## 📊 Dashboard de Visualização

O arquivo `dashboard/index.html` oferece uma interface web que se conecta ao broker MQTT via WebSocket e exibe:

- Temperatura e umidade em tempo real (gauge animado)
- Nível de precipitação (gráfico de linha — últimos 30 minutos)
- Índice de risco atual (1–5) com cor correspondente
- Log de alertas recebidos da API
- Status de conexão da estação

Para rodar localmente:
```bash
# Basta abrir no navegador — sem dependências de servidor
open dashboard/index.html
# ou
xdg-open dashboard/index.html  # Linux
```

---

## 🔗 Integração com a API Java

O módulo IoT se integra ao backend via MQTT. O fluxo completo:

```
ESP32 publica leitura
       │
       ▼
Broker HiveMQ (orbitalert/zona/SP-001/leitura)
       │
       ▼
API Java (subscriber) → grava em TB_LEITURA_IOT (Oracle)
       │
       ▼
Modelo de IA cruza dados IoT + SAR do Sentinel-1
       │
       ├─ Risco < 3 → sem ação
       └─ Risco ≥ 4 → publica em orbitalert/zona/SP-001/alerta
                            │
                            ▼
                      ESP32 acende LED vermelho + buzzer
                      LCD exibe: "⚠ ALERTA NÍVEL 4"
```

**Endpoint da API que recebe dados IoT (REST fallback):**
```
POST /api/leituras-iot
Content-Type: application/json

{
  "zonaId": "SP-001",
  "temperatura": 22.3,
  "umidade": 87.5,
  "chuvaMm": 14.2,
  "dispositivo": "orbitalert-esp32-001"
}
```

---

## 🧪 Testando os tópicos MQTT

Você pode testar os tópicos usando o **MQTT Explorer** ou o cliente `mosquitto_pub/sub`:

```bash
# Instalar cliente mosquitto
sudo apt install mosquitto-clients

# Assinar o tópico de leituras (receber dados do ESP32)
mosquitto_sub -h broker.hivemq.com -p 1883 \
  -t "orbitalert/zona/SP-001/leitura" -v

# Simular um alerta da API para o ESP32
mosquitto_pub -h broker.hivemq.com -p 1883 \
  -t "orbitalert/zona/SP-001/alerta" \
  -m '{"zona_id":"SP-001","nivel_risco":4,"tipo_alerta":"deslizamento","mensagem":"RISCO ALTO"}'

# Monitorar status da estação
mosquitto_sub -h broker.hivemq.com -p 1883 \
  -t "orbitalert/sistema/status" -v
```

---

## ✅ Checklist de Requisitos da Disciplina

| Requisito | Status |
|---|---|
| ESP32 como microcontrolador | ✅ |
| 2 entradas (DHT22 + Rain Sensor) | ✅ |
| 2 saídas (LED RGB + Buzzer) | ✅ |
| 1 interface local (LCD I2C 16x2) | ✅ |
| Comunicação via Wi-Fi | ✅ |
| MQTT implementado | ✅ |
| 3+ tópicos/endpoints JSON documentados | ✅ |
| Dashboard para visualização | ✅ |
| Simulação disponível no Wokwi | ✅ |
| Vídeo de até 3 minutos | ✅ |
| GitHub público com documentação | ✅ |

---

## 🛠️ Tecnologias Utilizadas

| Tecnologia | Uso |
|---|---|
| **C++ / Arduino** | Firmware do ESP32 |
| **MQTT (PubSubClient)** | Comunicação IoT → API |
| **HiveMQ Cloud** | Broker MQTT público |
| **DHT22** | Sensor de temperatura e umidade |
| **FC-37 Rain Sensor** | Sensor de precipitação |
| **LCD I2C** | Interface local |
| **Wokwi** | Simulação do circuito |
| **ArduinoJson** | Serialização dos payloads JSON |
| **HTML/CSS/JS + MQTT.js** | Dashboard de visualização |

---

## 📚 Referências

- [Documentação oficial ESP32 — Espressif](https://docs.espressif.com/projects/esp32/)
- [PubSubClient — MQTT para Arduino](https://pubsubclient.knolleary.net/)
- [HiveMQ — Public MQTT Broker](https://www.hivemq.com/mqtt/public-mqtt-broker/)
- [Wokwi — Simulador ESP32](https://wokwi.com)
- [DHT22 Datasheet](https://www.sparkfun.com/datasheets/Sensors/Temperature/DHT22.pdf)
- [OrbitAlert — Repositório Geral](https://github.com/orbitalert-gs/orbitalert-geral-)

---

<div align="center">

**OrbitAlert IoT Station** · FIAP Global Solution 2026/1  
_Dados do campo para salvar vidas — validando o que o satélite vê lá de cima._

</div>
