// Original TTGO T-Display. ECHO goes through 3.3k / 5.6k divider.
const int TRIG = 25, ECHO = 26;
void setup() {
  Serial.begin(115200);
  pinMode(TRIG, OUTPUT);
  digitalWrite(TRIG, LOW);
  pinMode(ECHO, INPUT);
  delay(300);
  Serial.println("Oracle sensor test: GPIO 25/26");
}
void loop() {
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  unsigned long us = pulseIn(ECHO, HIGH, 25000);
  if (us)
    Serial.printf("%lu ms | %lu us | %.1f cm\n", millis(), us, us * 0.01715);
  else
    Serial.printf("%lu ms | timeout | echo=%d\n", millis(), digitalRead(ECHO));
  delay(100);
}
