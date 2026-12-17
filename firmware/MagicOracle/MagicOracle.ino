#include <TFT_eSPI.h>
#include <esp_system.h>
#include <algorithm>

TFT_eSPI screen;
const int TRIG = 25, ECHO = 26;
const uint16_t night = 0x1085, gold = 0xFDC9, cream = 0xFF78;
enum Phase { IDLE, READING, REVEAL };
Phase phase = IDLE;
const char* names[] = {"Patience", "Confidence", "Reflection", "Indecision"};
// A slash separates lines. Each line fits ten 12-pixel characters.
const char* fortunes[4][4] = {
    {"A late/bloom will/be yours.", "What you/wait for/is near.",
     "Quiet days/grow deep/roots.", "A small/seed will/surprise/you."},
    {"Knock. The/door will/open.", "Your voice/will find/an ally.",
     "Step out./Luck will/follow.", "A bold/choice/shines."},
    {"An old/map holds/a clue.", "A memory/will light/your way.",
     "Look back/to see/the path/ahead.", "An old/idea will/bloom."},
    {"Two paths/meet under/one moon.", "A detour/hides a/gift.",
     "A question/will open/two doors.", "The fog/will lift/by dawn."}};
unsigned long started, lastSample, missingSince;
int consecutive, count;
float samples[36];

void lines(const char* message, int y, int size, uint16_t color) {
  screen.setTextColor(color, night);
  screen.setTextSize(size);
  String text(message);
  while (true) {
    int split = text.indexOf('/');
    String line = split < 0 ? text : text.substring(0, split);
    screen.drawCentreString(line, 67, y, 1);
    if (split < 0) break;
    text = text.substring(split + 1);
    y += 10 * size;
  }
}
void frame() {
  screen.fillScreen(night);
  screen.drawRoundRect(2, 2, 131, 236, 9, gold);
  screen.fillCircle(66, 30, 16, gold);
  screen.fillCircle(73, 25, 14, night);
  for (int x : {24, 109}) {
    screen.drawFastHLine(x - 4, 30, 9, gold);
    screen.drawFastVLine(x, 26, 9, gold);
  }
  lines("MAGIC ORACLE", 54, 1, gold);
}
void idle() {
  phase = IDLE;
  consecutive = 0;
  missingSince = 0;
  frame();
  lines("Place your/hand above/the sensor", 86, 2, cream);
  lines("5 - 35 cm", 166, 1, gold);
  lines("Hold for 3 seconds", 204, 1, cream);
  Serial.println("IDLE");
}
// Sound travels out and back. Divide 0.0343 cm per microsecond by two.
float distanceCm() {
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  unsigned long us = pulseIn(ECHO, HIGH, 25000);
  return us ? us * 0.01715f : -1;
}
// Filter isolated spikes before measuring range and direction.
int movement() {
  float smooth[36];
  for (int i = 1; i < count - 1; i++) {
    float triple[] = {samples[i - 1], samples[i], samples[i + 1]};
    std::sort(triple, triple + 3);
    smooth[i - 1] = triple[1];
  }
  int n = count - 2;
  float low = smooth[0], high = low, travel = 0;
  for (int i = 1; i < n; i++) {
    low = std::min(low, smooth[i]);
    high = std::max(high, smooth[i]);
    travel += fabsf(smooth[i] - smooth[i - 1]);
  }
  // A reversal adds travel but cancels part of the net displacement.
  float net = smooth[n - 1] - smooth[0];
  Serial.printf("range %.1f net %.1f travel %.1f cm\n", high - low, net, travel);
  if (high - low < 3.0f) return 0;
  if (fabsf(net) >= 4 && fabsf(net) >= 0.5f * travel) return net < 0 ? 1 : 2;
  return 3;
}
void reveal() {
  int group = movement();
  const char* fortune = fortunes[group][random(4)];
  frame();
  lines(names[group], 76, 2, gold);
  lines(fortune, 110, 2, cream);
  lines("Remove hand to reset", 211, 1, gold);
  phase = REVEAL;
  started = millis();
  Serial.printf("REVEAL %s %s\n", names[group], fortune);
}
void setup() {
  Serial.begin(115200);
  pinMode(TRIG, OUTPUT);
  digitalWrite(TRIG, LOW);
  pinMode(ECHO, INPUT);
  screen.init();
  screen.setRotation(0);
  pinMode(4, OUTPUT);
  digitalWrite(4, HIGH);
  randomSeed(esp_random());
  idle();
}
void loop() {
  unsigned long now = millis();
  if (now - lastSample < 100) return;
  lastSample = now;
  float cm = distanceCm();
  // Allow a little more motion at the boundaries once a hand enters.
  bool present = phase == IDLE ? (cm >= 5 && cm <= 35) : (cm >= 4 && cm <= 38);
  if (present)
    missingSince = 0;
  else if (!missingSince)
    missingSince = now;
  unsigned long elapsed = now - started;
  // Report once a second even when waiting for a hand.
  static unsigned long report = 0;
  if (phase != READING && now - report >= 1000) {
    report = now;
    Serial.printf("%lu %s ", now, phase == IDLE ? "idle" : "holding");
    if (cm < 0)
      Serial.println("no echo");
    else
      Serial.printf("%.1f cm\n", cm);
  }
  if (phase == IDLE) {
    consecutive = present ? consecutive + 1 : 0;
    if (consecutive < 3) return;
    phase = READING;
    started = now;
    elapsed = 0;
    count = 0;
    frame();
    lines("Reading/the stars", 92, 2, cream);
    screen.drawRect(16, 155, 103, 12, gold);
    Serial.println("READING");
  }
  if (phase == READING) {
    if (missingSince && now - missingSince >= 500) {
      idle();
      return;
    }
    if (present && count < 36) samples[count++] = cm;
    Serial.printf("%lu ms %.1f cm\n", elapsed, cm);
    screen.fillRect(18, 157, std::min(99UL, elapsed * 99 / 3000), 8, gold);
    // Allow up to 400 ms extra if the last sample drops out.
    if (elapsed >= 3000) {
      if (count >= 21 && present)
        reveal();
      else if (count < 21 || elapsed >= 3400)
        idle();
    }
  }
  // Require both a minimum display time and sustained absence.
  else if (phase == REVEAL && elapsed >= 4000 && missingSince &&
           now - missingSince >= 800) {
    idle();
  }
}
