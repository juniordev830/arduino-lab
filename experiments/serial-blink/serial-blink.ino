/*
 * Non-blocking onboard LED experiment, no external electrical connections.
 * Send 'f' for 150 ms or 's' for 500 ms in Serial Monitor at 9600 baud.
 */
#include "timing.h"

const uint8_t kLedPin = LED_BUILTIN;
const uint8_t kSerialBytesPerLoop = 16;
uint32_t lastToggle = 0;
uint32_t intervalMs = 500;
bool ledOn = false;

void setup() {
  pinMode(kLedPin, OUTPUT);
  digitalWrite(kLedPin, LOW);
  Serial.begin(9600);
  lastToggle = millis();
}

void loop() {
  const uint32_t now = millis();
  if (blink_is_due(now, lastToggle, intervalMs)) {
    lastToggle = now;
    ledOn = !ledOn;
    digitalWrite(kLedPin, ledOn ? HIGH : LOW);
  }

  // Bound the receive work so the next loop can check the LED timer even
  // during a burst of serial input. Unread bytes remain in FIFO order.
  // Restart the interval only when the selected speed actually changes.
  for (uint8_t count = 0; count < kSerialBytesPerLoop && Serial.available() > 0; ++count) {
    const char command = static_cast<char>(Serial.read());
    if (command == 'f' && intervalMs != 150) {
      intervalMs = 150;
      lastToggle = now;
    } else if (command == 's' && intervalMs != 500) {
      intervalMs = 500;
      lastToggle = now;
    }
  }
}
