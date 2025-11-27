#include <WiFi.h>
#include <WiFiClient.h>
#include <ThingSpeak.h>
#include "DHT.h"

// Credenciais de Rede
const char* ssid = "SENAC-Mesh";
const char* password = "09080706";

// Configurações ThingSpeak
unsigned long myChannelNumber = 3071812;
const char* myWriteAPIKey = "DU7P3RJKEKMI7OLX";
WiFiClient client;

// Configurações do Sensor de Temperatura
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// Configurações do Sensor de Luminosidade
#define LDR_PIN 34

// Limites e Intervalos
const long READ_INTERVAL_MS = 5000; // 5 segundos para checagem de limites
const long LOG_INTERVAL_MS = 10UL * 60UL * 1000UL;

// Limites de Temperatura (Ajuste conforme o padrão da escola)
const float TEMP_MIN_LIMIT = 18.0;
const float TEMP_MAX_LIMIT = 26.0;

// Variáveis de Controle
unsigned long lastReadMillis = 0;
unsigned long lastLoggedMillis = 0;
bool isBelowMinLogged = false; 
bool isAboveMaxLogged = false; 

// FUNÇÕES DE ENVIO DE DADOS

/**
 * @brief Envia as leituras de Temp, Umidade e Luz para o ThingSpeak.
 * @param t
 * @param h
 * @param light Luminosidade (valor bruto 0-4095)
 * @param alerta Código de Alerta (1=Máximo, -1=Mínimo, 0=Normal)
 */
void sendDataToCloud(float t, float h, int light, int alerta) {
  ThingSpeak.setField(1, t);       // Field 1: Temperatura
  ThingSpeak.setField(2, h);       // Field 2: Umidade
  ThingSpeak.setField(3, light);   // Field 3: Luminosidade
  ThingSpeak.setField(4, alerta);  // Field 4: Alerta

  int x = ThingSpeak.writeFields(myChannelNumber, myWriteAPIKey);

  if (x == 200) {
    Serial.println("Registro enviado com sucesso para o ThingSpeak.");
  } else {
    Serial.print("Falha no envio. Código de erro HTTP: ");
    Serial.println(x);
  }
}

// SETUP

void setup() {
  Serial.begin(115200);
  dht.begin();
  
  // Conexão Wi-Fi
  Serial.print("Conectando-se a ");
  Serial.println(ssid);
  WiFi.mode(WIFI_STA); 
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }

  Serial.println("\nWiFi conectado!");
  Serial.print("Endereço IP: ");
  Serial.println(WiFi.localIP());

  ThingSpeak.begin(client);
}

// LOOP

void loop() {
  unsigned long currentMillis = millis();
  float t, h;
  int lightValue;

  // MECANISMO 1: LEITURA E CHECAGEM DE LIMITES (A cada 5 segundos)
  if (currentMillis - lastReadMillis >= READ_INTERVAL_MS) {
    lastReadMillis = currentMillis;

    // 1. Leitura dos Sensores
    h = dht.readHumidity();
    t = dht.readTemperature(); 
    lightValue = analogRead(LDR_PIN);

    // Se a leitura falhar, sai da checagem
    if (isnan(t) || isnan(h)) {
      Serial.println("Falha na leitura do sensor DHT!");
      return; 
    }

    Serial.print("Leitura (5s): T="); Serial.print(t);
    Serial.print("°C | L="); Serial.println(lightValue);

    // 2. Lógica de Registro por LIMITE (EVENTO/ALERTA)
    
    // Atingiu/Ultrapassou o MÁXIMO
    if (t >= TEMP_MAX_LIMIT && !isAboveMaxLogged) {
      Serial.println(">>> ALERTA: MÁXIMO ATINGIDO! REGISTRANDO EVENTO. <<<");
      sendDataToCloud(t, h, lightValue, 1); // 1 = Código para Alerta Máximo
      isAboveMaxLogged = true; 
      isBelowMinLogged = false;
    } 
    // Voltou de um estado de MÁXIMO
    else if (t < TEMP_MAX_LIMIT) {
      isAboveMaxLogged = false; 
    }

    // Atingiu/Ultrapassou o MÍNIMO
    if (t <= TEMP_MIN_LIMIT && !isBelowMinLogged) {
      Serial.println(">>> ALERTA: MÍNIMO ATINGIDO! REGISTRANDO EVENTO. <<<");
      sendDataToCloud(t, h, lightValue, -1); // -1 = Código para Alerta Mínimo
      isBelowMinLogged = true;
      isAboveMaxLogged = false;
    } 
    // Voltou de um estado de MÍNIMO
    else if (t > TEMP_MIN_LIMIT) {
      isBelowMinLogged = false;
    }
  }

  // MECANISMO 2: REGISTRO PERIÓDICO (A cada 10 minutos)
  if (currentMillis - lastLoggedMillis >= LOG_INTERVAL_MS) {
    lastLoggedMillis = currentMillis;

    // Leitura Duplicada (Necessária para garantir dados no momento exato)
    h = dht.readHumidity();
    t = dht.readTemperature(); 
    lightValue = analogRead(LDR_PIN);

    if (isnan(t) || isnan(h)) {
      Serial.println("Falha na leitura periódica!");
      return;
    }

    Serial.println("--- REGISTRO PERIÓDICO DE 10 MINUTOS ---");
    // Alerta é 0 (Normal) quando é um registro periódico
    sendDataToCloud(t, h, lightValue, 0); 
  }
}