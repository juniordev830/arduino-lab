# Blink — built-in LED

## Goal

Confirm the Arduino toolchain and board are working by blinking the board's built-in LED. This experiment requires no external components or jumper wires.

## Hardware

- An Arduino-compatible board that defines LED_BUILTIN.
- USB cable suitable for data and power.

## Upload

1. Open blink.ino in Arduino IDE.
2. Select the exact board model and port.
3. Compile, then upload.
4. The built-in LED should turn on and off at roughly one-second intervals.

Alternatively, with Arduino CLI, install/select the board's core first, then compile and upload using the FQBN and port for your board:

```bash
arduino-cli compile --fqbn <YOUR_BOARD_FQBN> experiments/blink
arduino-cli upload -p <YOUR_PORT> --fqbn <YOUR_BOARD_FQBN> experiments/blink
```

Replace the placeholders with the values for your board. No external LED or power supply should be connected for this experiment.

## Test without a board

From the repository root, compile the sketch against fake Arduino calls:

```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic tests/blink_sketch_test.cpp -o /tmp/blink_sketch_test
/tmp/blink_sketch_test
```

The test checks that setup configures only the built-in LED pin as an output
and writes LOW, and that two complete cycles alternate HIGH and LOW with a
1000 ms delay after each write. It runs without USB or an upload; it does not
measure real LED brightness or elapsed time on a board.
