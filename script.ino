#include <WiFi.h>
#include "DHT.h"

// Configurações de Rede Atualizadas
const char* ssid = "SENAC-Mesh";
const char* password = "09080706";

// Configurações do Sensor de Temperatura
#define DHTPIN 4
#define DHTTYPE DHT11 // Ou DHT22
DHT dht(DHTPIN, DHTTYPE);

// Configurações do Sensor de Luminosidade
#define LDR_PIN 34

// Intervalo de Leitura (em milissegundos)
const long interval = 5000; // Leitura a cada 5 segundos
unsigned long previousMillis = 0;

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
}

void loop() {
  unsigned long currentMillis = millis();

  // Verifica se o intervalo de tempo para a próxima leitura passou
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;

    // 1. Leitura do Sensor de Temperatura e Umidade
    float h = dht.readHumidity();
    float t = dht.readTemperature();

    // Verifica se a leitura foi bem-sucedida
    if (isnan(h) || isnan(t)) {
      Serial.println("Falha ao ler o sensor DHT!");
    } else {
      Serial.print("Temperatura: ");
      Serial.print(t);
      Serial.print(" °C | Umidade: ");
      Serial.print(h);
      Serial.println(" %");

      // CHAMADA PARA FUNÇÃO DE ENVIO DE DADOS PARA A NUVEM
    }

    // 2. Leitura do Sensor de Luminosidade (LDR)
    int lightValue = analogRead(LDR_PIN); // Valor bruto de 0 a 4095

    Serial.print("Luminosidade (Bruto): ");
    Serial.println(lightValue);
    
    // CHAMADA PARA FUNÇÃO DE ENVIO DE DADOS PARA A NUVEM
  }
}