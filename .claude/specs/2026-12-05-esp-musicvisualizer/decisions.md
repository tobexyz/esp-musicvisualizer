# Decisions: esp-musicvisualizer

Newest decision wins. **OPEN** entries need the owner.

## 2026-12-05 - first round (made while writing the first version; the owner was not asked)
- **D1 Own primitives, no crypto or WebSocket or JSON library.** SHA-256 and the rest are small, can be checked against independent implementations
  (Python `hashlib`, `cryptography`, the `noiseprotocol` package, RFC vectors), and make the whole protocol core compile and run on a computer without
  the ESP toolchain. The cost: the code is ours to maintain; X25519 in portable C is slower than mbedtls (not measured; the handshake runs once per
  connection in its own task). Switching a primitive to mbedtls later changes one file each.
- **D2 The server connects to the device** (listener on 8928, `_sendspin._tcp`), like a player. The device dialing a server (`_sendspin-server._tcp` or an
  address) is a later option; it needs the other direction of the same handshake and a setting.
- **D3 Unpaired only (Sentinel PSK); pairing is not implemented.** It covers the YAACC server (which admits unpaired clients with an approval on its
  side) and keeps the first version small. Servers that require a paired client cannot use the device until pairing exists (OPEN: Pairing PSK first,
  with the token shown in the web UI; code pairing after).
- **D4 Adafruit NeoPixel** for the output (runtime pin, count and colour order; RMT on the ESP32). FastLED needs compile-time pins; a plain RMT driver
  would be less code to depend on but more to write and test without a board.
- **D5 Host tests with CMake and a tiny harness, not PlatformIO `native`**: no download of Unity, one command, and the Python interop test runs
  beside it. PlatformIO builds only the firmware.
- **D6 Settings are one JSON text in NVS**, validated by the same code that validates the web UI's patches; a damaged value gives the defaults.
- **D7 The web UI is one embedded page** (no files system to upload, no external resources).
- **D8 The setup network is open.** It exists only while there is no usable network; a password would have to be printed or shown, which a
  device without a display cannot do. The BOOT button and the factory reset are the recovery.
- **D9 The client waits for the activation before it asks.** `client/state` with the visualizer object is sent when the role is activated (the
  server must not stream before it); clock bursts start with it. A device that is not activated stays quiet and is not closed for silence.
- **D10 The strip is the whole product**: the picture is computed on the device from the server's data (bands, loudness, peaks); nothing about the
  audio is analysed on the device.
- **D11 License: GNU GPL version 3** (owner, 2026-12-05, the same as YAACC). `LICENSE` is the text of the GPL; the third-party parts and their licenses are named in the README.
- **D12 The first version was pushed to `main` of the empty repository** at the owner's request to set it up; CI results are in `tasks.md`.
- **D13 The `disco` effect** (owner, 2026-12-12). First run with a YAACC server: the spectrum mode was mostly dark (the bands of music are 40 to 70 dB under full scale; the
  noise floor of -53 dB and the gamma of 2.2 leave almost nothing) and the flash on beats lightens towards white. Wanted: "a multi colour effect along the whole strip like a disco
  light based on the music". `Renderer::disco`: the colours of the palette run along the whole strip (ping-pong, no seam; *One colour* spans a range of hues around its hue) and drift
  with the loudness; a beat (only with *Flash on beats*) jumps the colours by 47 degrees and adds a short brightness kick, never white; every LED is as bright as its band relative to
  the loudest band of the last seconds (automatic gain, half life 3 s; the high bands lifted by up to 2.5 times because music is quieter there; a power of 0.7 lifts the low values);
  a glow of 10 % stays while there is sound, silence is dark; *Sensitivity* and *Smoothing* still apply; *Bass in the middle* mirrors it. The server is asked for the spectrum (and the
  beats if wanted). **Found on the way:** a level that stayed the same fell and jumped back on every other picture (`target > smooth ? target : smooth * fall`, also in the spectrum
  and in the loudness); it is `max(target, smooth * fall)` now (test `leds_a_steady_level_stays_steady_in_every_mode`). Not seen on a strip.
- **D14 The preview in the web UI is the picture before the gamma of the strip** (owner, 2026-12-13: "the strip display in the browser is too dark"). The renderer's output has the brightness
  and a gamma curve of 2.2 for the LEDs; a screen has its own gamma, so the corrected values were darkened twice. `Renderer::preview()` is the same picture after the brightness and before the
  gamma; the web UI draws that (a test picture, which is written to the strip as it is, is drawn as it is). Test `leds_the_preview_for_the_screen_is_the_picture_before_the_gamma_of_the_strip`.

## Open points
- **O1 Hardware.** Run on a real classic ESP32 (`esp32dev`, WROOM-32) by the owner on 2026-12-13: built, flashed, the captive portal, the web UI and a strip of 100 LEDs work and a YAACC
  server drives it (the first run also showed the dark spectrum picture, see D13, and a web preview that was far too dark, see D14). Not measured or not reported yet: the ESP32-S3 and
  ESP32-C3, the X25519 time, the memory with a long strip (1000 LEDs is accepted by the settings), mDNS announcements after the access point closes.
  The review for the classic ESP32 (WROOM-32), the pins that cannot work and the first-run checklist are in `wroom32.md` (idea, not implemented).
- **O2 Pairing** (D3).
- **O3 Other servers.** Music Assistant's use of the visualizer role is unknown; the device was tested only against the YAACC hub and the test server.
- **O4 The device dialing out** (D2).
- **O5 RGBW strips and other chips** (SK6812 RGBW, APA102): the settings know only three-colour 800 kHz strips.
- **O6 The beat type.** The device ignores `beat` (the YAACC server does not send it); a server that sends it could drive a pulse on the bar line.

## 2026-12-14: the protocol moved to esp-sendspin-core; the best access point

`lib/sendspin_core` (the protocol) is now the library esp-sendspin-core, a separate repository shared with esp-speaker (PlatformIO takes it from git, pinned to the tag `v1.0.0`). The visualizer is a role of its session (`VisualizerRole`); the settings and the renderer stay here, in `lib/viz_core`. The header `base64.h` is `sp_base64.h` in the library (it hid the
`base64.h` of the Arduino core). The Wi-Fi manager got what the speaker learned: at the connection the strongest access point of the network is taken, and a device with a weak signal moves to a clearly
stronger one of the same network (not while music plays). The tests of the protocol (crypto, Noise interoperability, session) are in the library's repository.

## 2026-12-25: ESP32-C3 Super Mini (owner has the board; the visualizer only, no player)

- **D15 The pins depend on the chip, by a build flag.** `lib/viz_core/src/viz_board.h` gives `VIZ_DEFAULT_LED_PIN` and `VIZ_BUTTON_PIN`; the environments of the C3 set `-DVIZ_CHIP_ESP32C3`.
  The flag is used and not `CONFIG_IDF_TARGET_ESP32C3`, because the tested core never includes `sdkconfig.h`, so the macro would be missing there and the default would silently be the classic one.
  Classic ESP32 and S3 keep GPIO 16 and GPIO 0 (existing devices are not affected: a stored pin stays). Reason: the C3 has no usable GPIO 16 (flash) and its BOOT button is GPIO 9;
  the first made the default strip pin wrong, the second made the 10 s factory reset impossible on every C3 board, including the generic `esp32-c3` environment.
- **D16 A separate environment for the Super Mini** (`extends = env:esp32-c3`): same chip, same board definition (`esp32-c3-devkitm-1`, known to build in the CI); its own name
  and firmware file, and a page of its own. A PlatformIO board definition of the Super Mini was not used: it could not be checked in the sandbox (no registry access).
- **O7 Wi-Fi power on Super Mini clones** (resolved by D17 as a try, to be confirmed). First run, 2026-12-25: the firmware ran stable (status line every 5 s, heap 194 KB, "setup network
  MusicViz-3608") but the owner did not see the network.
- **D17 Lower transmit power for the Super Mini only.** `VIZ_WIFI_TX_POWER=WIFI_POWER_8_5dBm` in the environment `esp32-c3-supermini`; the product hands it to the kit (`kit::Config::wifiTxPower`, esp-device-kit 0.3.0), whose `wifi_manager.cpp` applies it after every
  `WiFi.mode(...)`. Other boards keep the default. It is the usual cure for these clones, but a **hypothesis**: confirm that the network is visible with it, and then whether the range is enough.

