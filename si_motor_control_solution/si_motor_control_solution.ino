// ----------------- 핀 설정 -----------------
const int SV_PIN = 5;      // 속도 제어 (PWM) 핀
const int SPEED_PIN = 2;   // 속도 피드백 핀 (인터럽트)
const int FR_PIN = 8;      // 방향 (Forward/Reverse) 핀
const int EN_PIN = 9;      // 모터 활성화 (Enable) 핀
const int BRK_PIN = 10;    // 브레이크 핀
const int INPUT_PIN_A0 = A0; // RPM 제어 입력 핀 (400 RPM)
const int INPUT_PIN_A1 = A1; // RPM 제어 입력 핀 (600 RPM)
const int INPUT_PIN_A2 = A2; // RPM 제어 입력 핀 (200 RPM)
const int INPUT_PIN_A3 = A3; // RPM 제어 입력 핀 (0 RPM)

// =================================================================
// *** 중요: 1단계 실험에서 찾은 값을 여기에 입력하세요! ***
const int MIN_PWM = 10; // 예시 값입니다. 반드시 직접 찾은 값으로 교체하세요.
// =================================================================

// ----------------- 제어 설정 -----------------
const unsigned long FEEDBACK_INTERVAL_MS = 100; // RPM 측정 주기
const int PULSES_PER_REV = 12; // 모터의 회전당 펄스 수
const float MAX_RPM = 4500.0;  // 최대 RPM (PWM 255에 해당)
const unsigned long DEBOUNCE_MS = 50; // 디바운스 시간 (밀리초)

// ----------------- 변수 선언 -----------------
volatile long pulse_count = 0;
unsigned long last_feedback_time = 0;
float current_rpm = 0.0;
float target_rpm = 0.0; // 동적으로 설정될 목표 RPM

const uint32_t MIN_EDGE_US = 200; // 최소 펄스 간격 (마이크로초)
volatile uint32_t last_edge_us = 0;

// 버튼 토글 상태 및 디바운스 변수
bool a0_toggled = false;
bool a1_toggled = false;
bool a2_toggled = false;
bool a3_toggled = false;
bool last_a0_state = HIGH;
bool last_a1_state = HIGH;
bool last_a2_state = HIGH;
bool last_a3_state = HIGH;
unsigned long last_a0_time = 0;
unsigned long last_a1_time = 0;
unsigned long last_a2_time = 0;
unsigned long last_a3_time = 0;

// ----------------- 함수 선언 -----------------

// 인터럽트 발생 시 펄스 카운트
void countPulse() {
  uint32_t now = micros();
  if (now - last_edge_us >= MIN_EDGE_US) {
    pulse_count++;
    last_edge_us = now;
  }
}

// RPM 계산 (항상 양수 크기만 반환)
float calculateRPM(long pulses, unsigned long dt_ms) {
  if (dt_ms > 0 && pulses >= 0) {
    return (pulses * 60.0 * 1000.0) / (PULSES_PER_REV * dt_ms);
  }
  return 0.0;
}

// RPM 측정 함수 (긴 주기로 호출하여 안정적인 값 계산)
void checkMotorFeedback() {
  unsigned long now = millis();
  if (now - last_feedback_time >= FEEDBACK_INTERVAL_MS) {
    unsigned long dt_ms = now - last_feedback_time;
    last_feedback_time = now;
    
    noInterrupts();
    long pulses_read = pulse_count;
    pulse_count = 0;
    interrupts();

    current_rpm = calculateRPM(pulses_read, dt_ms);
  }
}

// 버튼 입력 처리 및 토글 상태 업데이트
void handleButtonInputs() {
  unsigned long now = millis();
  
  // A0 버튼 처리
  bool a0_state = digitalRead(INPUT_PIN_A0);
  if (a0_state == LOW && last_a0_state == HIGH && (now - last_a0_time >= DEBOUNCE_MS)) {
    a0_toggled = !a0_toggled;
    if (a0_toggled) {
      // A0 토글 시 다른 버튼 상태 초기화
      a1_toggled = false;
      a2_toggled = false;
      a3_toggled = false;
    }
    last_a0_time = now;
  }
  last_a0_state = a0_state;

  // A1 버튼 처리
  bool a1_state = digitalRead(INPUT_PIN_A1);
  if (a1_state == LOW && last_a1_state == HIGH && (now - last_a1_time >= DEBOUNCE_MS)) {
    a1_toggled = !a1_toggled;
    if (a1_toggled) {
      // A1 토글 시 다른 버튼 상태 초기화
      a0_toggled = false;
      a2_toggled = false;
      a3_toggled = false;
    }
    last_a1_time = now;
  }
  last_a1_state = a1_state;

  // A2 버튼 처리
  bool a2_state = digitalRead(INPUT_PIN_A2);
  if (a2_state == LOW && last_a2_state == HIGH && (now - last_a2_time >= DEBOUNCE_MS)) {
    a2_toggled = !a2_toggled;
    if (a2_toggled) {
      // A2 토글 시 다른 버튼 상태 초기화
      a0_toggled = false;
      a1_toggled = false;
      a3_toggled = false;
    }
    last_a2_time = now;
  }
  last_a2_state = a2_state;

  // A3 버튼 처리
  bool a3_state = digitalRead(INPUT_PIN_A3);
  if (a3_state == LOW && last_a3_state == HIGH && (now - last_a3_time >= DEBOUNCE_MS)) {
    a3_toggled = !a3_toggled;
    if (a3_toggled) {
      // A3 토글 시 다른 버튼 상태 초기화
      a0_toggled = false;
      a1_toggled = false;
      a2_toggled = false;
    }
    last_a3_time = now;
  }
  last_a3_state = a3_state;
}

// 입력 핀 상태를 확인하여 목표 RPM 설정
void setTargetRPM() {
  if (a3_toggled) {
    target_rpm = 0.0; // A3이 토글되면 정지 (우선순위 최고)
  } else if (a2_toggled) {
    target_rpm = 200.0; // A2가 토글되면 200 RPM
  } else if (a1_toggled) {
    target_rpm = 600.0; // A1이 토글되면 600 RPM
  } else if (a0_toggled) {
    target_rpm = 400.0; // A0이 토글되면 400 RPM
  } else {
    target_rpm = 0.0; // 아무 버튼도 토글되지 않으면 정지
  }
}

// PWM 출력 함수
void controlMotor() {
  int pwm_output = 0;
  if (abs(target_rpm) > 0) {
    // 선형 매핑: PWM = (target_rpm / 4500) * 255
    pwm_output = (target_rpm / MAX_RPM) * 255.0;
    pwm_output = max(pwm_output, MIN_PWM); // MIN_PWM 이하로 내려가지 않도록
  }
  pwm_output = constrain(pwm_output, 0, 255);
  analogWrite(SV_PIN, pwm_output);

  // 디버깅 출력
  Serial.print("Target: "); Serial.print(target_rpm);
  Serial.print(" | Current Speed: "); Serial.print(current_rpm, 2);
  Serial.print(" | PWM: "); Serial.println(pwm_output);
}

// ----------------- 주요 실행 함수 -----------------

void setup() {
  Serial.begin(115200);
  pinMode(SV_PIN, OUTPUT);
  pinMode(FR_PIN, OUTPUT);
  pinMode(EN_PIN, OUTPUT);
  pinMode(BRK_PIN, OUTPUT);
  pinMode(SPEED_PIN, INPUT_PULLUP);
  pinMode(INPUT_PIN_A0, INPUT_PULLUP); // A0 풀업 설정
  pinMode(INPUT_PIN_A1, INPUT_PULLUP); // A1 풀업 설정
  pinMode(INPUT_PIN_A2, INPUT_PULLUP); // A2 풀업 설정
  pinMode(INPUT_PIN_A3, INPUT_PULLUP); // A3 풀업 설정

  digitalWrite(EN_PIN, LOW);
  digitalWrite(BRK_PIN, LOW);
  
  // 목표 RPM 부호에 따라 방향을 '최초에 한 번만' 설정
  // 모든 목표 RPM은 양수이므로 CCW로 고정
  digitalWrite(FR_PIN, HIGH); // CCW
  Serial.println("--- Direction Set to CCW ---");
  
  attachInterrupt(digitalPinToInterrupt(SPEED_PIN), countPulse, RISING);
  Serial.println("--- Fixed PWM Control with Toggle Inputs Start ---");

  // 타이머 초기화
  last_feedback_time = millis();
}

void loop() {
  checkMotorFeedback(); // RPM 측정
  handleButtonInputs(); // 버튼 입력 처리 및 토글 상태 업데이트
  setTargetRPM();      // 토글 상태에 따라 목표 RPM 설정
  controlMotor();       // PWM 출력
}
