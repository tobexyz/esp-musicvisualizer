# Tasks: esp-musicvisualizer

- [x] 1. Repository skeleton: PlatformIO (`esp32dev`, `esp32-s3`, `esp32-c3`), CMake host tests, `.gitignore`, README, CI.
- [x] 2. Primitives and wire: SHA-1/256, HMAC, HKDF, X25519, ChaCha20-Poly1305, base64url, JSON, WebSocket server side, with tests against Python and the RFCs.
- [x] 3. Noise `KKpsk2` responder and transport; interop with the `noiseprotocol` package (`tools/noise_interop.py`).
- [x] 4. Session: init, handshake, hello, activation (admission rules), state, clock bursts, stream start/clear/end, fragments, limits; tests with a fake server.
- [x] 5. Visualizer data: frames 16..20, ordering, bounds, fade; stream object parsing with every malformed case.
- [x] 6. Settings with validation; the picture (spectrum, vu, pulse, palettes, idle); tests.
- [x] 7. Check against the real YAACC server: `esp_sim` + a throw-away JUnit test in yaacc-code (handshake, activation, clock, frames of a tone). **Passed 2026-12-05.**
- [x] 8. Firmware glue: NVS store, shared state, LED task, Sendspin listener + mDNS, Wi-Fi manager with access point and captive DNS, web server and page, main.
- [x] 9. CI builds the firmware: ESP32 and ESP32-S3 compiled at the first try, ESP32-C3 needed `-DARDUINO_USB_MODE=1` for `Serial` (fixed). Compiling is not running: see 10.
- [x] 10. First run on a board (O1): **done on a classic ESP32 by the owner, 2026-12-13**: flashed, web UI, strip output and a YAACC server driving it work. Still to do: measure the handshake time and the free heap, a long strip, the captive portal on phones, the S3 and C3 chips.
- [ ] 11. Pairing (O2).
- [ ] 12. The device dialing a server (O4); RGBW strips (O5).
- [x] 13. License: GPL 3 (D11).
- [x] 16. The preview of the web UI is drawn before the gamma curve of the strip (D14); tests first.
- [x] 15. Disco effect (owner, 2026-12-12, after the first run: the spectrum bars were mostly dark and flashed nearly white): mode `disco`, tests first, see D13. Not seen on a strip yet.
- [ ] 14. *Idea, not decided:* classic ESP32 (WROOM-32) review and the pin check, see `wroom32.md` (owner, 2026-12-08: not needed at the moment).
- [x] 17. ESP32-C3 Super Mini (owner, 2026-12-25: the board is on hand, only the visualizer is wanted): environment `esp32-c3-supermini` (CI matrix), `lib/viz_core/src/board.h` with the pins per chip
  (strip default GPIO 4, BOOT button GPIO 9 on the C3; the generic `esp32-c3` had GPIO 16 and GPIO 0, wrong for a C3: 12 to 17 are the flash, BOOT is 9), tests first (host tests for the
  classic pins, a second test program built with `-DVIZ_CHIP_ESP32C3`; six mutants of `board.h` killed), page and wiring diagram `docs/esp32-c3-supermini.md`. **First run 2026-12-25**: the firmware runs stable, the setup network was not visible at the default transmit power (D17: 8.5 dBm to try). Still to do: first run
  (flash, captive portal, web UI, strip on GPIO 4, BOOT held 10 s, Wi-Fi stability, picture rate on one core, free heap) is still to do.
