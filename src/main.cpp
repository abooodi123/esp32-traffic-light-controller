#include <Arduino.h>

// Two-road traffic light with a pedestrian crossing, written as a finite state machine.

// Road signals (RGB LEDs)
const int A_R = 42, A_G = 41, A_B = 40;
const int B_R = 39, B_G = 35, B_B = 37;

const int POT_PIN = 1;            // sets how the green time is shared between the roads
const int PED_ARRIVED_PIN = 21;   // rising edge: a pedestrian is waiting or crossing
const int PED_GONE_PIN = 20;      // rising edge: the crossing is clear
const int BUZZER_PIN = 47;
const int BUZZER_CHANNEL = 6;

const uint32_t PED_GREEN_MAX_MS = 25000;
const uint32_t PED_BLINK_MS = 5000;
const uint32_t BLINK_PERIOD_MS = 500;
const uint32_t ORANGE_MS = 3000;
const uint32_t GREEN_MIN_MS = 10000;     // road A: 10 to 30 s
const uint32_t GREEN_RANGE_MS = 20000;
const uint32_t GREEN_TOTAL_MS = 40000;   // road B gets whatever is left of 40 s

const int TONE_WALK_HZ = 1000;
const int TONE_BLINK_HZ = 250;

enum State { PED_GREEN, PED_BLINK, A_GREEN, A_ORANGE, B_GREEN, B_ORANGE };

State state;
State road_after_pedestrians = B_GREEN;   // which road gets its turn next
uint32_t state_entered_ms;
uint32_t last_blink_ms;
bool blink_on;

volatile bool pedestrian_present = false;

void IRAM_ATTR on_pedestrian_arrived() { pedestrian_present = true; }
void IRAM_ATTR on_pedestrian_gone() { pedestrian_present = false; }

void set_road_a(int r, int g, int b) {
  digitalWrite(A_R, r);
  digitalWrite(A_G, g);
  digitalWrite(A_B, b);
}

void set_road_b(int r, int g, int b) {
  digitalWrite(B_R, r);
  digitalWrite(B_G, g);
  digitalWrite(B_B, b);
}

// The pedestrian signal is the RGB LED on the board
void set_pedestrian(uint8_t r, uint8_t g) { neopixelWrite(RGB_BUILTIN, r, g, 0); }

void buzz(int hz) { ledcWriteTone(BUZZER_CHANNEL, hz); }

uint32_t road_a_green_ms() {
  return GREEN_MIN_MS + (uint32_t)analogRead(POT_PIN) * GREEN_RANGE_MS / 4095;
}

// Sets every output for a state once, on entry.
void enter(State next, uint32_t now) {
  state = next;
  state_entered_ms = now;

  switch (state) {
    case PED_GREEN:
    case PED_BLINK:
      set_road_a(1, 0, 0);
      set_road_b(1, 0, 0);
      set_pedestrian(0, 255);
      buzz(TONE_WALK_HZ);
      blink_on = true;
      last_blink_ms = now;
      break;
    case A_GREEN:
      set_road_a(0, 1, 0);
      set_road_b(1, 0, 0);
      set_pedestrian(255, 0);
      buzz(0);
      break;
    case A_ORANGE:
      set_road_a(1, 1, 0);
      break;
    case B_GREEN:
      set_road_a(1, 0, 0);
      set_road_b(0, 1, 0);
      set_pedestrian(255, 0);
      buzz(0);
      break;
    case B_ORANGE:
      set_road_b(1, 1, 0);
      break;
  }
}

void blink_pedestrian(uint32_t now) {
  if (now - last_blink_ms < BLINK_PERIOD_MS) {
    return;
  }
  last_blink_ms = now;
  blink_on = !blink_on;
  set_pedestrian(0, blink_on ? 255 : 0);
  buzz(blink_on ? TONE_WALK_HZ : TONE_BLINK_HZ);
}

// After orange: let pedestrians cross if anyone is waiting, otherwise the next road goes.
void leave_orange(State next_road, uint32_t now) {
  if (pedestrian_present) {
    road_after_pedestrians = next_road;
    enter(PED_GREEN, now);
  } else {
    enter(next_road, now);
  }
}

void setup() {
  const int outputs[] = {A_R, A_G, A_B, B_R, B_G, B_B};
  for (int pin : outputs) {
    pinMode(pin, OUTPUT);
  }

  ledcSetup(BUZZER_CHANNEL, 2000, 8);
  ledcAttachPin(BUZZER_PIN, BUZZER_CHANNEL);

  pinMode(PED_ARRIVED_PIN, INPUT);
  pinMode(PED_GONE_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(PED_ARRIVED_PIN), on_pedestrian_arrived, RISING);
  attachInterrupt(digitalPinToInterrupt(PED_GONE_PIN), on_pedestrian_gone, RISING);

  enter(PED_GREEN, millis());
}

void loop() {
  const uint32_t now = millis();
  const uint32_t elapsed = now - state_entered_ms;
  const uint32_t green_a = road_a_green_ms();

  switch (state) {
    case PED_GREEN:
      if (!pedestrian_present || elapsed >= PED_GREEN_MAX_MS) {
        pedestrian_present = false;
        enter(PED_BLINK, now);
      }
      break;
    case PED_BLINK:
      if (elapsed >= PED_BLINK_MS) {
        enter(road_after_pedestrians, now);
      } else {
        blink_pedestrian(now);
      }
      break;
    case A_GREEN:
      if (elapsed >= green_a) enter(A_ORANGE, now);
      break;
    case A_ORANGE:
      if (elapsed >= ORANGE_MS) leave_orange(B_GREEN, now);
      break;
    case B_GREEN:
      if (elapsed >= GREEN_TOTAL_MS - green_a) enter(B_ORANGE, now);
      break;
    case B_ORANGE:
      if (elapsed >= ORANGE_MS) leave_orange(A_GREEN, now);
      break;
  }
}
