#include <cassert>
#include <cstdint>
#include <deque>
#include "../experiments/serial-blink/timing.h"

// Lightweight Arduino stubs execute the real sketch without a physical board.
static constexpr uint8_t LED_BUILTIN = 13;
static constexpr uint8_t OUTPUT = 1;
static constexpr uint8_t LOW = 0;
static constexpr uint8_t HIGH = 1;
static uint32_t fake_now = 0;
static uint8_t led_level = LOW;
static unsigned led_transitions = 0;

static uint32_t millis() { return fake_now; }
static void pinMode(uint8_t pin, uint8_t mode) {
    assert(pin == LED_BUILTIN && mode == OUTPUT);
}
static void digitalWrite(uint8_t pin, uint8_t level) {
    assert(pin == LED_BUILTIN);
    if (level != led_level) ++led_transitions;
    led_level = level;
}
struct FakeSerial {
    std::deque<char> pending;
    void begin(unsigned baud) { assert(baud == 9600); }
    int available() const { return static_cast<int>(pending.size()); }
    int read() {
        assert(!pending.empty());
        const char next = pending.front();
        pending.pop_front();
        return next;
    }
};
static FakeSerial Serial;
#include "../experiments/serial-blink/serial-blink.ino"

static void tick(uint32_t at_ms, char command = '\0') {
    fake_now = at_ms;
    if (command != '\0') Serial.pending.push_back(command);
    loop();
}

static void test_repeated_commands_do_not_delay_led() {
    setup();
    tick(10u, 'f');
    for (uint32_t ms = 20u; ms < 160u; ms += 10u) {
        tick(ms, 'f');
        assert(led_transitions == 0);
    }
    tick(160u, 'f');
    assert(led_transitions == 1 && led_level == HIGH);

    // Changing speed starts a new interval; repeats and noise do not.
    tick(180u, 's');
    tick(400u, 's');
    tick(679u, '?');
    assert(led_transitions == 1);
    tick(680u);
    assert(led_transitions == 2 && led_level == LOW);
}

static void test_serial_burst_yields_to_led_timer() {
    // Queue more bytes than one loop may consume. Commands retain FIFO order.
    for (unsigned i = 0; i < 40; ++i) Serial.pending.push_back('?');
    Serial.pending.push_back('f');
    tick(1180u);
    assert(led_transitions == 3 && led_level == HIGH);
    assert(Serial.pending.size() == 25u);
    assert(intervalMs == 500u);
    tick(1190u);
    assert(Serial.pending.size() == 9u && intervalMs == 500u);
    tick(1200u);
    assert(Serial.pending.empty() && intervalMs == 150u);
    tick(1349u);
    assert(led_transitions == 3);
    tick(1350u);
    assert(led_transitions == 4 && led_level == LOW);
}

int main() {
    assert(!blink_is_due(10u, 0u, 150u));
    assert(blink_is_due(150u, 0u, 150u));
    assert(blink_is_due(151u, 0u, 150u));
    assert(!blink_is_due(10u, 0u, 0u));
    // millis wraps after UINT32_MAX, but elapsed time remains correct.
    assert(!blink_is_due(10u, 4294967290u, 20u)); // 16 ms
    assert(blink_is_due(20u, 4294967290u, 20u));  // 26 ms
    test_repeated_commands_do_not_delay_led();
    test_serial_burst_yields_to_led_timer();
    return 0;
}
