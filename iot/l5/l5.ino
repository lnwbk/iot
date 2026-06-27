#define BLYNK_PRINT Serial
#define BLYNK_TEMPLATE_ID "TMPL6A-yNKkFP"
#define BLYNK_TEMPLATE_NAME "lab5"
#define BLYNK_AUTH_TOKEN "dlZoVI8LG6KAmhL59IwXOJkiy4ZhRVkA"

#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <DHT.h>

char ssid[] = "@CMRU-SCI";
char pass[] = "";

#define RainPin D1     
#define DHTPin  D2   
#define relay   D5   
#define LDRPin  A0   
#define DHTTYPE DHT11

DHT dht(DHTPin,DHTTYPE);

void setup()
{
  Serial.begin(9600);
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  
  dht.begin();
  pinMode(RainPin, INPUT);
  pinMode(relay, OUTPUT);
  digitalWrite(relay, LOW);  // ปิดไฟตอนเริ่ม
}

// ฟังก์ชันคำนวณ Feels Like (Heat Index)
float calculateFeelsLike(float tempC, float hum) {
  float T = tempC;
  float R = hum;
  float feels = -8.784695 + 1.61139411*T + 2.338549*R - 0.14611605*T*R 
                - 0.012308094*pow(T,2) - 0.016424828*pow(R,2) 
                + 0.002211732*pow(T,2)*R + 0.00072546*T*pow(R,2) 
                - 0.000003582*pow(T,2)*pow(R,2);
  return feels;
}

// ฟังก์ชันตรวจสอบช่วงเวลาแสงจาก LDR
String getLightStatus(int LDR_val){
  if(LDR_val > 600) return "Night";
  else if(LDR_val < 600) return "day";
  else return "non";
}

void loop()
{
  Blynk.run();

  // อ่านค่า DHT11
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  float feels_like = calculateFeelsLike(t,h);
  

  Serial.print("Temp: "); Serial.print(t); 
  Serial.print(" C, Humidity: "); Serial.print(h);
  Serial.print("%, Feels Like: "); Serial.println(feels_like);

  // ส่งค่าไป Blynk
  Blynk.virtualWrite(V1,t);          // Temp
  Blynk.virtualWrite(V2,h);          // Humidity
  Blynk.virtualWrite(V3,feels_like); // Feels Like

  // อ่านค่า Rain Sensor
  int Rain_val = digitalRead(RainPin);
  String rainfall = (Rain_val == 0) ? "Raining" : "No Rain";
  Serial.println("Rain Status: " + rainfall);

  // ส่งค่า Rain Sensor ไป Blynk V4
  Blynk.virtualWrite(V4, rainfall);
  
  // อ่านค่า LDR
  int LDR_val = analogRead(LDRPin);
  String ldrStatus = getLightStatus(LDR_val);
  Serial.printf("LDR_Status : %s (value: %d)\n", ldrStatus.c_str(), LDR_val);

  // ควบคุมรีเลย์ เปิดไฟกลางคืน
  if(ldrStatus == "Night"){
    digitalWrite(relay,HIGH);
    Serial.println("Relay ON - Night time");
  } else {
    digitalWrite(relay,LOW);
    Serial.println("Relay OFF - Day/Evening");
  }
 Blynk.virtualWrite(V5, LDR_val);

  delay(2000);
}
