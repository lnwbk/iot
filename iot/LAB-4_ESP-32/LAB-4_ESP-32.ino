#include "DHT.h"
#include <WiFi.h>
#include <HTTPClient.h>

#define WIFI_STA_NAME "Xiaomi 13"
#define WIFI_STA_PASS "22222222"
#define SERVER_URL "http://10.160.223.208/insert.php"
#define DHTPIN 26
#define DHTTYPE DHT11

int RainPin = 13;
int DHTPin = 26;
int LDRPin = 14;
int LDR_val = 0;
int Rain_val = 0;
int val = 0;

DHT dht(DHTPIN, DHTTYPE);
HTTPClient http;

void setup() {
  Serial.begin(115200);
  dht.begin();

  Serial.println();
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(WIFI_STA_NAME);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_STA_NAME, WIFI_STA_PASS);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi connected");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());
}

void loop() {
  // Rain
  Rain_val = digitalRead(RainPin);
  String rainfall = (Rain_val == 0) ? "raining" : "no_rain";
  Serial.printf("Rain_Status : %s \n",rainfall.c_str());

  // LDR
  LDR_val = digitalRead(LDRPin);
  String ldr = (LDR_val == 0) ? "day" : "dark";
  Serial.printf("LDR_Status : %s \n",ldr.c_str());

  //DHT11
  float humi = dht.readHumidity();
  float temp = dht.readTemperature();
  float feel = dht.computeHeatIndex(temp, humi, false);

  if (isnan(temp) || isnan(humi)) {
    Serial.println("Failed to read from DHT");
  } else {
    Serial.printf("Temperature: %.2f °C\tHumidity: %.2f %%\tFeel like: %.2f °C\n",temp, humi,feel);
  }

  String url = 'SERVER_URL' + "?rainfall=" + rainfall + "&ldr=" + ldr + "&temp=" + String(temp, 2) + "&humi=" + String(humi, 2) + "&feel=" + String(feel, 2);
  Serial.println(url);
  http.begin(url);
  int httpResponseCode = http.GET();

  if (httpResponseCode > 0) {
    String response = http.getString();
    Serial.printf("HTTP %d: %s\n", httpResponseCode, response.c_str());
  } else {
    Serial.printf("Error code: %d\n", httpResponseCode);
  }
  http.end();
  delay(10000);
}
