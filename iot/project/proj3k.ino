#include <DHT.h>
#include <Servo.h>

// -------- Pin map --------
#define TRIG_PIN    D0      // GPIO16 (ระวัง: บางบอร์ดไม่รองรับ interrupt แต่ใช้เป็น TRIG ได้)
#define ECHO_PIN    D2      // GPIO4
#define BUZZER_PIN  D6      // GPIO12
#define DHTPIN      D1      // GPIO5
#define DHTTYPE     DHT11
#define BUTTON_PIN  D4      // GPIO2 (INPUT_PULLUP) *ขา boot strap – กดค้างตอนรีเซ็ตอาจบูตไม่ขึ้น
#define SERVO_PIN   D7      // GPIO13
// -------------------------

// -------- Objects --------
DHT dht(DHTPIN, DHTTYPE);
Servo myServo;
// -------------------------

// -------- Configs --------
const int   THRESHOLD_CM   = 20;
const int   TEMP_LIMIT_C   = 10;
const int   BUZZ_FREQ_HZ   = 500;
const unsigned long BEEP_PERIOD = 500;  // ms (คาบรวม)
const unsigned long BEEP_ON_MS  = 200;  // ms (เวลาที่ดังในแต่ละคาบ)
// Intervals
const unsigned long DHT_INTERVAL    = 2000;  // DHT11 ควรอ่าน >= 2s
const unsigned long US_INTERVAL     = 100;   // อัลตร้าโซนิกถี่หน่อยได้
// -------------------------

// -------- State --------
volatile float lastTempC   = NAN;
volatile float lastDistance = -1;

unsigned long tLastDHT   = 0;
unsigned long tLastUS    = 0;
unsigned long tBeepTick  = 0;

bool buzzerCondition = false;

int  servoPos = 0;                 // 0° เริ่มต้น
bool buttonPrev = HIGH;            // ใช้กับ INPUT_PULLUP
unsigned long tLastDebounce = 0;
const unsigned long DEBOUNCE_MS = 50;
// -------------------------

long readUltrasonicCM() {
  // ส่งพัลส์ trigger
  digitalWrite(TRIG_PIN, LOW);   delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // รับ echo (timeout ปริยาย ~1s; ถ้าต้องการเร็วขึ้นใช้ pulseIn(ECHO_PIN,HIGH,timeout))
  long duration = pulseIn(ECHO_PIN, HIGH, 30000UL); // timeout 30ms ~ ระยะ ~5m
  if (duration == 0) return -1;                     // ไม่มีสัญญาณ
  return (long)(duration * 0.034 / 2.0);            // cm
}

void setup() {
  Serial.begin(9600);
  dht.begin();

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  myServo.attach(SERVO_PIN);
  myServo.write(servoPos); // ตำแหน่งเริ่มต้น 0°

  Serial.println(F("Temperature (°C)"));
}

void loop() {
  unsigned long now = millis();

  // ====== อ่าน Ultrasonic เป็นระยะ ======
  if (now - tLastUS >= US_INTERVAL) {
    tLastUS = now;
    lastDistance = readUltrasonicCM();
  }

  // ====== อ่าน DHT11 เป็นระยะ และพิมพ์เฉพาะอุณหภูมิ ======
  if (now - tLastDHT >= DHT_INTERVAL) {
    tLastDHT = now;
    float t = dht.readTemperature();
    if (!isnan(t)) {
      lastTempC = t;
      Serial.print(lastTempC);
      Serial.println(F(" °C"));
    } else {
      Serial.println(F("Error: Temp NaN"));
    }
  }

  // ====== เช็กเงื่อนไข Buzzer ======
  bool distOk = (lastDistance > 0 && lastDistance < THRESHOLD_CM);
  bool tempOk = (!isnan(lastTempC) && lastTempC > TEMP_LIMIT_C);
  buzzerCondition = (distOk || tempOk);

  // ====== ทำเสียง "ปี๊บ ๆ ๆ" แบบไม่บล็อก ======
  if (buzzerCondition) {
    unsigned long phase = (now - tBeepTick) % BEEP_PERIOD;
    if (phase < BEEP_ON_MS) {
      tone(BUZZER_PIN, BUZZ_FREQ_HZ);
    } else {
      noTone(BUZZER_PIN);
    }
  } else {
    noTone(BUZZER_PIN);
    // รีเซ็ตฐานเวลาเพื่อให้จังหวะเริ่มใหม่เมื่อเข้าเงื่อนไข
    tBeepTick = now;
  }

  // ====== ปุ่มที่ D4 สั่งหมุนเซอร์โวที่ D7 (toggle 0° ↔ 90°) ======
  int reading = digitalRead(BUTTON_PIN);
  if (reading != buttonPrev) {
    tLastDebounce = now;   // เริ่มจับเวลา debounce เมื่อมีการเปลี่ยนสถานะ
    buttonPrev = reading;
  }

  if ((now - tLastDebounce) > DEBOUNCE_MS) {
    // ตรวจ edge กดจริง: INPUT_PULLUP -> กด = LOW
    if (reading == LOW) {
      // Toggle ตำแหน่ง
      servoPos = (servoPos == 0) ? 180 : 0;
      myServo.write(servoPos);
      // รอจนปล่อยค่อยรับครั้งถัดไป (simple lockout)
      while (digitalRead(BUTTON_PIN) == LOW) {
        // รักษาเสียงปี๊บ ๆ ต่อขณะค้างปุ่ม
        now = millis();
        if (buzzerCondition) {
          unsigned long phase = (now - tBeepTick) % BEEP_PERIOD;
          if (phase < BEEP_ON_MS) tone(BUZZER_PIN, BUZZ_FREQ_HZ);
          else noTone(BUZZER_PIN);
        } else {
          noTone(BUZZER_PIN);
        }
        delay(5);
      }
    }
  }

  // ไม่มี delay ยาว ๆ เพื่อให้ระบบตอบสนองไว
}
