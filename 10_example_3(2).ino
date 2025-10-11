#include <Servo.h>
#include <math.h> // cos() 함수와 M_PI를 사용하기 위해 포함

// 핀 정의
#define PIN_SERVO 10   // 서보 모터 신호 핀
#define PIN_TRIG 12    // 초음파 센서 Trig 핀
#define PIN_ECHO 13    // 초음파 센서 Echo 핀

Servo myServo;
unsigned long MOVING_TIME = 2000; // 부드러운 움직임에 필요한 시간 (2초)
unsigned long moveStartTime;

// 차단기 각도 및 감지 거리 정의
const int BARRIER_HORIZONTAL_ANGLE = 30;  // 차단기 닫힘 (수평)
const int BARRIER_VERTICAL_ANGLE = 180;   // 차단기 열림 (수직)
const int TRIGGER_DISTANCE = 30;          // 차량 감지 기준 거리 (cm)

bool isBarrierOpen = false; // 현재 차단기 열림 상태

// -----------------------------------------------------------
// 2. 새로운 평활 (Easing) 함수 및 거리 측정
// -----------------------------------------------------------

// 초음파 센서 거리 측정 함수 (생략 없음)
int readDistance() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  
  long duration = pulseIn(PIN_ECHO, HIGH);
  int distance = duration * 0.034 / 2;
  return distance;
}

// 📌 도전과제 (2) - 코사인 Easing InOut 함수
// 't'는 선형 진행도 (0.0 ~ 1.0)
float cosineEasing(float t) {
  // Sinusoidal Easing: (1 - cos(π * t)) / 2
  // 이 함수는 부드러운 S자 곡선으로, Sigmoid와 유사하게 높은 부드러움을 제공합니다.
  return (1.0 - cos(t * M_PI)) / 2.0; 
}


// -----------------------------------------------------------
// 3. Setup 및 Loop
// -----------------------------------------------------------

void setup() {
  Serial.begin(9600); 
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);

  myServo.attach(PIN_SERVO); 
  myServo.write(BARRIER_HORIZONTAL_ANGLE); // 초기 상태: 차단기 닫힘 (수평)
  isBarrierOpen = false; 
  moveStartTime = millis();
  
  Serial.println("Parking Barrier System Ready (Using Cosine Easing).");
  delay(1000);
}

void loop() {
  // 1. 거리 측정 및 상태 결정
  int dist = readDistance();
  bool shouldBeOpen = (dist > 0 && dist <= TRIGGER_DISTANCE); 

  // 2. 상태 변경 감지 및 움직임 시작 시간 기록
  if (shouldBeOpen != isBarrierOpen) {
    moveStartTime = millis(); 
    isBarrierOpen = shouldBeOpen; // 목표 상태 설정
  }

  // 3. 움직임 진행
  unsigned long progressTime = millis() - moveStartTime;

  if (progressTime <= MOVING_TIME) {
    float t = (float)progressTime / MOVING_TIME;
    
    int start, end;
    if (isBarrierOpen) {
      // 열기: 닫힘(30도) -> 열림(180도)
      start = BARRIER_HORIZONTAL_ANGLE;
      end = BARRIER_VERTICAL_ANGLE;
    } else {
      // 닫기: 열림(180도) -> 닫힘(30도)
      start = BARRIER_VERTICAL_ANGLE;
      end = BARRIER_HORIZONTAL_ANGLE;
      t = 1.0 - t; // 닫을 때 부드러운 움직임을 위해 진행도 역전
    }

    // 4. Cosine Easing 함수 적용
    float smoothProgress = cosineEasing(t); // ⬅️ Cosine Easing 사용

    // 5. 현재 각도 계산
    int angleRange = end - start;
    long currentAngle = start + (long)(angleRange * smoothProgress);

    // 6. 서보 제어
    myServo.write(currentAngle);
  } else {
    // 움직임 완료 후 최종 목표 각도로 설정하여 안정화
    myServo.write(isBarrierOpen ? BARRIER_VERTICAL_ANGLE : BARRIER_HORIZONTAL_ANGLE);
  }

  delay(20); 
}
