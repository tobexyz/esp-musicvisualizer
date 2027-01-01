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

A board that is not connected to a computer has the same lines in the web UI: the **Log** card of the *Status* tab shows the newest 40 lines since the start (the status line only once a
minute there), also the messages of the kit such as Wi-Fi moves. The log is kept in memory; a restart empties it (the first lines of the new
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

**The libraries.** The firmware is built from three libraries (the layers are described in [esp-sendspin-device](https://github.com/tobexyz/esp-sendspin-device)): the protocol
[esp-sendspin-core](https://github.com/tobexyz/esp-sendspin-core); what every firmware needs (Wi-Fi with the setup portal and roaming, the web server and its page, the store, the log)
[esp-device-kit](https://github.com/tobexyz/esp-device-kit), built here without audio (`-DKIT_NO_AUDIO`); and what a Sendspin device needs (its identity, the pairing and its card on the
System tab) [esp-sendspin-device](https://github.com/tobexyz/esp-sendspin-device). The platform is pioarduino (Arduino core 3), as for the other firmwares that use the kit.
The stored settings, the network, the key and the pairings stay: the store namespace is still `musicviz`.
**Updating a device that runs the older firmware:** the ESP32 and the ESP32-C3 need a bigger app partition now (the table `min_spiffs.csv`, two slots of 1.9 MB), and the table is only written over USB: flash these two once with `pio run -e esp32dev -t upload` (or `esp32-c3`); the settings stay (they are in another partition). The ESP32-S3 keeps its table, so the page update works there.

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

By default the device uses the *unpaired access* of the protocol: the connection is encrypted, but nobody proves who the server is, so any device on your network could drive the strip
(it can show nothing but light). To let only your server drive it, **pair** it, then switch *System > Allow any server* off:

1. *System* tab, **Pairing** card: copy the **token** (`SP:0...`).
2. Enter it at the server (YAACC: *Settings > Sendspin*, paired devices, add; or any server that supports the pairing PSK method).
3. The *Status* tab shows *Session: paired (long-term key)*. The device keeps up to 8 pairings; **Unpair** on the card removes one, which also ends that connection.

The token is a secret of the device; **New token** replaces it and does not unpair the servers that are paired. A factory reset erases the pairings and keeps the token.

**Pairing with the code instead.** The Pairing card also shows a **pairing code** (8 digits, made on the first start, kept by a factory reset; **New code** replaces it) and the state of the **pairing window**.
Hold the **BOOT button for two seconds** (the window is open for five minutes; holding again closes it), choose the *static pairing code* at the server and type the digits. Server and device prove to each
other that they know the code (CPace, nothing of it is sent), then agree on the long-term PSK. Five wrong codes use the window up. While a server waits for the window, the Status tab says so.
Anyone who sees the code can pair while the window is open, so open it only when you pair. On the ESP32-C3 the BOOT button is GPIO 9 (it was GPIO 0 for the 10 second reset on every chip, which is not a button on that board).

* Data is shown only while the server declares the `playback` activity and the role is active; the specification asks the same.

### Limits

* **The dynamic pairing code** (the device tells a new code each time, on a display or by voice) is not implemented: this device has no display. The token and the static code are.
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
