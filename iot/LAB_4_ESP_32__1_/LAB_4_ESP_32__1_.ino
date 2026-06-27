#include "DHT.h"
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>

// ===== WiFi Config =====
#define WIFI_STA_NAME "vivo Y22s"
#define WIFI_STA_PASS "0931765634bank"

// ===== Pin mapping (ESP8266 D1 Mini) =====
#define RainPin D1     
#define DHTPin  D2      
#define LDRPin  A0     

// ===== DHT =====
#define DHTTYPE DHT11
DHT dht(DHTPin, DHTTYPE);

// ===== Server URL =====
String SERVER_URL = "http://10.209.82.208:8080/insert.php";

void setup() {
  Serial.begin(115200);
  dht.begin();

  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(WIFI_STA_NAME);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_STA_NAME, WIFI_STA_PASS);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi connected");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

void loop() {
  // ===== Rain sensor =====
  int Rain_val = digitalRead(RainPin);
  String rainfall = (Rain_val == 0) ? "raining" : "no_rain";
  Serial.printf("Rain_Status : %s\n", rainfall.c_str());

  // ===== LDR sensor =====
int LDR_val = analogRead(A0);   
String ldr = (LDR_val > 300) ? "day" : "dark";
Serial.printf("LDR_Status : %s (value: %d)\n", ldr.c_str(), LDR_val);


  // ===== DHT11 =====
  float humi = dht.readHumidity();
  float temp = dht.readTemperature();
  float feel = dht.computeHeatIndex(temp, humi, false);

  if (isnan(temp) || isnan(humi)) {
    Serial.println("Failed to read from DHT");
  } else {
    Serial.printf("Temperature: %.2f °C  Humidity: %.2f %%  Feel like: %.2f °C\n",
                  temp, humi, feel);
  }

  // ===== HTTP Request =====
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClient client;
    HTTPClient http;

    String url = SERVER_URL + "?rainfall=" + rainfall
                 + "&ldr=" + ldr
                 + "&temp=" + String(temp, 2)
                 + "&humi=" + String(humi, 2)
                 + "&feel=" + String(feel, 2);

    Serial.println("Request URL:");
    Serial.println(url);

    http.begin(client, url); 
    int httpResponseCode = http.GET();

    if (httpResponseCode > 0) {
      String response = http.getString();
      Serial.printf("HTTP %d: %s\n", httpResponseCode, response.c_str());
    } else {
      Serial.printf("Error code: %d\n", httpResponseCode);
    }
    http.end();
  } else {
    Serial.println("WiFi not connected");
  }

  delay(2000);
}
