#include <cassert>
#include <initializer_list>
#include <vector>

#define LED_BUILTIN 13
constexpr int OUTPUT = 1;
constexpr int LOW = 0;
constexpr int HIGH = 1;

enum class Call { Mode, Write, Delay };
struct Event {
  Call call;
  int pin;
  unsigned long value;
  bool operator==(const Event& other) const {
    return call == other.call && pin == other.pin && value == other.value;
  }
};
std::vector<Event> events;

void pinMode(int pin, int mode) {
  events.push_back({Call::Mode, pin, static_cast<unsigned long>(mode)});
}
void digitalWrite(int pin, int value) {
  events.push_back({Call::Write, pin, static_cast<unsigned long>(value)});
}
void delay(unsigned long milliseconds) {
  events.push_back({Call::Delay, 0, milliseconds});
}

#include "../experiments/blink/blink.ino"

void expect(std::initializer_list<Event> expected) {
  assert(events == std::vector<Event>(expected));
  events.clear();
}

int main() {
  setup();
  expect({{Call::Mode, LED_BUILTIN, OUTPUT}, {Call::Write, LED_BUILTIN, LOW}});

  for (int cycle = 0; cycle < 2; ++cycle) {
    loop();
    expect({
      {Call::Write, LED_BUILTIN, HIGH}, {Call::Delay, 0, 1000},
      {Call::Write, LED_BUILTIN, LOW}, {Call::Delay, 0, 1000},
    });
  }
}
