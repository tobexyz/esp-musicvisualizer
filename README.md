# esp-musicvisualizer

An ESP32 that shows the music of a [Sendspin](https://www.sendspin-audio.com/) server on an RGB LED strip: a visualizer for Sendspin.

The device is a Sendspin **client with the `visualizer@v1` role** and nothing else. A server that has the role (the
[YAACC](https://github.com/tobexyz/yaacc-code) Sendspin server does, see its issue 356) analyses the audio it plays and sends the result to
the device: the loudness, a spectrum in bands, and the beats. The device draws that on the strip. It plays no sound and needs no microphone.

```
 music source ── Sendspin server ──(loudness, spectrum, beats, ahead of time)──► ESP32 ──► WS2812 strip
                  (YAACC, ...)        encrypted WebSocket, port 8928
```

* **Set up from a phone**: without a Wi-Fi network the device opens its own network (`MusicViz-XXXX`) with a captive portal; the phone opens the
  setup page by itself.
* **Everything is set in the web UI** of the device: Wi-Fi, the strip (LED count, pin, colour order), the effect, the colours, the
  sensitivity, the name, a password for the UI, firmware update.
* **The picture follows the music in time**: the server sends the data ahead and the device shows each frame at the moment it belongs to
  (the clock of the server is estimated like the specification asks), so the strip is in step with the speakers.

> **Status.** The protocol and the picture are tested on a computer, including against the real YAACC server. The firmware **runs on a real board**: it
> was built, flashed and used on a classic ESP32 (`esp32dev`, a WROOM-32 module) with a strip of 100 LEDs; the captive portal and the web UI work, and a YAACC server drives it. The ESP32-S3, the ESP32-C3
> and the **ESP32-C3 Super Mini** ([docs/esp32-c3-supermini.md](docs/esp32-c3-supermini.md), with its wiring) are built by the CI but have not been run on a board yet.

## What you need

* an ESP32 board (ESP32 DevKit, ESP32-S3, ESP32-C3 or the ESP32-C3 Super Mini);
* a WS2812B / WS2812 / SK6812 (RGB) strip, 5 V;
* a 5 V power supply for the strip (up to 60 mA per LED at full white: 60 LEDs 3.6 A; the default brightness is much lower, see [docs/wiring.md](docs/wiring.md));
* recommended: a 300 to 500 Ω resistor in the data line and a 1000 µF capacitor across the supply of the strip; a 3.3 V to 5 V level shifter
  (74HCT125) if the strip is flaky with the 3.3 V of the board.

**Wiring** (details, pins and the limit of the LED count in [docs/wiring.md](docs/wiring.md)):

![Wiring of a WS2812 strip to an ESP32](docs/wiring.svg)

Strip `DIN` through 330 Ω to GPIO 16 (the default; GPIO 4 on the ESP32-C3, see [the Super Mini page](docs/esp32-c3-supermini.md); set the pin in the UI), strip `GND` to the supply **and** to `GND` of the board, strip `5V` to
the supply, a 1000 µF capacitor across the strip's supply. **LEDs: 1 to 1000 are accepted; plan for up to 300 on a first start** (power, 60 mA
per LED at full white; 60 pictures a second up to about 500 LEDs, 30 at 1000).

## Build and flash

```
pip install platformio
pio run -e esp32dev -t upload          # ESP32 DevKit; use esp32-s3, esp32-c3 or esp32-c3-supermini for those boards
pio device monitor
```

The monitor shows a status line every 5 seconds and, while music plays, a line `viz: ...` with what the device really gets and shows: sets of data per second, onsets (beats) per
second and how strong the strongest one was, the range of the strongest band, the loudness, and how bright the LEDs are on average (and for how much of the time nearly full), how many frames arrive per second, and whether the clock is
synchronised and the server says that music plays (frames without playback or from before the clock is synchronised are ignored). It tells why a picture looks slow or
lifeless.

A board that is not connected to a computer has the same lines in the web UI: the **Log** tab shows the newest lines since the start (about 24 KB; the status line only once a
minute there), also the messages of the system such as Wi-Fi errors, and has a **Copy all** button. The log is kept in memory; a restart empties it (the first lines of the new
run say why the device restarted).

The CI of this repository builds all four and attaches `firmware.bin`; a firmware that is already running can be updated in the web UI
(*System*, *Update*).

**`ModuleNotFoundError: No module named 'intelhex'` while building the bootloader.** This is the PlatformIO installation on your computer, not the
firmware: the `esptool` that PlatformIO uses needs the Python module `intelhex`, and the Python environment of PlatformIO lacks it. Install it there
and build again (`pio system info` shows which Python PlatformIO uses; on Linux it is normally `~/.platformio/penv`):

```
~/.platformio/penv/bin/python -m pip install intelhex
```

If other modules are missing as well, `pio upgrade` and `pio pkg update -g` update PlatformIO and its packages; deleting `~/.platformio/penv` makes
PlatformIO create a fresh Python environment (the platforms and packages in `~/.platformio` are kept).

## First start

1. Power the device. It looks for the Wi-Fi network that was stored; there is none the first time.
2. On your phone join the open network **`MusicViz-XXXX`**. The setup page opens by itself (the captive portal); if it does not, open `http://192.168.4.1`.
3. *Wi-Fi*: scan, pick your network, enter its password, *Save and restart*.
4. The device joins your network and is announced with mDNS: `http://music-visualizer.local` (the name follows the device name in the UI).
   If it cannot join within 20 seconds it opens its own network again; if the network is lost for two minutes it does the same.

*Strip & colors* has the strip (number of LEDs, pin, colour order: if red and green are swapped choose `RGB`, if the colours are wrong try
the others; *Test* lights the whole strip red, green or blue for three seconds) and the picture: three effects (*Spectrum bars*, *Level
meter*, *Pulse*), six palettes, sensitivity, smoothing, a flash on beats, the bass in the middle, the direction, and what the strip shows
when no music plays. Changes act at once. The preview of the strip on the status page shows what the device sends to the LEDs.

If you lose the web password or the network, hold the **BOOT** button for 10 seconds: the settings and the Wi-Fi network are erased and the
device starts the setup again.

## Using it with a server

The device is announced as `_sendspin._tcp` (port 8928, path `/sendspin`) and waits for a server to connect to it, as Sendspin players do.

* **YAACC** (Android): *Settings > Sendspin* must be on (searching) and the *Allow unpaired players* switch must be on for a player that is not
  paired (see below). The device appears in the receiver list; the visualizer data flows while music plays to a Sendspin group of the app
  ("Play on…"). The Sendspin server of YAACC with the visualizer role is in the branch of issue 356 (`feat/issue356`).
* **Other servers**: any server that implements the `visualizer@v1` role of the Sendspin specification can use the device. A server that
  does not has nothing to send, and the strip shows the idle picture.

The device is **not paired**: it uses the *unpaired access* of the protocol (the connection is encrypted, but nobody proves who the server
is, so any device on your network could drive the strip. It can show nothing but light). *System > Allow any server* switches that off: a
server then gets `pairing_required` and the device does nothing until pairing is implemented (see *Limits*).

## Settings

| Setting | Range | Meaning |
|---|---|---|
| LEDs | 1 to 1000 | length of the strip (see [docs/wiring.md](docs/wiring.md) for the limits) |
| Data pin | GPIO 0 to 39 | output pin of the strip |
| Colour order | GRB, RGB, RBG, GBR, BRG, BGR | order of the colour bytes of the strip (WS2812B: GRB) |
| Brightness | 1 to 255 | overall brightness (with a gamma correction) |
| Effect | spectrum, vu, pulse, disco | bars of the spectrum along the strip / level meter / the whole strip pulses / **disco**: colours of the palette along the whole strip that drift with the loudness and jump on a beat, every LED as bright as its band (automatic gain, the high bands lifted); no white flash |
| Colours | rainbow, fire, ocean, forest, green to red, one colour | palette along the strip; *Hue* picks the one colour |
| Sensitivity | 10 to 400 % | gain on the data of the server (the noise floor of -53 dB is cut off) |
| Smoothing | 0 to 100 | how slowly bars fall |
| Flash on beats | on/off | brightens the strip on the beats the server detects. The server reports every rise of the energy of 2 dB or more with a strength from 1 to 255; in loud music most are weak (a tenth of the scale or less), so the strength is stretched: a quarter of the scale and more flashes fully, a weak one still clearly, and below about 3% (noise) not at all |
| Bass in the middle | on/off | the spectrum is mirrored around the middle |
| Reverse direction | on/off | the strip is mounted the other way round |
| Without music | dim, rainbow, off | the idle picture. It is shown too when the server's data stops for more than 1.5 seconds (the server is busy, or the music is paused): the strip does not hold the last picture. The Log tab says when that happens and when the data is back |
| Updates per second | 10 to 50 | what the device asks the server for (the server may send fewer) |
| Spectrum bands | 8 to 64 | the number of bands asked for. A strip with fewer LEDs than bands shows the loudest band of each LED's part of the strip (an 8-LED strip with 32 bands: each LED takes four bands); a longer strip blends between two bands |
| Name | | the name for the network, mDNS and the server's list |
| Allow any server | on/off | the unpaired access, on by default |
| Web password | | HTTP basic authentication, user `admin`; none by default |

The web UI has no TLS: a password on your own network keeps out the curious, not an attacker who listens to the traffic.

## Wi-Fi: several access points

With several access points of the same network name the device joins the strongest one. While it is connected with a weak signal (below -65 dBm) it looks once a
minute for another access point of the network that is at least 8 dB stronger and moves to it; it never moves while music is playing, because a move cuts the connection
for a second or two. The web UI shows which access point the device is on.

## How it works

The Sendspin protocol is the library [esp-sendspin-core](https://github.com/tobexyz/esp-sendspin-core) (a separate repository, shared with the
[esp-speaker](https://github.com/tobexyz/esp-speaker); PlatformIO fetches it, see `platformio.ini`). It is plain C++17 with no Arduino or ESP-IDF includes and has its
own tests (crypto against Python references, Noise interoperability, the session, the roles):

| Part of the library | |
|---|---|
| `hash`, `curve25519`, `chachapoly`, `sp_base64` | SHA-1/256, HMAC, HKDF, X25519, ChaCha20-Poly1305, base64 |
| `noise` | `Noise_KKpsk2_25519_ChaChaPoly_SHA256`, the responder side |
| `ws` | the server side of RFC 6455 (handshake, framing); refuses an `Origin` header as the protocol demands |
| `json` | a strict, bounded JSON reader and writer with exact 64-bit integers |
| `session` | the client: `client/init`, the Noise handshake, `client/hello`, `server/activate`, `client/state`, the clock bursts, `stream/*`, fragments; the roles are plug-ins |
| `role_visualizer`, `visualizer` | the visualizer role: frames (types 16 to 20), ordering, the buffer, the fade of a peak |
| `clock` | the estimate of the server's clock |

What is specific to the visualizer is in `lib/viz_core` (plain C++17, tested here): `settings` (the settings with their validation) and `leds` (the picture).

`src/` is the Arduino glue: `wifi_manager` (station, access point, captive portal DNS), `web_server` + `web_page.h` (the UI and its JSON API),
`sendspin_server` (the listener and the socket loop), `led_output` (the task that drives the strip with Adafruit NeoPixel), `store` (NVS),
`state` (what the tasks share).

Tasks: the Arduino `loop()` (core 1) serves the web UI and the Wi-Fi; the LED task (core 1, 60 pictures a second); the Sendspin task (core 0,
12 KB of stack). The handshake takes about half a second of CPU (five X25519 operations); the strip keeps running during it.

### Protocol notes

* The server is always the Noise initiator; this device is the responder. It has no PSK, so it answers every connection under the
  **Sentinel PSK**, which makes the session *unpaired* (the specification calls this the transition for devices that cannot be paired).
* The identity of the device is a Curve25519 key made from the hardware random number generator on the first start and kept in flash
  (`client_id` is its public key). It never leaves the device.
* A server that has no `visualizer` data for the device sends nothing; the device sends `client/time` bursts (8 messages every 3 seconds) while
  the role is active and closes the connection after 20 seconds without a word from the server.
* Data is shown only while the server declares the `playback` activity and the role is active; the specification asks the same.

### Limits

* **No pairing.** Pairing PSK, long-term PSK, and pairing with a code are not implemented (the device answers `method_not_supported`).
  A server that insists on a paired client cannot use the device.
* **One server at a time**; a second connection is closed at once.
* **No audio, no beat tracking on the device**: all the analysis is the server's; `beat` frames are not used (the `peak` type is).
* The unencrypted older wire of Sendspin is not supported.
* Run on a classic ESP32 only; the ESP32-S3 and ESP32-C3 builds are untested on a board (see the status above). Not measured yet: the time of the handshake, the
  free memory with a long strip.

## Tests

```
cmake -S . -B build && cmake --build build -j
ctest --test-dir build --output-on-failure      # the tests of the settings and the picture
```

The library esp-sendspin-core is taken from a folder `../esp-sendspin-core` if there is one, else from GitHub (`-DESP_SENDSPIN_CORE_DIR=...` names a checkout). Its own tests
(crypto, Noise, session, roles) run in its repository.
`build/esp_sim <port>` runs the client (session, renderer) on a computer on a TCP socket; it is the partner of the check against a real server:
start it, point a Sendspin server at `127.0.0.1:<port>` and watch the `STATUS` lines.

## Trademarks

Sendspin is a trademark of the Open Home Foundation. This project is independent: it is not affiliated with, endorsed by or certified by the Open Home Foundation. It implements the open
Sendspin protocol and names it to say what it is compatible with (see the [trademark policy](https://github.com/Sendspin/spec/blob/main/TRADEMARKS.md)); the identifiers of the protocol such as the
mDNS type `_sendspin._tcp` are part of the protocol. ESP32 is a trademark of Espressif Systems, Arduino of its owner, Adafruit and NeoPixel of Adafruit Industries, Wi-Fi of the Wi-Fi Alliance. All other names are the property of their owners.

The libraries that the firmware contains and their licenses are in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## License

GNU General Public License, version 3 (see `LICENSE`), like [YAACC](https://github.com/tobexyz/yaacc-code).

Third-party parts: the X25519 and Poly1305 code follows the public domain TweetNaCl; the firmware is built with the Arduino core for the ESP32
(LGPL 2.1) on ESP-IDF (Apache 2.0) and the Adafruit NeoPixel library (LGPL 3.0); the tests use the Python packages `cryptography` and
`noiseprotocol` (not shipped).
