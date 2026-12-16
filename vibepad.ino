
#include <HijelHID_BLEKeyboard.h>

// ============================================
// VIBEPAD v1.0
// ESP32-C3-DevKitM-1
// Bluetooth Spotify Controller
// ============================================

HijelHID_BLEKeyboard keyboard(
  "VIBEPAD",
  "VIBEPAD Project",
  100
);

// ---------- PIN CONFIGURATION ----------

const uint8_t SW_PINS[6] = {
  0,  // SW1 Previous
  1,  // SW2 Play/Pause
  3,  // SW3 Next
  4,  // SW4 Seek forward
  5,  // SW5 Search
  6   // SW6 Seek backward
};

#define ENCODER_A       7
#define ENCODER_B       10
#define ENCODER_BUTTON  20

// ---------- TIMING ----------

const unsigned long DEBOUNCE_MS = 25;
const int MUTE_PRESSES = 10;

// ---------- BUTTON STATE ----------

struct Button {
  uint8_t pin;
  bool stable;
  bool previous;
  unsigned long changedAt;
};

Button buttons[6];
Button encoderPush;

// ---------- ENCODER STATE ----------

uint8_t previousEncoder = 0;
int8_t encoderSteps = 0;

const int8_t encoderTable[16] = {
   0, -1,  1,  0,
   1,  0,  0, -1,
  -1,  0,  0,  1,
   0,  1, -1,  0
};

// ============================================
// BUTTON INITIALIZATION
// ============================================

void initButton(Button &b, uint8_t pin) {
  b.pin = pin;

  pinMode(pin, INPUT_PULLUP);

  b.stable = digitalRead(pin);
  b.previous = b.stable;
  b.changedAt = millis();
}

// ============================================
// SHORTCUT FUNCTIONS
// ============================================

void shortcut(uint8_t key, uint8_t modifier) {
  if (!keyboard.isPaired()) return;

  keyboard.tap(key, modifier);
}

// SW1: Previous track
void previousTrack() {
  shortcut(KEY_LEFT, KEY_MOD_LCTRL);
}

// SW2: Play/Pause
void playPause() {
  if (keyboard.isPaired()) {
    keyboard.tap(KEY_SPACE);
  }
}

// SW3: Next track
void nextTrack() {
  shortcut(KEY_RIGHT, KEY_MOD_LCTRL);
}

// SW4: Seek forward 10 seconds
void seekForward() {
  shortcut(KEY_RIGHT, KEY_MOD_LSHIFT);
}

// SW5: Spotify search
void spotifySearch() {
  shortcut(KEY_K, KEY_MOD_LCTRL);
}

// SW6: Seek backward 10 seconds
void seekBackward() {
  shortcut(KEY_LEFT, KEY_MOD_LSHIFT);
}

// Encoder clockwise: Volume up
void volumeUp() {
  shortcut(KEY_UP, KEY_MOD_LCTRL);
}

// Encoder anticlockwise: Volume down
void volumeDown() {
  shortcut(KEY_DOWN, KEY_MOD_LCTRL);
}

// Encoder push: Ctrl + Down, ten times
void muteVolume() {
  if (!keyboard.isPaired()) return;

  for (int i = 0; i < MUTE_PRESSES; i++) {
    keyboard.tap(KEY_DOWN, KEY_MOD_LCTRL);
    delay(80);
  }
}

// ============================================
// SWITCH ACTION ROUTING
// ============================================

void executeSwitch(uint8_t index) {

  switch (index) {

    case 0:
      previousTrack();
      break;

    case 1:
      playPause();
      break;

    case 2:
      nextTrack();
      break;

    case 3:
      seekForward();
      break;

    case 4:
      spotifySearch();
      break;

    case 5:
      seekBackward();
      break;
  }
}

// ============================================
// BUTTON DEBOUNCING
// ============================================

void updateButton(Button &b, void (*action)()) {

  bool reading = digitalRead(b.pin);

  if (reading != b.previous) {
    b.previous = reading;
    b.changedAt = millis();
  }

  if (millis() - b.changedAt >= DEBOUNCE_MS) {

    if (reading != b.stable) {

      b.stable = reading;

      if (b.stable == LOW) {
        action();
      }
    }
  }
}

void updateSwitches() {

  for (int i = 0; i < 6; i++) {

    bool reading = digitalRead(buttons[i].pin);

    if (reading != buttons[i].previous) {
      buttons[i].previous = reading;
      buttons[i].changedAt = millis();
    }

    if (millis() - buttons[i].changedAt >= DEBOUNCE_MS) {

      if (reading != buttons[i].stable) {

        buttons[i].stable = reading;

        if (buttons[i].stable == LOW) {
          executeSwitch(i);
        }
      }
    }
  }
}

// ============================================
// ROTARY ENCODER
// ============================================

void updateEncoder() {

  uint8_t current =
    (digitalRead(ENCODER_A) << 1) |
     digitalRead(ENCODER_B);

  uint8_t index =
    (previousEncoder << 2) | current;

  encoderSteps += encoderTable[index];

  previousEncoder = current;

  // One complete quadrature cycle
  // is treated as one encoder detent.

  if (encoderSteps >= 4) {

    encoderSteps = 0;
    volumeUp();

  } else if (encoderSteps <= -4) {

    encoderSteps = 0;
    volumeDown();
  }
}

// ============================================
// SETUP
// ============================================

void setup() {

  // Initialize six switches
  for (int i = 0; i < 6; i++) {
    initButton(buttons[i], SW_PINS[i]);
  }

  // Initialize rotary encoder
  pinMode(ENCODER_A, INPUT_PULLUP);
  pinMode(ENCODER_B, INPUT_PULLUP);

  previousEncoder =
    (digitalRead(ENCODER_A) << 1) |
     digitalRead(ENCODER_B);

  // Encoder push switch
  initButton(encoderPush, ENCODER_BUTTON);

  // BLE keyboard
  keyboard.setTapDelay(35);
  keyboard.setKeyGap(45);

  keyboard.begin();
}

// ============================================
// MAIN LOOP
// ============================================

void loop() {

  updateSwitches();

  updateButton(encoderPush, muteVolume);

  updateEncoder();

  delay(1);
}
void setup() {
  // put your setup code here, to run once:

}

void loop() {
  // put your main code here, to run repeatedly:

}
