#include <OneWire.h>
#include <DallasTemperature.h>

#define FAN_PIN 0       // аппаратный PWM 25kHz (OC0A)
#define LED_PIN 1       // LED для визуализации скважности
#define ONE_WIRE_BUS 2  // DS18B20 data

OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

int pwmDuty = 0;    // duty 0-60% (0% → вентилятор full)
int ledDuty = 100;  // LED duty
unsigned long ledPeriod = 1000; // 1 Гц

void setup() {
  pinMode(FAN_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);

  setupFastPWM();
  sensors.begin();

  // старт: вентилятор full speed
  applyFanPWM(0);
}

void loop() {
  float tempC;

  // проверка датчика
  if (sensors.getDeviceCount() > 0) {
    sensors.requestTemperatures();
    tempC = sensors.getTempCByIndex(0);
  } else {
    // нет датчика → PWM=0 → вентилятор full speed
    pwmDuty = 0;
    ledDuty = 100 - pwmDuty;
    applyFanPWM(pwmDuty);
    updateLedPWM();
    delay(100);
    return;
  }

  // расчет PWM по температуре
  if (tempC < 0.0) {
    pwmDuty = 0;
  } else if (tempC <= 30.0) {
    pwmDuty = 60; // вентилятор средний
  } else if (tempC >= 40.0) {
    pwmDuty = 0;  // вентилятор full
  } else {
    pwmDuty = 60 - (tempC - 30.0) * 6.0; // линейно 60→0
  }

  ledDuty = 100 - pwmDuty;

  applyFanPWM(pwmDuty);
  updateLedPWM();

  delay(100);
}

// ===== аппаратный PWM для вентилятора =====
void applyFanPWM(int duty) {
  if (duty < 0) duty = 0;
  if (duty > 60) duty = 60; // ограничиваем до 60%

  // логика: 0% duty → транзистор закрыт → вентилятор 100%
  // OCR0A = map(duty, 0, 60, 255, 102);
  OCR0A = map(duty, 0, 100, 0, 255); 
}

// ===== программный PWM для LED =====
void updateLedPWM() {
  unsigned long now = millis();
  unsigned long phase = now % ledPeriod;
  unsigned long onTime = ledPeriod * ledDuty / 100;

  if (onTime == 0) {
    digitalWrite(LED_PIN, LOW);
    return;
  }
  if (onTime >= ledPeriod) {
    digitalWrite(LED_PIN, HIGH);
    return;
  }
  if (phase < onTime) digitalWrite(LED_PIN, HIGH);
  else digitalWrite(LED_PIN, LOW);
}

// ===== Timer0 Fast PWM 25kHz =====
void setupFastPWM() {
  TCCR0A = _BV(COM0A1) | _BV(WGM01) | _BV(WGM00);
  TCCR0B = _BV(CS00); // prescaler 1
  OCR0A = 0;
}
