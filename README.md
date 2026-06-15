# 🛰️ OrbitAlert — Estação IoT (ESP32)

> **FIAP Global Solution 2026/1 · Disruptive Architectures: IoT, IoB & Generative IA**  
> Monitoramento de zonas de risco via ESP32 + MQTT HiveMQ + Node-RED Dashboard + API Java

---

## 👥 Equipe

| Nome | RM | Turma |
|---|---|---|
| Gabriel Sbrana Campos | 565849 | 2TDS — Fevereiro |
| Moisés Waidemann | 563719 | 2TDS — Fevereiro |
| Thiago Rodrigues da Mota | 563650 | 2TDS — Fevereiro |
| Richard Freitas | 566127 | 2TDS — Fevereiro |

---

## 🎥 Vídeo de Demonstração

| Conteúdo | Link | Duração máxima |
|---|---|---|
| Demo do sistema IoT funcionando | ▶️ **[https://www.youtube.com/watch?v=B4kl9DtTPCo](#)** | 3 minutos |

> O vídeo deve mostrar: simulação rodando no Wokwi, Serial Monitor com publicações MQTT, Node-RED recebendo dados, dashboard com gauges e gráficos atualizando, debug mostrando leituras e alertas sendo salvos na API.

---

## 📋 Requisitos da Disciplina

### Entrega do Portal — 70%

**Protótipo ESP32 (50% da nota total):**

| Requisito | Status | Implementação |
|---|---|---|
| ✅ 2 entradas | ✔️ | DHT22 (temp + umidade) · Botão (simula chuva) |
| ✅ 2 saídas | ✔️ | LED Verde (risco ok) · LED Vermelho (alerta) |
| ✅ 1 interface local | ✔️ | LCD I2C 16×2 com 3 telas alternadas |
| ✅ Comunicação Wi-Fi | ✔️ | WiFi.begin("Wokwi-GUEST") |
| ✅ WebServer / API REST / MQTT | ✔️ | MQTT TLS para HiveMQ Cloud (porta 8883) |
| ✅ 3+ endpoints/tópicos JSON documentados | ✔️ | 4 tópicos MQTT documentados abaixo |
| ✅ Dashboard | ✔️ | Node-RED Dashboard em `http://localhost:1880/ui` |

**Vídeo de até 3 minutos (15% da nota total):** ▶️ [ver link acima](#)

**GitHub público + documentação (5% da nota total):** este repositório

### Apresentação Presencial — 30%

- Demonstração da solução IoT funcionando ao vivo
- Todos os integrantes explicam parte da arquitetura
- Responder perguntas de esclarecimento do professor

---

## 🎯 Contexto da Solução

O **OrbitAlert** usa dados do satélite Sentinel-1 (ESA/Copernicus) e IA para antecipar deslizamentos e enchentes com até 48h de antecedência. Esta estação IoT valida os dados orbitais em campo — sensores ESP32 publicam temperatura, umidade e precipitação em tempo real, alimentando o mesmo índice de risco calculado pelo modelo de IA.

---

## 🏗️ Arquitetura do Sistema IoT

```
┌──────────────────────────────────────────────────────────────┐
│                    ESP32 (Wokwi)                             │
│  DHT22 → temperatura + umidade    GPIO 14                    │
│  Botão → simula chuva intensa     GPIO 12                    │
│  LED Verde → risco 1-2 (ok)       GPIO 26                    │
│  LED Vermelho → risco 3-5         GPIO 27                    │
│  LCD I2C 16×2 → interface local   SDA 21 / SCL 22            │
└──────────────────────┬───────────────────────────────────────┘
                       │ Wi-Fi + MQTT TLS (porta 8883)
                       ▼
┌──────────────────────────────────────────────────────────────┐
│         HiveMQ Cloud (Broker MQTT)                           │
│  c9d03d6e4bf24b29b2a8b4fa3572a6b3.s1.eu.hivemq.cloud        │
│  Topic: orbitalert/estacao/1/#                               │
└──────────┬───────────────────────────────────────────────────┘
           │ Subscribe orbitalert/#
           ▼
┌──────────────────────────────────────────────────────────────┐
│              Node-RED                                        │
│  Parse JSON → Roteador → Trata temperatura                   │
│                       → Trata chuva + risco                  │
│                       → Trata alerta ESP32                   │
│                       → Trata status online                  │
│  Login JWT automático → POST com Authorization header        │
└──────────┬─────────────────────────────────────────────────┬─┘
           │ POST /leitura-iot/mqtt                          │ POST /alerta/novo
           ▼                                                 ▼
┌─────────────────────────────────────────────────────────────┐
│          API Java Spring Boot (Render)                      │
│  https://java-advanced-2-7tix.onrender.com                  │
│  JWT Security · Swagger · Oracle DB                         │
└─────────────────────────────────────────────────────────────┘
           │                                                  │
           ▼                                                  ▼
    TB_LEITURA_IOT                                       TB_ALERTA
```

---

## 🔧 Hardware — Pinagem

| Componente | Tipo | Pino ESP32 | Função |
|---|---|---|---|
| **DHT22** | Entrada 1 | GPIO 14 | Temperatura + Umidade |
| **Botão** | Entrada 2 | GPIO 12 | Simula chuva intensa (2mm/ciclo) |
| **LED Verde** | Saída 1 | GPIO 26 | Risco 1-2 — condição normal |
| **LED Vermelho** | Saída 2 | GPIO 27 | Risco 3-5 — alerta ativo |
| **LCD I2C 16×2** | Interface local | SDA 21 / SCL 22 | Exibe dados em 3 telas |

---

## 📡 Tópicos MQTT Documentados

### `orbitalert/estacao/1/temperatura`
Publicado a cada 3 segundos com dados do DHT22.

```json
{
  "id_estacao": 1,
  "sensor": "dht22",
  "temperatura": "24.2",
  "umidade": "76.5",
  "unidade": "C/%"
}
```

---

### `orbitalert/estacao/1/chuva`
Publicado a cada 3 segundos com precipitação e índice de risco calculado.

```json
{
  "id_estacao": 1,
  "sensor": "pluviometro",
  "chuva_mm": "5.0",
  "indice_risco": 3,
  "unidade": "mm"
}
```

---

### `orbitalert/estacao/1/alerta`
Publicado apenas quando um limiar crítico é ultrapassado.

```json
{
  "id_estacao": 1,
  "tipo": "CHUVA_EXTREMA",
  "valor": "52.0",
  "descricao": "Precipitacao acima de 50mm/h. Risco de deslizamento."
}
```

**Tipos de alerta:**

| Tipo | Gatilho |
|---|---|
| `CHUVA_EXTREMA` | chuva acumulada > 50mm |
| `UMIDADE_CRITICA` | umidade > 95% |
| `TEMPERATURA_ANOMALA` | temp < 0°C ou > 40°C |
| `RISCO_CRITICO` | risco ≥ 4 por 3 ciclos consecutivos |

---

### `orbitalert/estacao/1/status`
Publicado ao conectar ao broker.

```json
{ "status": "online", "estacao": 1 }
```

---

## 📊 Algoritmo de Risco (1–5)

O índice é calculado localmente no ESP32, espelhando o `RiscoCalculationService.java` do backend:

| Fator | Peso | Limiar → Pontos |
|---|---|---|
| **Precipitação** | 40% | >5mm→5 / >15mm→15 / >30mm→25 / >50mm→35 / >100mm→40 |
| **Umidade** | 35% | >65%→8 / >75%→18 / >85%→28 / >95%→35 |
| **Temperatura** | 15% | >30°C→2 / <0 ou >40°C→3 |
| **Correlação** | 10% | chuva>10+umid>75→5 / chuva>20+umid>85→10 |

| Nível | Pontuação | Ação |
|---|---|---|
| 1 — Baixo | ≤ 15 | LED verde aceso |
| 2 — Leve | 16–30 | LED verde aceso |
| 3 — Moderado | 31–50 | Ambos os LEDs piscando |
| 4 — Alto | 51–70 | LED vermelho piscando rápido |
| 5 — Crítico | > 70 | LED vermelho piscando rápido + alerta MQTT |

---

## 🖥️ LCD 16×2 — Telas (alterna a cada 3s)

```
┌────────────────┐    ┌────────────────┐    ┌────────────────┐
│ Temp: 24.2C    │    │ Chuva: 5.0mm   │    │ OrbitAlert IoT │
│ Umid: 76.5%    │    │ Risco:3-MOD    │    │ FIAP GS 2026/1 │
└────────────────┘    └────────────────┘    └────────────────┘
     Tela 1                Tela 2                Tela 3
```

---

## 🌐 Links

| Recurso | URL |
|---|---|
| **Swagger da API Java** | [java-advanced-2-7tix.onrender.com/swagger-ui/index.html](https://java-advanced-2-7tix.onrender.com/swagger-ui/index.html) |
| **Simulação Wokwi** | [Abrir no Wokwi](#) ← substituir pelo link real |
| **Node-RED Dashboard** | `http://localhost:1880/ui` (local após importar o flow) |
| **Repositório geral** | [orbitalert-gs](#) |

---

## 🚀 Como Executar

### 1. Simular no Wokwi

1. Acesse [wokwi.com](https://wokwi.com) → New Project → ESP32
2. Cole o `sketch.ino` no editor de código
3. Cole o `diagram.json` no diagrama
4. Adicione as bibliotecas do `libraries.txt`
5. ▶️ **Start Simulation**
6. Abra o **Serial Monitor** e confirme as publicações MQTT:
   ```
   [MQTT] orbitalert/estacao/1/temperatura → {"id_estacao":1,"sensor":"dht22",...}
   [MQTT] orbitalert/estacao/1/chuva → {"id_estacao":1,"indice_risco":2,...}
   ```

> Para simular chuva intensa: **pressione o botão azul** durante a simulação.  
> O `indice_risco` vai subir conforme a chuva acumula.

---

### 2. Configurar o Node-RED

**Pré-requisitos:**
```bash
# Instalar Node-RED (se não tiver)
npm install -g --unsafe-perm node-red

# Instalar o dashboard
cd ~/.node-red
npm install node-red-dashboard

# Iniciar
node-red
```

**Importar o flow:**

1. Abra `http://localhost:1880`
2. Menu `☰` → **Import**
3. Cole o conteúdo de `flows.json`
4. Clique em **Import**
5. Clique em **Implementar** (botão vermelho)

**Configurar credenciais HiveMQ:**

1. Clique duas vezes no nó **HiveMQ OrbitAlert** (roxo, lado esquerdo)
2. Clique no ícone de edição ao lado do broker
3. Vá na aba **Security**
4. Preencha:
   - Username: `rm563719`
   - Password: `Fiapinhos12@`
5. **Update → Done → Implementar**

**Verificar o login JWT:**

Ao implementar, o nó **Salva JWT** deve ficar verde com o texto `Token OK`.  
Se ficar vermelho, verificar se o usuário `carlos@email.com / senha123` existe no banco.

---

### 3. Acessar o Dashboard

```
http://localhost:1880/ui
```

**Abas do dashboard:**

| Aba | Conteúdo |
|---|---|
| **Estação Monitor** | Header · Último alerta (vermelho) · 4 gauges (temp, umidade, chuva, risco) |
| **Histórico** | 4 gráficos de linha com os últimos 100 pontos |
| **Clima** | OpenWeatherMap de Petrópolis-RJ atualizado a cada 10 min |

---

### 4. Verificar dados no Oracle

**Via Swagger:**
```
GET https://java-advanced-2-7tix.onrender.com/leitura-iot/todos
GET https://java-advanced-2-7tix.onrender.com/alerta/todos
```

**Via SQL (SQL Developer):**
```sql
-- Conexão: oracle.fiap.com.br:1521:ORCL  user: rm563719  pass: 111206

SELECT * FROM TB_LEITURA_IOT ORDER BY DT_LEITURA DESC FETCH FIRST 10 ROWS ONLY;
SELECT * FROM TB_ALERTA      ORDER BY DT_CRIACAO  DESC FETCH FIRST 10 ROWS ONLY;
```

---

## 📁 Estrutura do Repositório

```
orbitalert-iot/
├── sketch.ino        ← Firmware ESP32 completo
├── diagram.json      ← Diagrama Wokwi (ESP32 + DHT22 + botão + LEDs + LCD)
├── libraries.txt     ← DHT, LiquidCrystal I2C, ArduinoJson, PubSubClient
├── flows.json        ← Flow Node-RED com dashboard e integração JWT
└── README.md         ← Esta documentação
```

---

## 🛠️ Tecnologias

| Tecnologia | Versão | Uso |
|---|---|---|
| ESP32 DOIT DevKit | — | Microcontrolador WiFi |
| DHT sensor library | 1.4.6 | Leitura DHT22 |
| LiquidCrystal I2C | 1.1.2 | LCD via I2C |
| ArduinoJson | 7.x | Serialização JSON |
| PubSubClient | 2.8 | Cliente MQTT |
| HiveMQ Cloud | — | Broker MQTT TLS |
| Node-RED | 3.x | Orquestração e dashboard |
| node-red-dashboard | 3.6.x | UI gauges e gráficos |
| Wokwi | — | Simulação de hardware |
| Java Spring Boot | 4.0 | API REST (Render) |
| Oracle Database | 11g+ | Persistência |

---

## 🔗 Outros Repositórios do Projeto

| Disciplina | Repositório |
|---|---|
| API Java | [orbitalert-java](#) |
| .NET | [orbitalert-net](#) |
| Banco de Dados | [orbitalert-database](#) |
| App Mobile | [orbitalert-mobile](#) |
| DevOps | [orbitalert-devops](#) |
| QA | [orbitalert-qa](#) |

---

<div align="center">

**OrbitAlert** · FIAP Global Solution 2026/1  
Feito com dados do espaço para salvar vidas na Terra. 🛰️

</div>
