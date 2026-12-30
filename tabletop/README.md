# Tabletop companion

A game-night app for the Waveshare RP2350-Touch-LCD-1.85C (360x360 round touchscreen).

- **Timer:** 60s, 5m, 15m, 30m, 60m or a custom time. Shake to reset. Flashes and beeps at zero.
- **Dice:** up to 8d6 and 8d20 in one roll, with each result and the total. Shake to roll again.
- **Score:** 2 to 6 players. Shaking never touches scores, and clearing needs a second tap.

## Status

The app logic and screens are written and tested on a PC. It does **not** run on the board yet:
the functions in `src/board.h` (display, touch, accelerometer, buzzer) still have to be
implemented with Waveshare's drivers for this board.

## Test on a PC

```bash
make test
```

Run `./build/test <dir>` to also write each screen as a `.ppm` image.
