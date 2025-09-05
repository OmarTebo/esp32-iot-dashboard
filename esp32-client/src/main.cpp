#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <DHT.h>

// ===== CONFIG =====
const char* ssid        = "WE_DBB29E";
const char* password    = "Shdom#171194";
const char* serverURL   = "http://192.168.100.115/api/v1/ingest/dht";

#define DHTPIN 25
#define DHTTYPE DHT11
// ==================

DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(115200);
  Serial.println("Booting...");

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected to WiFi");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  dht.begin();
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    float humidity    = dht.readHumidity();
    float temperature = dht.readTemperature(); // °C

    if (isnan(humidity) || isnan(temperature)) {
      Serial.println("Failed to read from DHT sensor!");
    } else {
        Serial.printf("Temp: %.2f °C  Humidity: %.2f %%\n", temperature, humidity);

        HTTPClient http;
        http.begin(serverURL);
        http.addHeader("Content-Type", "application/json");

        String payload = String("{\"temperature\":") + String(temperature, 2) +
                        String(",\"humidity\":") + String(humidity, 2) + "}";

        int httpResponseCode = http.POST(payload);

        Serial.print("POST /api/v1/ingest/dht -> ");
        if (httpResponseCode > 0) {
            Serial.println(httpResponseCode);
        } else {
            Serial.println(http.errorToString(httpResponseCode));
        }


      http.end();
    }
  } else {
    Serial.println("WiFi disconnected, attempting reconnect...");
    WiFi.reconnect();
  }

  delay(5000); // 5 seconds between posts
}
