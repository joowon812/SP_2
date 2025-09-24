// Arduino pin assignment
#define PIN_LED  9
#define PIN_TRIG 12   // sonar sensor TRIGGER
#define PIN_ECHO 13   // sonar sensor ECHO

// configurable parameters
#define SND_VEL 346.0        // m/s @ 24℃
#define INTERVAL 25          // sampling interval (ms)
#define PULSE_DURATION 10    // us
#define _DIST_MIN 100.0      // mm
#define _DIST_MAX 300.0      // mm
#define _DIST_PEAK 200.0     // mm (최대 밝기 지점)

#define TIMEOUT ((INTERVAL / 2) * 1000.0)  // us
#define SCALE   (0.001 * 0.5 * SND_VEL)    // us -> mm 계수

unsigned long last_sampling_time = 0;      // ms

void setup() {
  pinMode(PIN_LED,  OUTPUT);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  digitalWrite(PIN_TRIG, LOW);

  Serial.begin(57600);
  last_sampling_time = millis();
}

void loop() {
  // 주기 샘플링 (25ms)
  unsigned long now = millis();
  if (now - last_sampling_time < INTERVAL) return;
  last_sampling_time = now;

  // 거리 측정 (mm)
  float distance = USS_measure(PIN_TRIG, PIN_ECHO);

  // ----- LED 밝기 계산 (active-low PWM) -----
  // 100~200mm: 선형 증가, 200~300mm: 선형 감소, 그 외: 꺼짐
  int pwm = 255; // 기본값: 꺼짐
  if (distance >= _DIST_MIN && distance <= _DIST_MAX && distance != 0.0) {
    float level; // 0.0(꺼짐) ~ 1.0(최대 밝기)
    if (distance <= _DIST_PEAK) {
      // 100 → 0.0, 200 → 1.0
      level = (distance - _DIST_MIN) / (_DIST_PEAK - _DIST_MIN);
    } else {
      // 200 → 1.0, 300 → 0.0
      level = (_DIST_MAX - distance) / (_DIST_MAX - _DIST_PEAK);
    }
    if (level < 0) level = 0;
    if (level > 1) level = 1;
    // active-low: level 1.0 → pwm 0 (가장 밝음), level 0.0 → pwm 255 (꺼짐)
    pwm = (int)(255.0f * (1.0f - level) + 0.5f);
  }
  analogWrite(PIN_LED, pwm);

  // 시리얼 플로터용 출력 (distance만 그래프로 보고 싶으면 한 줄만 남겨도 됨)
  Serial.print("Min:");        Serial.print(_DIST_MIN);
  Serial.print(",distance:");  Serial.print(distance);
  Serial.print(",Max:");       Serial.print(_DIST_MAX);
  Serial.print(",pwm:");       Serial.println(pwm);
}

// 초음파 거리 측정 (mm)
float USS_measure(int TRIG, int ECHO) {
  // 권장 트리거 시퀀스: LOW 2us → HIGH 10us → LOW
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(PULSE_DURATION);
  digitalWrite(TRIG, LOW);

  unsigned long dur = pulseIn(ECHO, HIGH, (unsigned long)TIMEOUT); // us
  return dur * SCALE; // mm
}
