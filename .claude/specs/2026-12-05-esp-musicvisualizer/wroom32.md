# Idea: the classic ESP32 (ESP32-WROOM-32) as the first board

**Status: idea, not implemented** (owner, 2026-12-08: not needed at the moment; written down so that it is not lost). The firmware runs on a real WROOM-32 board with a strip of 100 LEDs, the captive portal works (owner, 2026-12-13, see O1 in
`decisions.md`); the other checks listed below as unchecked were not reported.

## Where the firmware stands for this board

The ESP32 Dev Module is the default environment (`esp32dev`), so the classic ESP32 with a WROOM-32 module is the first target. Findings of a review
of the code and of the CI build of 2026-12-05 (commit `8e04a68`, all firmware jobs green):

- **Fits.** The CI build uses 48 340 bytes of 327 680 bytes of static RAM (14.8 %) and 955 201 bytes of 1 310 720 bytes of the default app partition
  (72.9 %). The module has 4 MB flash; no PSRAM is needed.
- **Default pin.** The strip data pin defaults to GPIO 16 (`lib/sendspin_core/src/settings.h`). It is free on a WROOM-32. (On a WROVER module GPIO 16
  and 17 are used by the PSRAM, so the default would be wrong there.)
- **BOOT button.** GPIO 0 (`web_server.cpp`, `kButtonPin`) is the BOOT button of the development boards; the reset to the setup network uses it.
- **Tasks.** The Sendspin task has a stack of 12 288 bytes on core 0, the LED task 4 096 bytes on core 1 (`xTaskCreatePinnedToCore`); both are only
  created that way on dual-core chips.

## What may go wrong (all unchecked, they need a board)

1. **Pin choice.** `settings.cpp` accepts any `ledPin` from 0 to 39 (`getInt(patch, "ledPin", 0, 39, ...)`), and the web page the same. On a WROOM-32:
   GPIO 6 to 11 are the flash pins (using one crashes the board), GPIO 34 to 39 are input only (no output for a strip), GPIO 0, 2, 12 and 15 are
   strapping pins (a strip on them can stop the board from booting). See the idea below.
2. **Handshake time.** X25519 is our own portable C (TweetNaCl style), about 5 operations per connection (D1 in `decisions.md`). Expected well under a
   second on 240 MHz, **not measured**. Watch the Wi-Fi behaviour and the task watchdog while it runs on core 0.
3. **LED output with Wi-Fi.** `Adafruit NeoPixel` on the ESP32 should not glitch with Wi-Fi active. If the strip flickers during network traffic this
   is the first place to look.
4. **Captive portal on real phones** (Android and iOS); mDNS announcement after the access point closes.
5. **Memory with a long strip.** 1000 LEDs are accepted by the settings; the free heap with that count is unknown.

## Idea (not decided): reject or warn on pins that cannot work

- `settings.cpp`: refuse GPIO 6 to 11 and 34 to 39 with a message that names the reason; accept 0, 2, 12 and 15 with a warning in the answer of
  `/api/settings` (the web page shows it). Tests in `test/test_settings_leds.cpp` (the file already tries `ledPin` 40 and -1).
- The list is the classic ESP32. The S3 has other flash and PSRAM pins (26 to 32 and 33 to 37 in some modules) and the C3 others (12 to 17): a table per
  chip (`CONFIG_IDF_TARGET_*` in the glue, a parameter in the tested core) would be needed, so the first version could limit itself to the classic ESP32
  and leave the other chips as they are.
- The owner decided on 2026-12-08 that this is **not needed at the moment**.

## First run (task 10 in `tasks.md`)

With a board, check in this order: flash with `pio run -e esp32dev -t upload`; the setup network and the captive portal on a phone; the web UI and a
test picture on a short strip; a YAACC server driving it (handshake time and free heap are in `/api/status`); a long strip; the same with the browser
left open for an hour.
