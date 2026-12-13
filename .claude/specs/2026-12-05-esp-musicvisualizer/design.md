# Design: esp-musicvisualizer

## Layout
```
lib/viz_core/src        plain C++17, no Arduino/IDF includes (host-tested): the settings and the picture. The Sendspin protocol is the library esp-sendspin-core (own repository)
  hash, curve25519, chachapoly, base64   primitives, written here (no library): SHA-1 (WebSocket), SHA-256, HMAC, Noise HKDF, X25519 (TweetNaCl style),
                                         ChaCha20-Poly1305, base64/base64url
  noise      Noise_KKpsk2_25519_ChaChaPoly_SHA256, responder, and the transport mode (implicit 64 bit counters)
  ws         RFC 6455 server side: handshake (403 for an Origin header, 404 for another path), frames, fragmentation, limits
  json       strict reader (depth, UTF-8, exact int64) and writer
  session    the client: opening exchange, Noise, hello, activation, state, clock bursts, stream/*, fragments, idle limits
  visualizer VizRequest/VizConfig, the frames of types 16..20, ordering, bounds, the peak fade
  clock      the estimate of the server clock
  settings   the settings and their validation (one JSON text), what to ask of the server
  leds       the picture (spectrum, vu, pulse), palettes, smoothing, flash, gamma
src/        Arduino glue (ESP32): store (NVS), state (shared, mutexes), led_output (task, Adafruit NeoPixel), sendspin_server (listener, socket loop),
            wifi_manager (station, access point, captive DNS, mDNS), web_server + web_page.h (UI and JSON API), main
test/       C++ tests of the settings and the picture (own tiny harness, CMake); the tests of the protocol are in esp-sendspin-core
tools/      esp_sim (the client on a TCP socket); noise_cli and the interop test are in esp-sendspin-core
```

## The protocol as implemented
1. The server connects to `ws://<device>:8928/sendspin` (announced `_sendspin._tcp`, TXT `path`, `name`). The device answers the upgrade (no
   `Origin` allowed, only that path, key and version checked) and **sends `client/init`** (`client_id` = base64url of its public key, `version` 1,
   `suite` `25519_ChaChaPoly_SHA256`) as a text message.
2. `server/init` (text; `server_id` = the server's static key, `version` 1) then `noise/handshake` with message 1 (text, base64url). The prologue is
   the exact bytes of `client/init` followed by the exact bytes of `server/init`. The device is the **responder**: it reads message 1 (`e, es, ss`),
   checks the payload (`psk_id` of 43 characters, `psk_category` `sn`/`pr`/`lt`), and answers message 2 (`e, ee, se, psk`, payload `{}`) under the
   **Sentinel PSK** whatever PSK was named (it holds none; the server learns of the mismatch). Then every WebSocket message is a binary Noise
   transport message whose plaintext is a message id byte and a body (0 JSON, 1 fragment, 16..20 visualizer data).
3. `server/hello` (name) -> `client/hello`: `supported_roles ["visualizer@v1"]`, `visualizer@v1_support {buffer_capacity}` (24 KiB),
   `supported_pair_methods {pairing_psk}`, `unpaired_access {enabled}`, `device_info`.
4. `server/activate {activities, active_roles?}`. Activities other than `playback`/`pairing` -> `client/goodbye unauthorized`, close. `pairing` ->
   `pair/abort method_not_supported`. `playback` with unpaired access off -> `client/goodbye pairing_required`, close. The role is active if
   `active_roles` is absent or names it; **data is shown only with the role active and `playback` declared** (the specification, and what the YAACC
   player does). When the role becomes active the device sends `client/state {available, visualizer {types, rate_max, spectrum {n_disp_bins,
   scale mel, f_min 40, f_max 16000}}}` once (the server must not stream before it) and starts the clock bursts.
5. Clock: bursts of 8 `client/time` (one after the answer to the last), every 3 s, 2 s timeout; per burst the sample with the shortest round trip
   gives the offset; bursts are smoothed (a quarter of the difference; a jump of more than 0.5 s is followed at once).
6. `stream/start` with a `visualizer` object (types subset, `rate_max`, `spectrum` echo; more than 256 bins or an unknown scale is a protocol error),
   `stream/clear` (roles, `from_timestamp`), `stream/end` (roles). A binary visualizer message shorter than 9 bytes (with its type byte) closes the
   connection. A frame whose time has passed on arrival is dropped; frames are kept ordered by time; at most 256 frames and 4096 spectrum values are
   kept (the far ones go); a frame is shown when its time has come (`VizStream::view`).
7. Closing: a `noise/handshake` in transport mode (a re-handshake: only needed for pairing) closes; a text message after the handshake, a message that
   does not verify (a repeated one included), a broken fragment sequence, 30 s without finishing the handshake, 20 s without a word from the server
   while the role is active all close. Fragments larger than 16 KiB are skipped without breaking the sequence.

## The picture (`leds`)
- Level of a value: `((v/65535) - 0.12) / 0.88 * gain`, clamped (a floor of about -53 dB; the data is 0 at -60 dB and 65535 at 0 dB).
- **Spectrum**: every LED takes the interpolated band at its place on the strip (the bass in the middle with *mirror*); a bar rises at once and
  falls by a factor per picture (`0.5 + smoothing*0.48`, time based); the colour is the palette at the place of the LED.
- **VU**: as many LEDs as the loudness says (the last one partly), a peak-hold LED that falls after 0.6 s.
- **Pulse**: the whole strip in a palette colour, brightness `loudness^1.4`.
- A peak (the server's onset, fading over 250 ms) lightens the strip towards white. Brightness is applied last, with a gamma of 2.2.
- **Idle** (no stream): dim breathing glow of the palette, a slow rainbow, or off. A stream without a first frame shows black.
- What is asked of the server follows the effect: `loudness` always, `spectrum` for the spectrum effect, `peak` for the flash or the pulse.

## Web UI and API (port 80)
One embedded page (no external resources: it must work on the setup network), JSON API:

| Route | |
|---|---|
| `GET /` | the page |
| `GET /api/status` | firmware, name, uptime, memory, Wi-Fi (ssid, ap, ip, rssi, host, mac), Sendspin (state, server, role, playback, clock, frames, last close, client id), strip |
| `GET`/`POST /api/settings` | the settings (without the password; `webPasswordSet`); a partial patch, validated, nothing changes if one member is wrong |
| `GET /api/wifi/scan` | `{scanning}` or `{networks}` (an asynchronous scan, polled) |
| `POST /api/wifi` | `{ssid, password}` (SSID 1..32 bytes, password empty or 8..63), stored, then a restart |
| `GET /api/preview` | `{n, hex}` what is sent to the LEDs (5 times a second) |
| `POST /api/test` | `{r,g,b}` the whole strip for 3 s |
| `POST /api/reboot`, `/api/reset`, `/api/update` | restart, factory reset (settings and Wi-Fi), firmware upload (`Update`) |

Authentication: HTTP basic, user `admin`, only if a password is set (empty by default). The BOOT button held 10 s erases the settings and the Wi-Fi network.

## Wi-Fi and the captive portal
- No stored network: open access point `MusicViz-XXXX` (last two bytes of the MAC) in AP+STA mode, a DNS server answering every name with the
  address of the access point, the page at `http://192.168.4.1`. The probes of Android, iOS, Windows and Firefox (`/generate_204`,
  `/hotspot-detect.html`, `/connecttest.txt`, ...) and every unknown path or host are redirected to the page, which makes the phone open it.
- A stored network that does not answer within 20 s opens the access point as well (the connection is still tried); a network lost for 2 minutes does
  too. When the station connects again for more than 5 s the access point is closed and mDNS is announced again on the network.
- After a change of the network the device restarts (simple and robust). mDNS: the host name from the device name, `_http._tcp` and `_sendspin._tcp`.

## Tasks and memory
`loop()` (core 1): Wi-Fi, DNS, web server, the BOOT button. LED task (core 1, 60 pictures a second, reads the picture under the session mutex).
Sendspin task (core 0, 12 KB stack): the listener (one connection at a time, a second is closed at once) and the socket loop. Shared state is behind
FreeRTOS mutexes (`state`); the session is used by the Sendspin task under the session mutex and read by the LED task under the same one. X25519 is
portable C (about 5 operations per handshake); its speed on the chip is not measured.

## Security notes
- The connection is encrypted but **unpaired**: the Sentinel PSK authenticates nobody, so any device on the network that speaks the protocol can drive
  the strip (and see the device id). The consequence is light; a switch (*Allow any server*) turns the unpaired access off.
- Inputs are bounded: HTTP request 4 KiB, WebSocket message 64 KiB, JSON 16 KiB and depth 10, 256 bins, frames and values bounded, strict base64.
- The web UI has no TLS; the password is basic authentication.
- The identity key comes from the hardware RNG and stays in NVS; it is not shown by the UI (only its public half as the device id).

## Strip limits (see docs/wiring.md)
Settings accept 1 to 1000 LEDs. Real limits: power (60 mA per LED at full white), voltage drop (feed both ends), refresh time (30 µs per LED + 300 µs:
about 500 LEDs for 60 pictures a second, 1000 for 30), memory (about 20 bytes per LED here plus the NeoPixel driver's transmit buffer; 1000 LEDs not
measured). Recommended: up to 300 on a first start. The web UI shows the full white current for the LED count. Open: measure the heap with 300, 500
and 1000 LEDs on a board (task 10).
