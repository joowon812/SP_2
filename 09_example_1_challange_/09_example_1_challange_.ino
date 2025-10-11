// Arduino pin assignment
#define PIN_LED      9
#define PIN_TRIG     12
#define PIN_ECHO     13

// configurable parameters
#define SND_VEL 346.0      // sound velocity at 24 celsius degree (unit: m/sec)
#define INTERVAL 25        // sampling interval (unit: msec)
#define PULSE_DURATION 10  // ultra-sound Pulse Duration (unit: usec)
#define _DIST_MIN 100      // minimum distance to be measured (unit: mm)
#define _DIST_MAX 300      // maximum distance to be measured (unit: mm)

#define TIMEOUT ((INTERVAL / 2) * 1000.0) // maximum echo waiting time (unit: usec)
#define SCALE (0.001 * 0.5 * SND_VEL)     // coefficent to convert duration to distance

//수정: 중위수 필터 상수 정의 (N=3, 10, 30으로 변경)
#define MEDIAN_N 10 

#define _EMA_ALPHA 0.5    // EMA weight of new sample (range: 0 to 1)
                          // Setting EMA to 1 effectively disables EMA filter.

// global variables
unsigned long last_sampling_time;   // unit: msec
// float dist_prev = _DIST_MAX;     // 수정: 범위 필터링 제거로 불필요. 주석 처리
float dist_ema;                 // EMA distance

// 수정: 중위수 필터를 위한 샘플 배열 및 인덱스 추가
float dist_samples[MEDIAN_N];
int sample_index = 0;


// get a distance reading from USS. return value is in millimeter.
float USS_measure(int TRIG, int ECHO)
{
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(PULSE_DURATION);
  digitalWrite(TRIG, LOW);
    
  // pulseIn() timeout 시 0.0을 반환하여 raw 측정 오류를 포함함
  return pulseIn(ECHO, HIGH, TIMEOUT) * SCALE; // unit: mm
}


// 수정: 중위수 계산 함수 추가
float calculate_median(float samples[], int n) {
    float temp_samples[n];
    
    // 1. 임시 배열로 복사
    for (int i = 0; i < n; i++) {
        temp_samples[i] = samples[i];
    }

    // 2. 임시 배열 정렬
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - 1 - i; j++) {
            if (temp_samples[j] > temp_samples[j + 1]) {
                float temp = temp_samples[j];
                temp_samples[j] = temp_samples[j + 1];
                temp_samples[j + 1] = temp;
            }
        }
    }

    // 3. 중위수 반환
    return temp_samples[(n - 1) / 2];
}


void setup() {
  // initialize GPIO pins
  pinMode(PIN_LED,OUTPUT);
  pinMode(PIN_TRIG,OUTPUT);
  pinMode(PIN_ECHO,INPUT);
  digitalWrite(PIN_TRIG, LOW);

  // initialize serial port
  Serial.begin(57600);

  // 수정: 중위수 배열 초기화 추가
  for (int i = 0; i < MEDIAN_N; i++) {
    dist_samples[i] = 0.0;
  }
}

void loop() {
  float dist_raw, dist_median; // 수정: dist_filtered를 dist_median으로 대체
    
  // wait until next sampling time.  
  // millis() returns the number of milliseconds since the program started.  
  // will overflow after 50 days.
  if (millis() < last_sampling_time + INTERVAL)
    return;

  // get a distance reading from the USS
  dist_raw = USS_measure(PIN_TRIG,PIN_ECHO);


  // 수정: 범위 기반 필터링 코드를 제거하거나 주석 처리
  // Modify the below if-else statement to implement the range filter
  /*
  if ((dist_raw == 0.0) || (dist_raw > _DIST_MAX)) {
      dist_filtered = dist_prev;    // 범위 벗어나면 이전 값 사용
  } else if (dist_raw < _DIST_MIN) {
      dist_filtered = dist_prev;    // 범위 벗어나면 이전 값 사용
  } else {    // In desired Range
      dist_filtered = dist_raw;     // 정상 범위 → 새 값 사용
      dist_prev = dist_raw;         // 이전 값 갱신
  }
  */


  //수정: 중위수 필터 로직: 새로운 샘플을 배열에 저장
  dist_samples[sample_index] = dist_raw;
  sample_index = (sample_index + 1) % MEDIAN_N;

  //수정: 중위수 계산
  dist_median = calculate_median(dist_samples, MEDIAN_N);


  //수정: EMA 필터의 입력값으로 중위수 필터링 값(dist_filtered) 대신 
  // raw 값(dist_raw)을 사용하도록 수정
  // #define ALPHA 0.2    // EMA weight (0~1 사이 값)
  // Modify the below line to implement the EMA equation
  dist_ema = _EMA_ALPHA * dist_raw + (1.0 - _EMA_ALPHA) * dist_ema;

  // output the distance to the serial port
  Serial.print("Min:");    Serial.print(_DIST_MIN);
  // Serial.print(",raw:"); Serial.print(min(dist_raw, _DIST_MAX + 100)); // 수정: min() 제거하고 raw 그대로 출력
  Serial.print(",raw:"); Serial.print(dist_raw);
  // Serial.print(",filtered:");  Serial.print(min(dist_filtered, _DIST_MAX + 100)); // 🚨 제거
  Serial.print(",ema:");  Serial.print(dist_ema); //수정: EMA는 유지
  Serial.print(",median:"); Serial.print(dist_median); //수정: 중위수 필터 결과 출력
  Serial.print(",Max:");  Serial.print(_DIST_MAX);
  Serial.println("");

  // do something here
  if ((dist_raw < _DIST_MIN) || (dist_raw > _DIST_MAX))
    digitalWrite(PIN_LED, 1);       // LED OFF ->수정: LED ON (범위 벗어남 알림)
  else
    digitalWrite(PIN_LED, 0);       // LED ON ->수정: LED OFF (정상 범위)

  // update last sampling time
  last_sampling_time += INTERVAL;
}

/*
// get a distance reading from USS. return value is in millimeter.
float USS_measure(int TRIG, int ECHO) 
{
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(PULSE_DURATION);
  digitalWrite(TRIG, LOW);
    
  return pulseIn(ECHO, HIGH, TIMEOUT) * SCALE; // unit: mm
}
*/
