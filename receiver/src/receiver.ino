#include <Arduino.h>

#define LORA_RX_PIN D7  // zluta
#define LORA_TX_PIN D6  // bila

#define MOTOR_1_PIN D0
#define MOTOR_2_PIN D1
#define MOTOR_3_PIN D2
#define MOTOR_4_PIN D3
#define MOTOR_5_PIN D4
#define MOTOR_6_PIN D5
#define MOTOR_7_PIN D8
#define MOTOR_8_PIN D9

const uint8_t motorPins[] = {
  MOTOR_1_PIN, MOTOR_2_PIN, MOTOR_3_PIN, MOTOR_4_PIN,
  MOTOR_5_PIN, MOTOR_6_PIN, MOTOR_7_PIN, MOTOR_8_PIN
};
const size_t MOTOR_COUNT = sizeof(motorPins) / sizeof(motorPins[0]);

const unsigned long MOTOR_ON_MS = 2000;   // delka vibrace
const unsigned long MOTOR_OFF_MS = 1000;  // pauza mezi motory

const int ledPin = D10;
const int freq = 30000;
const int res = 10;     // 10-bit rozliseni (0-1023)

bool ledOn = false;

void initLoRa();
void startListening();
void handleLoRaData();
void setLed(bool on);
void initMotors();
void setMotor(size_t index, bool on);
void runMotorTest();

void setup() {
  Serial.begin(115200);

  initMotors();

  if (ledcAttach(ledPin, freq, res)) {
    Serial.println("PWM pro LED/MOSFET pripraveno");
  }
  setLed(false);

  initLoRa();
  startListening();
}

void loop() {
  handleLoRaData();
  runMotorTest();
}

void initMotors() {
  for (size_t i = 0; i < MOTOR_COUNT; i++) {
    pinMode(motorPins[i], OUTPUT);
    digitalWrite(motorPins[i], LOW);
  }
}

void setMotor(size_t index, bool on) {
  digitalWrite(motorPins[index], on ? HIGH : LOW);
  Serial.print("Motor ");
  Serial.print(index + 1);
  Serial.println(on ? " ON" : " OFF");
}

// Neblokujici test: motory 1..8 postupne, kazdy 2 s vibrace, 1 s pauza, dokola
void runMotorTest() {
  static size_t current = 0;
  static bool running = false;
  static unsigned long lastChange = 0;

  unsigned long now = millis();

  if (!running && now - lastChange >= MOTOR_OFF_MS) {
    setMotor(current, true);
    running = true;
    lastChange = now;
  } else if (running && now - lastChange >= MOTOR_ON_MS) {
    setMotor(current, false);
    running = false;
    lastChange = now;
    current = (current + 1) % MOTOR_COUNT;
  }
}

void initLoRa() {
  Serial1.begin(9600, SERIAL_8N1, LORA_RX_PIN, LORA_TX_PIN);
  delay(2000);

  Serial.println("--- LoRa-E5 Receiver Setup ---");
  Serial1.println("AT+MODE=TEST");
  delay(500);
  // Musi odpovidat konfiguraci na vysilaci (transmitter.ino)
  Serial1.println("AT+TEST=RFCFG,868,SF7,125,12,15,14,ON,OFF,OFF");
  delay(500);
}

void startListening() {
  Serial1.println("AT+TEST=RXLRPKT");
}

void handleLoRaData() {
  static String line = "";

  while (Serial1.available()) {
    char c = Serial1.read();
    Serial.write(c);

    if (c == '\n') {
      line.trim();

      int rxIndex = line.indexOf("+TEST: RX \"");
      if (rxIndex != -1) {
        int hexStart = rxIndex + strlen("+TEST: RX \"");
        int hexEnd = line.indexOf('"', hexStart);

        if (hexEnd != -1) {
          String hexPayload = line.substring(hexStart, hexEnd);
          String message = "";

          for (int i = 0; i + 1 < hexPayload.length(); i += 2) {
            String byteStr = hexPayload.substring(i, i + 2);
            char decoded = (char) strtol(byteStr.c_str(), nullptr, 16);
            message += decoded;
          }

          Serial.print("[RECEIVED] -> ");
          Serial.println(message);

          if (message == "BTN:1") {
            ledOn = !ledOn;
            setLed(ledOn);
          }
        }

        // Modul se po prijeti paketu vraci do standby, znovu spustime naslouchani
        startListening();
      }

      line = "";
    } else if (c != '\r') {
      line += c;
    }
  }
}

void setLed(bool on) {
  ledcWrite(ledPin, on ? 1023 : 0);
  Serial.print("LED ");
  Serial.println(on ? "ON" : "OFF");
}
