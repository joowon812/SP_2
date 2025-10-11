#include <Servo.h>
#include <math.h> // exp() 함수를 사용하기 위해 포함

// 핀 정의
#define PIN_SERVO 10   // 서보 모터 신호 핀
#define PIN_TRIG 12    // 초음파 센서 Trig 핀
#define PIN_ECHO 13    // 초음파 센서 Echo 핀

Servo myServo;
unsigned long MOVING_TIME = 2000; // 부드러운 움직임에 필요한 시간 (2초)
unsigned long moveStartTime;

// 차단기 각도 및 감지 거리 정의
// 평소 상태: 수평(닫힘) 30도, 동작 상태: 수직(열림) 180도
const int BARRIER_HORIZONTAL_ANGLE = 30;  // 차단기 닫힘 (수평)
const int BARRIER_VERTICAL_ANGLE = 180;   // 차단기 열림 (수직)
const int TRIGGER_DISTANCE = 30;          // 차량 감지 기준 거리 (cm)

bool isBarrierOpen = false; // 현재 차단기 열림 상태

// -----------------------------------------------------------
// 2. 평활 (Easing) 함수들 및 거리 측정
// -----------------------------------------------------------

// 초음파 센서 거리 측정 함수
int readDistance() {
  // 펄스 발생
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  
  // 펄스 폭 측정
  long duration = pulseIn(PIN_ECHO, HIGH);
  
  // 거리 계산 (cm)
  int distance = duration * 0.034 / 2;
  return distance;
}

// Sigmoid 함수 기반 평활 진행도 계산 (0.0 ~ 1.0)
float sigmoidEasing(float t) {
  float x = t * 24.0 - 12.0; // t=[0,1] -> x=[-12, 12]
  float sigmoid_value = 1.0 / (1.0 + exp(-x));
  
  // 결과값 정규화
  const float min_val = 1.0 / (1.0 + exp(12.0)); 
  const float max_val = 1.0 / (1.0 + exp(-12.0)); 
  const float range = max_val - min_val;
  
  return (sigmoid_value - min_val) / range;
}


// -----------------------------------------------------------
// 3. Setup 및 Loop
// -----------------------------------------------------------

void setup() {
  Serial.begin(9600); 

  // 초음파 센서 핀 초기화
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);

  myServo.attach(PIN_SERVO); 
  myServo.write(BARRIER_HORIZONTAL_ANGLE); // 평소 상태: 차단기 닫힘 (수평)
  isBarrierOpen = false; 
  moveStartTime = millis();
  
  Serial.println("Parking Barrier System Ready (Initial State: Closed).");
  delay(1000);
}

void loop() {
  // 1. 거리 측정 및 상태 결정
  int dist = readDistance();
  // 차량이 감지 거리 이내에 있으면 (dist <= TRIGGER_DISTANCE) 차단기를 열어야 함
  // 차량이 멀리 있으면 (dist > TRIGGER_DISTANCE) 차단기를 닫아야 함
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
      // 열기: 수평(30도) -> 수직(180도)
      start = BARRIER_HORIZONTAL_ANGLE;
      end = BARRIER_VERTICAL_ANGLE;
    } else {
      // 닫기: 수직(180도) -> 수평(30도)
      start = BARRIER_VERTICAL_ANGLE;
      end = BARRIER_HORIZONTAL_ANGLE;
      t = 1.0 - t; // 닫을 때 부드러운 움직임을 위해 진행도 역전
    }

    // 4. Sigmoid Easing 함수 적용
    float smoothProgress = sigmoidEasing(t); 

    // 5. 현재 각도 계산
    int angleRange = end - start;
    long currentAngle = start + (long)(angleRange * smoothProgress);

    // 6. 서보 제어
    myServo.write(currentAngle);
  } else {
    // 움직임이 완료된 후, 목표 상태(닫힘 또는 열림)를 유지합니다.
    myServo.write(isBarrierOpen ? BARRIER_VERTICAL_ANGLE : BARRIER_HORIZONTAL_ANGLE);
  }

  // Serial.print("Distance: "); Serial.print(dist); Serial.print("cm. State: "); Serial.println(isBarrierOpen ? "OPEN" : "CLOSED");
  delay(20); 
}
