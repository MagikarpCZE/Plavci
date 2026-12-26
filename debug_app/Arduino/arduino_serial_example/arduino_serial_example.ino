const int PORTS = 6;
const char* portId[PORTS] = { "1", "2", "3", "4", "A2", "A3" };
const int   portPin[PORTS] = { 3,   5,   6,   9,   10,   11  };

void setup() {
  Serial.begin(9600);
  for (int i = 0; i < PORTS; i++) {
    pinMode(portPin[i], OUTPUT);
    analogWrite(portPin[i], 0);
  }
}

void loop() {
  if (Serial.available() <= 0) return;

  String line = Serial.readStringUntil('\n');
  line.trim();
  if (line.length() == 0) return;

  int sep = line.indexOf(';');
  if (sep <= 0) return;

  int power = line.substring(0, sep).toInt();
  int pin   = line.substring(sep + 1).toInt();

  if (pin < 0 || pin > 13) return;
  if (power < 0)   power = 0;
  if (power > 100) power = 100;

  pinMode(pin, OUTPUT);
  analogWrite(pin, map(power, 0, 100, 0, 255));
}