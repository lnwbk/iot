#include <Wire.h>
#include <LiquidCrystal_PCF8574.h>
#include <DHT.h>
#include <Servo.h>

// ===== LCD I2C =====
LiquidCrystal_PCF8574 lcd(0x27); // ใช้ PCF8574

// ===== Pin map =====
#define SDA_PIN     D2
#define SCL_PIN     D1
#define DHTPIN      D5
#define DHTTYPE     DHT11
#define BUZZER_PIN  D6
#define BUTTON_PIN  D4
#define SERVO_PIN   D7

// Ultrasonic (HC-SR04)
#define ULTRASONIC_TRIG  D0
#define ULTRASONIC_ECHO  D8

DHT dht(DHTPIN, DHTTYPE);
Servo myServo;

// ===== Config =====
const char* DRUG_NAME = "sugar";
const int TEMP_LIMIT_C = 22;
const int DIST_THRESHOLD_CM = 20;
const int BUZZ_FREQ_HZ = 500;
const unsigned long BEEP_PERIOD = 500;
const unsigned long BEEP_ON_MS = 200;
const unsigned long DHT_INTERVAL = 2000;
const unsigned long US_INTERVAL = 200;

float lastTempC = NAN;
unsigned long tLastDHT = 0;
unsigned long tLastUS = 0;
unsigned long tBeepTick = 0;
int servoPos = 0;
int buttonPrev = HIGH;
unsigned long tDebounce = 0;
const unsigned long DEBOUNCE_MS = 50;

// ===== Helpers =====
void beepPattern(bool enable, unsigned long now) {
  if (enable) {
    unsigned long phase = (now - tBeepTick) % BEEP_PERIOD;
    if (phase < BEEP_ON_MS) tone(BUZZER_PIN, BUZZ_FREQ_HZ);
    else noTone(BUZZER_PIN);
  } else {
    noTone(BUZZER_PIN);
    tBeepTick = now;
  }
}

void showTempOnLCD(float t) {
  lcd.setCursor(0, 0);
  lcd.print("Temp:          ");
  lcd.setCursor(6, 0);
  if (isnan(t)) lcd.print("NaN   ");
  else {
    lcd.print(t, 1);
    lcd.print((char)223);
    lcd.print("C ");
  }
}

void showDrugOnLCD(const char* name) {
  lcd.setCursor(0, 1);
  lcd.print("Drug:          ");
  lcd.setCursor(6, 1);
  lcd.print(name);
}

long readUltrasonicCM() {
  digitalWrite(ULTRASONIC_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(ULTRASONIC_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(ULTRASONIC_TRIG, LOW);

  unsigned long duration = pulseIn(ULTRASONIC_ECHO, HIGH, 30000UL);
  if (duration == 0) return -1;
  long cm = duration / 29UL / 2UL;
  return cm;
}

void setup() {
  Serial.begin(9600);

  // เริ่ม I2C และ LCD
  Wire.begin(SDA_PIN, SCL_PIN);
  lcd.begin(16,2);    // เริ่ม LCD ขนาด 16x2

  dht.begin();
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(ULTRASONIC_TRIG, OUTPUT);
  pinMode(ULTRASONIC_ECHO, INPUT);

  myServo.attach(SERVO_PIN);
  myServo.write(servoPos);

  Serial.println(F("Temperature (°C)"));
  showDrugOnLCD(DRUG_NAME);  // แสดงชื่อยาเริ่มต้นทันที
}

void loop() {
  unsigned long now = millis();

  // ----- อ่าน DHT11 ทุก ~2s -----
  if (now - tLastDHT >= DHT_INTERVAL) {
    tLastDHT = now;
    float t = dht.readTemperature();
    lastTempC = t;
    if (isnan(t)) Serial.println(F("NaN"));
    else { Serial.print(t,1); Serial.println(); }
    showTempOnLCD(lastTempC);
  }

  // ----- อ่าน Ultrasonic ทุก ~200ms -----
  static long lastDistance = -1;
  if (now - tLastUS >= US_INTERVAL) {
    tLastUS = now;
    long dist = readUltrasonicCM();
    lastDistance = dist;
  }

  // ----- เงื่อนไข Buzzer -----
  bool tempCond = (!isnan(lastTempC) && lastTempC > TEMP_LIMIT_C);
  bool distCond = (lastDistance >=0 && lastDistance <= DIST_THRESHOLD_CM);
  beepPattern(tempCond || distCond, now);

  // ----- ปุ่ม D4 toggle Servo D7 -----
  int reading = digitalRead(BUTTON_PIN);
  if (reading != buttonPrev) { tDebounce = now; buttonPrev = reading; }
  if ((now - tDebounce) > DEBOUNCE_MS && reading == LOW) {
    servoPos = (servoPos == 0) ? 150 : 0;
    myServo.write(servoPos);
    while(digitalRead(BUTTON_PIN) == LOW) {
      now = millis();
      beepPattern(tempCond || distCond, now);
      delay(5);
    }
  }

  delay(10);
}
