#include <Servo.h>

#define PIN_IR 0     // 적외선 센서 Vo 핀 (A0)
#define PIN_LED 9    // LED 핀 (Pin 9)
#define PIN_SERVO 10 // 서보 모터 핀

#define _DIST_MIN 100.0  // 최소 거리: 10cm 
#define _DIST_MAX 250.0  // 최대 거리: 25cm 
#define LOOP_INTERVAL 20 // 루프 주기: 20 msec 이상 유지 
#define EMA_ALPHA 0.3    // EMA 필터 계수 

// 서보 PWM 값 
#define _DUTY_MIN 500  // 0도에 해당하는 PWM 값
#define _DUTY_MAX 2500 // 180도에 해당하는 PWM 값

// 전역 변수
Servo myservo;
unsigned long last_loop_time;

// 필터링 변수
float dist_prev = _DIST_MIN;  
float dist_ema = _DIST_MIN;   


void setup()
{
  pinMode(PIN_LED, OUTPUT);
  
  myservo.attach(PIN_SERVO);  
  myservo.writeMicroseconds((_DUTY_MIN + _DUTY_MAX) / 2); 
  
  Serial.begin(1000000); 
  
  float a_init = (float)analogRead(PIN_IR);
  float dist_init = ((6762.0 / (a_init - 9.0)) - 4.0) * 10.0 - 60.0;
  if (dist_init >= _DIST_MIN && dist_init <= _DIST_MAX) {
      dist_ema = dist_init;
  } else {
      dist_ema = _DIST_MIN;
  }
}

void loop()
{
  unsigned long time_curr = millis();
  int duty;
  float a_value, dist_raw; 

  if (time_curr < (last_loop_time + LOOP_INTERVAL))
    return;
  last_loop_time += LOOP_INTERVAL;

  a_value = (float)analogRead(PIN_IR); 


  if (a_value > 9.0) { 
    dist_raw = ((6762.0 / (a_value - 9.0)) - 4.0) * 10.0 - 60.0;
  } else {
    dist_raw = _DIST_MAX + 100.0; 
  }

  //LED 제어 (10cm ~ 25cm) 
  if (dist_raw >= _DIST_MIN && dist_raw <= _DIST_MAX) { 
    digitalWrite(PIN_LED, HIGH); 
    dist_prev = dist_raw;       
  } else {
    digitalWrite(PIN_LED, LOW);  
    dist_prev = dist_ema;        
  }


  dist_ema = EMA_ALPHA * dist_prev + (1.0 - EMA_ALPHA) * dist_ema;

  float dist_range = _DIST_MAX - _DIST_MIN; // 150.0 (mm)
  float duty_range = _DUTY_MAX - _DUTY_MIN; // 2000 (us)
  

  float dist_clamped = dist_ema;
  if (dist_clamped < _DIST_MIN) dist_clamped = _DIST_MIN;
  if (dist_clamped > _DIST_MAX) dist_clamped = _DIST_MAX;

  duty = _DUTY_MIN + (int)(duty_range * (dist_clamped - _DIST_MIN) / dist_range);
  
  myservo.writeMicroseconds(duty);

  //시리얼 플로터 출력
  Serial.print("DUTY_MIN:"); Serial.print(_DUTY_MIN);
  Serial.print(",DIST_MIN:"); Serial.print(_DIST_MIN); 
  Serial.print(",IR:"); Serial.print(a_value);
  Serial.print(",dist_raw:"); Serial.print(dist_raw);
  Serial.print(",ema:"); Serial.print(dist_ema);
  Serial.print(",servo:"); Serial.print(duty);
  Serial.print(",DIST_MAX:"); Serial.print(_DIST_MAX);
  Serial.print(",DUTY_MAX:"); Serial.print(_DUTY_MAX);
  Serial.println(""); 
}
