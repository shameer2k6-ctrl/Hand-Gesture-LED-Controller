
const int ledPins[5] = {11, 10, 9, 3, 2};

void setup() {
  Serial.begin(9600);

  for (int i = 0; i < 5; i++) {
    pinMode(ledPins[i], OUTPUT);
    digitalWrite(ledPins[i], LOW);
  }
}

void loop() {
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();

    if (line.length() == 5) {
      for (int i = 0; i < 5; i++) {
        digitalWrite(ledPins[i], line[i] == '1' ? HIGH : LOW);
      }
    }
  }
}
