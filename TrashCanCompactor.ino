#include <TimerOne.h>
#include <SoftwareSerial.h>

// 모터 제어 핀
const int PWM_PIN    = 9;
const int DIR_PIN    = 4;
const int BRAKE_PIN  = 2;
const int BUTTON_PIN = 7;

// HM-10 BLE 모듈 핀 (HM-10 TX -> D10, HM-10 RX -> D11)
const int BLE_RX_PIN = 10;   // 아두이노 RX (HM-10 TX와 연결)
const int BLE_TX_PIN = 11;   // 아두이노 TX (HM-10 RX와 연결)

// BLE 시리얼 객체 생성
SoftwareSerial ble(BLE_RX_PIN, BLE_TX_PIN);

const int DUTY = 300;        // 0~1023 범위에서 듀티값 (PWM 세기)

void setup() {
  // 모터/버튼 핀 설정
  pinMode(DIR_PIN, OUTPUT);
  pinMode(BRAKE_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);   // 버튼 입력 (내부 풀업 사용)

  digitalWrite(BRAKE_PIN, HIGH);       // 브레이크 해제

  // 타이머 설정 (5kHz PWM)
  Timer1.initialize(200);              // 1 / (200µs) = 5kHz
  Timer1.pwm(PWM_PIN, 0);              // 초기 PWM 정지

  // 디버그용 하드웨어 시리얼 (PC 시리얼 모니터)
  Serial.begin(9600);

  // HM-10 시리얼 
  ble.begin(9600);

  Serial.println("Trash Compactor Ready");
}

void loop() {
  bool startRequested = false;

  // 1) 버튼 눌림 확인 (LOW이면 눌린 상태)
  if (digitalRead(BUTTON_PIN) == LOW) {
    delay(50); // 디바운스
    if (digitalRead(BUTTON_PIN) == LOW) {
      startRequested = true;
      Serial.println("Button pressed: start cycle");
    }
  }

  // 2) BLE(HM-10)에서 명령 수신
  if (ble.available()) {
    char cmd = ble.read();
    Serial.print("BLE cmd: ");
    Serial.println(cmd);

    // iOS 앱에서 'C' 문자 보내면 한 사이클 실행
    if (cmd == 'C') {
      startRequested = true;
    }
  }

  // 3) 시작 요청이 있으면 한 사이클 실행
  if (startRequested) {
    runCycle();
  }
}

// 한 번의 압축 + 복귀 사이클
void runCycle() {
  Serial.println("Cycle start");

  // 정방향 14.5초 (압축)
  digitalWrite(DIR_PIN, LOW);
  Timer1.setPwmDuty(PWM_PIN, DUTY);
  delay(14500);

  // 역방향 14.3초 (복귀)
  digitalWrite(DIR_PIN, HIGH);
  Timer1.setPwmDuty(PWM_PIN, DUTY);
  delay(14300);

  // 정지
  Timer1.setPwmDuty(PWM_PIN, 0);
  Serial.println("Cycle end, stop motor");

  // 버튼이 계속 눌려 있으면 다음 사이클 방지
  while (digitalRead(BUTTON_PIN) == LOW) {
    delay(10);
  }

  // 오작동 방지를 위해 2초 대기
  delay(2000);
}
