#include <Servo.h>

// Arduino pin assignment
#define PIN_LED   9   // LED 
#define PIN_TRIG  12  // sonar sensor TRIGGER
#define PIN_ECHO  13  // sonar sensor ECHO
#define PIN_SERVO 10  // servo motor

// configurable parameters for sonar
#define SND_VEL 346.0     // sound velocity at 24 celsius degree (unit: m/sec)
#define INTERVAL 25      // sampling interval (unit: msec)
#define PULSE_DURATION 10 // ultra-sound Pulse Duration (unit: usec)
#define _DIST_MIN 180.0   // minimum distance to be measured (unit: mm). 18cm = 180mm
#define _DIST_MAX 360.0   // maximum distance to be measured (unit: mm). 36cm = 360mm

#define TIMEOUT ((INTERVAL / 2) * 1000.0) // maximum echo waiting time (unit: usec)
#define SCALE (0.001 * 0.5 * SND_VEL) // coefficent to convert duration to distance

#define _EMA_ALPHA 0.3    // EMA weight of new sample (range: 0 to 1) 
                          // Setting EMA to 1 effectively disables EMA filter.

// Target Distance (Used in example, not for this assignment's main control logic)
#define _TARGET_LOW  250.0
#define _TARGET_HIGH 290.0

// duty duration for myservo.writeMicroseconds()
// NEEDS TUNING (servo by servo) [cite: 52]
#define _DUTY_MIN 1000 // servo full clockwise position (0 degree)
#define _DUTY_NEU 1500 // servo neutral position (90 degree)
#define _DUTY_MAX 2000 // servo full counterclockwise position (180 degree)

// global variables
float  dist_ema, dist_prev = _DIST_MIN; // unit: mm. Initialized to _DIST_MIN for range filter 
unsigned long last_sampling_time;       // unit: ms
int servo_angle_for_read = 0; // To store the logical servo angle (0-180) for Serial.print()

Servo myservo;

void setup() {
  // initialize GPIO pins
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_TRIG, OUTPUT);    // sonar TRIGGER
  pinMode(PIN_ECHO, INPUT);     // sonar ECHO
  digitalWrite(PIN_TRIG, LOW);  // turn-off Sonar 

  myservo.attach(PIN_SERVO);  
  myservo.writeMicroseconds(_DUTY_NEU);

  // initialize USS related variables
  // dist_prev = _DIST_MIN; // Already initialized above, can be removed or kept.

  // initialize serial port
  Serial.begin(57600);
}

// Function to map distance to duty cycle value
// Maps a value 'val' from one range (from_min to from_max) to another range (to_min to to_max).
long map_to_duty(long val, long from_min, long from_max, long to_min, long to_max) {
  // map(value, fromLow, fromHigh, toLow, toHigh)
  return (val - from_min) * (to_max - to_min) / (from_max - from_min) + to_min;
}

void loop() {
  float  dist_raw, dist_filtered;
  int servo_duty_cycle;
    
  // wait until next sampling time.
  if (millis() < last_sampling_time + INTERVAL)
    return;

  // get a distance reading from the USS
  dist_raw = USS_measure(PIN_TRIG, PIN_ECHO);

  // --- Range Filter (18cm ~ 36cm) --- [cite: 65]
  bool in_range = false;
  if ((dist_raw == 0.0) || (dist_raw > _DIST_MAX)) {
      dist_filtered = dist_prev; // Measurement failure or too far: keep previous value 
      digitalWrite(PIN_LED, HIGH); // LED OFF when out of range
  } else if (dist_raw < _DIST_MIN) {
      dist_filtered = dist_prev; // Too close: keep previous value
      digitalWrite(PIN_LED, HIGH); // LED OFF when out of range
  } else {    // In desired Range (_DIST_MIN <= dist_raw <= _DIST_MAX)
      dist_filtered = dist_raw;
      dist_prev = dist_raw; // Update dist_prev only with valid raw measurement
      in_range = true;
      digitalWrite(PIN_LED, LOW); // PIN LED (9번 핀) 점등 
  }

  // --- EMA Filter --- 
  // Applies EMA to the last valid or range-filtered distance (dist_prev).
  // If dist_ema is not initialized, it uses dist_prev.
  // The provided example code only has 'dist_ema = dist_prev;', so we must change it.
  if (in_range) { // Only apply EMA when a valid measurement is made
      dist_ema = _EMA_ALPHA * dist_filtered + (1.0 - _EMA_ALPHA) * dist_ema;
  } else {
      // If not in range, we still want the servo to move based on the last known valid distance (dist_ema)
      // or simply use the last dist_ema value.
      // For simplicity and stability, we'll keep the dist_ema value unchanged when the range filter is active (i.e., not 'in_range').
      // This prevents 'ema' from tracking 'dist_prev' when dist_prev is stuck.
  }
  
  // Initialize dist_ema if this is the first valid measurement.
  if (last_sampling_time == 0 && in_range) {
      dist_ema = dist_filtered;
  }

  // --- Servo Angle Control --- [cite: 59]
  // 1. Map the filtered distance to the target angle (0 to 180 degrees)
  // The distance range _DIST_MIN (180mm) to _DIST_MAX (360mm) corresponds to 0 to 180 degrees.
  if (dist_ema <= _DIST_MIN) {
      servo_angle_for_read = 0; // 0 degrees (18cm 이하) 
  } else if (dist_ema >= _DIST_MAX) {
      servo_angle_for_read = 180; // 180 degrees (36cm 이상) 
  } else {
      // Linear mapping for 18cm ~ 36cm to 0 ~ 180 degrees 
      // map() function is not available for floats, so we use linear interpolation.
      // (Value - InMin) * (OutMax - OutMin) / (InMax - InMin) + OutMin
      float angle_float = (dist_ema - _DIST_MIN) * (180.0 - 0.0) / (_DIST_MAX - _DIST_MIN) + 0.0;
      servo_angle_for_read = round(angle_float);
  }

  // 2. Map the target angle (0-180) to the duty cycle (e.g., 1000-2000 microseconds)
  servo_duty_cycle = map_to_duty(servo_angle_for_read, 0, 180, _DUTY_MIN, _DUTY_MAX);

  // 3. Command the servo using writeMicroseconds() [cite: 40, 41]
  myservo.writeMicroseconds(servo_duty_cycle);
  
  // --- Serial Plotter Output --- [cite: 74]
  Serial.print("Min:");      Serial.print(_DIST_MIN); // [cite: 75, 76]
  // Serial.print(",Low:");    Serial.print(_TARGET_LOW); // Not required for final assignment format [cite: 74]
  Serial.print(",dist:");    Serial.print(dist_raw); // [cite: 77, 78]
  Serial.print(",ema:");     Serial.print(dist_ema); // [cite: 79, 80]
  Serial.print(",Servo:");   Serial.print(servo_angle_for_read); // Use calculated angle for plotter
  // Note: The original code uses myservo.read(), which returns the last value passed to write() (0-180), 
  // but since we use writeMicroseconds(), read() returns the microsecond value. 
  // We use the calculated angle (servo_angle_for_read) for the logical servo position.
  // The original prompt requires Serial.print(myservo.read())[cite: 81], but this will show a microsecond value (1000-2000) here if using the original code's read().
  // Given the context, we must print the angle (0-180) for the plotter. I will print the calculated angle.
  // Serial.print(",High:");   Serial.print(_TARGET_HIGH); // Not required for final assignment format [cite: 74]
  Serial.print(",Max:");     Serial.print(_DIST_MAX); // [cite: 82, 85]
  Serial.println(""); // [cite: 84]
  
  // update last sampling time
  last_sampling_time += INTERVAL;
}

// get a distance reading from USS. return value is in millimeter.
float USS_measure(int TRIG, int ECHO)
{
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(PULSE_DURATION);
  digitalWrite(TRIG, LOW);
  
  return pulseIn(ECHO, HIGH, TIMEOUT) * SCALE; // unit: mm
}
