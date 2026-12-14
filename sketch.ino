#define ENCODER_A 2
#define ENCODER_B 3
#define MOTOR_PWM 5

volatile long encoderCount = 0;
const int COUNTS_PER_REV = 20;

unsigned long previousTime = 0;

// Kontrol Modları
bool piMode = false;
int manualPwmPercent = 0;
float targetRPM = 0.0;

// PI Kontrolcü Katsayıları ve Değişkenleri
float Kp = 0.8;
float Ki = 0.5;
float integralError = 0.0;

void encoderISR() {
  if (digitalRead(ENCODER_B) == HIGH) {
    encoderCount++;
  } else {
    encoderCount--;
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(ENCODER_A, INPUT_PULLUP);
  pinMode(ENCODER_B, INPUT_PULLUP);
  pinMode(MOTOR_PWM, OUTPUT);

  attachInterrupt(digitalPinToInterrupt(ENCODER_A), encoderISR, RISING);

  Serial.println("=== AGV Motor Kontrol Sistemi ===");
  Serial.println("Acik Cevrim PWM Komutu : H 50");
  Serial.println("Kapali Cevrim PI Komutu: R 100");
}

void loop() {
  // 1. Satır Bazlı Güvenli Seri Port Okuma
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim(); // Baştaki ve sondaki boşlukları/satır sonlarını temizle

    if (input.length() > 0) {
      char command = input.charAt(0);
      String valueStr = input.substring(1); // İlk harften sonrasını al
      valueStr.trim(); // Aradaki boşlukları temizle (H 100 veya H100 fark etmez)

      if (command == 'H' || command == 'h') {
        piMode = false;
        manualPwmPercent = constrain(valueStr.toInt(), 0, 100);
        int pwmValue = map(manualPwmPercent, 0, 100, 0, 255);
        analogWrite(MOTOR_PWM, pwmValue);

        Serial.print("[Acik Cevrim] PWM Hizi: %");
        Serial.println(manualPwmPercent);
      } 
      else if (command == 'R' || command == 'r') {
        piMode = true;
        targetRPM = valueStr.toFloat();
        integralError = 0.0;

        Serial.print("[PI Kontrol] Hedef Hiz: ");
        Serial.print(targetRPM);
        Serial.println(" RPM");
      }
    }
  }

  // 2. Saniyede 10 Kez (100 ms) Hız Hesabı ve PI Kontrol
  unsigned long currentTime = millis();
  unsigned long dt = currentTime - previousTime;

  if (dt >= 100) {
    previousTime = currentTime;
    float dtSeconds = dt / 1000.0;

    noInterrupts();
    long count = encoderCount;
    interrupts();

    static long oldCount = 0;
    long difference = count - oldCount;
    oldCount = count;

    float currentRPM = (difference / (float)COUNTS_PER_REV) * (60.0 / dtSeconds);

    if (piMode) {
      float error = targetRPM - abs(currentRPM);
      integralError += error * dtSeconds;
      integralError = constrain(integralError, -200.0, 200.0);

      float piOutput = (Kp * error) + (Ki * integralError);
      int pwmValue = constrain((int)piOutput, 0, 255);
      analogWrite(MOTOR_PWM, pwmValue);
    }

    Serial.print("Darbe: ");
    Serial.print(count);
    Serial.print(" | Anlik RPM: ");
    Serial.println(currentRPM);
  }
}