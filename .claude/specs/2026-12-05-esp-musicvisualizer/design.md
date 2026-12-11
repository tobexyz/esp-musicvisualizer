# Design: esp-musicvisualizer

## Overview

An ESP32-based Sendspin client with the `visualizer@v1` role that displays real-time music analysis on an RGB LED strip. The device operates as a pure client, connecting to a Sendspin server (such as YAACC) over an encrypted WebSocket, receiving spectrum and loudness data, and rendering it as animated light patterns perfectly synchronized with playback.

## System Architecture

```
┌─────────────────────────────────────────────────────────────────┐
│ Sendspin Server (YAACC, etc.)                                   │
│ [Audio Analysis: loudness, spectrum, beats]                     │
└────────────────────────────┬────────────────────────────────────┘
                             │
                             │ Encrypted WebSocket
                             │ port 8928, /sendspin
                             │ Noise_KKpsk2_25519_ChaChaPoly_SHA256
                             ▼
        ┌────────────────────────────────────────────┐
        │  ESP32 Sendspin Visualizer Client          │
        │                                            │
        │  ┌──────────────────────────────────────┐  │
        │  │ sendspin_core (plain C++17)          │  │
        │  │  • Crypto: SHA, X25519, ChaCha20    │  │
        │  │  • Noise KKpsk2 protocol            │  │
        │  │  • WebSocket (RFC 6455)             │  │
        │  │  • JSON parser/writer               │  │
        │  │  • Session management               │  │
        │  │  • Visualizer frame handling        │  │
        │  │  • Clock synchronization            │  │
        │  │  • Settings & picture rendering     │  │
        │  └──────────────────────────────────────┘  │
        │                                            │
        │  ┌──────────────────────────────────────┐  │
        │  │ Arduino Glue (ESP32-specific)        │  │
        │  │  • WiFi Manager + Captive Portal    │  │
        │  │  • Web UI & JSON API                │  │
        │  │  • NVS Storage                      │  │
        │  │  • FreeRTOS Tasks (Sendspin, LEDs)  │  │
        │  │  • LED Output (Adafruit NeoPixel)   │  │
        │  └──────────────────────────────────────┘  │
        └────────────────────┬───────────────────────┘
                             │
                             ▼
        ┌────────────────────────────────────────────┐
        │  WS2812B / SK6812 RGB LED Strip            │
        │  (1-1000 LEDs, 5V, addressable)            │
        └────────────────────────────────────────────┘
```

## Code Layout

```
lib/sendspin_core/src/   Plain C++17, no Arduino/ESP-IDF dependencies (host-testable)
├── Cryptography (no external libs)
│   ├── hash.{h,cpp}         SHA-1 (WebSocket), SHA-256, HMAC, HKDF
│   ├── curve25519.{h,cpp}   X25519 key agreement (TweetNaCl portable C)
│   ├── chachapoly.{h,cpp}   ChaCha20-Poly1305 AEAD cipher
│   └── base64.{h,cpp}       Base64 and base64url encoding/decoding
├── Protocol
│   ├── noise.{h,cpp}        Noise_KKpsk2_25519_ChaChaPoly_SHA256 (responder)
│   ├── ws.{h,cpp}           WebSocket server (RFC 6455)
│   ├── json.{h,cpp}         Strict JSON parser/writer (bounded, UTF-8)
│   └── session.{h,cpp}      Sendspin client session lifecycle
├── Application
│   ├── clock.{h,cpp}        Server clock estimation (round-trip based)
│   ├── visualizer.{h,cpp}   Visualizer frames (types 16-20), buffering, fade
│   ├── settings.{h,cpp}     Device settings, validation, server requests
│   └── leds.{h,cpp}         Picture rendering (spectrum, VU, pulse, palettes)

src/                         Arduino/ESP32 glue layer
├── main.cpp                 Setup and loop entry points
├── state.{h,cpp}            Shared state container with FreeRTOS mutexes
├── store.{h,cpp}            NVS (flash) persistent storage
├── wifi_manager.{h,cpp}     WiFi station/AP mode, captive portal DNS, mDNS
├── web_server.{h,cpp}       HTTP server on port 80
├── web_page.h               Embedded single-page UI (no external resources)
├── sendspin_server.{h,cpp}  TCP listener (port 8928) and socket loop
├── led_output.{h,cpp}       FreeRTOS task driving LED strip at 60 fps
└── ...

test/                        C++ unit tests with custom harness
├── main.cpp                 Test runner
├── test_*.cpp               Individual test suites
├── fake_server.h            Mock Sendspin server (Noise initiator)
├── vectors.inc              Generated crypto test vectors
├── gen_vectors.py           Python script to generate vectors
└── check.h                  Custom assertion macros

tools/                       Development utilities
├── noise_cli.cpp            Command-line Noise protocol tester
├── noise_interop.py         Interoperability tests with Python noiseprotocol
└── esp_sim.cpp              Standalone client on TCP socket (for real server testing)
```

## Module Responsibilities

### Core Protocol Modules (lib/sendspin_core/src)

| Module | Responsibility | Tests |
|--------|---|---|
| `hash`, `curve25519`, `chachapoly`, `base64` | Cryptographic primitives | Vectors against Python `hashlib`, `cryptography`; RFC test vectors |
| `noise` | Noise KKpsk2 handshake (responder only); transport mode | Interop with `noiseprotocol` Python package; tampering detection |
| `ws` | WebSocket server handshake & framing (RFC 6455) | Handshake validation; fragmentation; origin rejection |
| `json` | Bounded JSON parsing and generation | Malformed JSON; depth limits; UTF-8; integer precision |
| `session` | Opening exchange → Noise → hello → activation → state → clock → stream | Full lifecycle with fake server; every error case |
| `visualizer` | Frame types 16-20; buffering; ordering; peak fade | Bounds checking; ordering; memory limits |
| `clock` | Estimate server clock from round-trip samples | Smoothing; jump handling |
| `settings` | Device settings schema; validation; request generation | Schema compliance; bounds; type validation |
| `leds` | Picture computation (spectrum, VU, pulse, palettes, gamma) | Rendering correctness; palette interpolation |

### Arduino Glue Modules (src)

| Module | Responsibility | Multi-threaded |
|--------|---|---|
| `state` | Shared session, settings, picture state; FreeRTOS mutexes | Yes (3 tasks) |
| `store` | NVS read/write; device key generation on first boot | No (called from setup) |
| `wifi_manager` | WiFi connect/disconnect; AP mode with captive DNS; mDNS | Yes (WiFi events) |
| `web_server` | HTTP on port 80; serves embedded page and JSON API | Yes (from loop) |
| `sendspin_server` | TCP listener on 8928; Noise handshake; socket loop | Yes (dedicated core 0) |
| `led_output` | 60 fps LED task; reads state under mutex; Adafruit NeoPixel | Yes (core 1) |
| `main` | Setup and loop; delegates to subsystems | - |

## Concurrency Model

**Three FreeRTOS tasks run concurrently:**

1. **Main loop (core 1)**: WiFi events, DNS, web server, BOOT button monitoring → calls `loop()` in main.cpp
2. **Sendspin task (core 0)**: TCP listener, Noise handshake, session state machine, clock updates
3. **LED task (core 1)**: Renders picture at 60 Hz, reads state under `session_mutex`

**Synchronization:**
- `session_mutex`: Protects the session and visualizer state; held briefly by both Sendspin and LED tasks
- `settings_mutex`: Protects device settings; held briefly during web API calls
- No mutex in hot paths: LED rendering reads a snapshot of spectrum and loudness

## Protocol Sequence (Happy Path)

```
Device (Responder)              Server (Initiator)
     │                                │
     │  TCP connect to :8928          │
     │◄───────────────────────────────│
     │                                │
     │  WebSocket upgrade             │
     │◄───────────────────────────────│
     │  (validate Origin, path, key)  │
     │                                │
     │  client/init (text)            │
     ├───────────────────────────────►│
     │  {version, suite, client_id}   │
     │                                │
     │                               server/init (text)
     │◄───────────────────────────────┤
     │  {version, server_id}          │
     │                                │
     │  noise/handshake msg1 (text)   │
     │  base64url(e, es, ss)          │
     │◄───────────────────────────────┤
     │                                │
     │  noise/handshake msg2 (text)   │
     │  base64url(e, ee, se, psk)     │
     ├───────────────────────────────►│
     │                                │
     │ ══════ Encrypted Transport ════│
     │                                │
     │  server/hello (JSON)           │
     │◄───────────────────────────────┤
     │  {name, roles, ...}            │
     │                                │
     │  client/hello (JSON)           │
     ├───────────────────────────────►│
     │  {supported_roles, ...}        │
     │                                │
     │  server/activate               │
     │◄───────────────────────────────┤
     │  {activities, active_roles}    │
     │                                │
     │  client/state (JSON)           │
     ├───────────────────────────────►│
     │  {visualizer request}          │
     │                                │
     │  [Start clock bursts: 8× client/time / 3s]
     │
     │  stream/start (JSON)           │
     │◄───────────────────────────────┤
     │  {visualizer config}           │
     │                                │
     │  [Binary frames type 16-20]    │
     │◄───────────────────────────────┤
     │  (encrypted, with timestamps)  │
```

## Settings & Storage

**Device Settings (JSON in NVS):**
```json
{
  "deviceName": "MusicViz",
  "ledCount": 60,
  "ledPin": 16,
  "colorOrder": "GRB",
  "brightness": 200,
  "effect": "spectrum",
  "palette": "rainbow",
  "sensitivity": 100,
  "smoothing": 50,
  "flashOnBeats": true,
  "bassInMiddle": true,
  "reverseDirection": false,
  "idleMode": "dim",
  "updatesPerSecond": 30,
  "spectrumBands": 32,
  "allowAnyServer": true,
  "webPasswordSet": false
}
```

**Persistent across reboots:**
- Device settings (above)
- WiFi SSID and password (via WiFi manager)
- Device identity key (Curve25519 keypair, generated on first boot)

**Reset on factory reset (BOOT button 10 s):**
- All settings → defaults
- WiFi network forgotten → triggers captive portal

## Web UI & HTTP API (port 80)

**Single embedded page** (no external resources, works on captive portal):

| Route | Method | Purpose |
|-------|--------|---------|
| `/` | GET | Serve embedded HTML+CSS+JS page |
| `/api/status` | GET | Device state, WiFi, Sendspin connection, strip preview |
| `/api/settings` | GET, POST | Read/write device settings (partial patches allowed) |
| `/api/wifi/scan` | GET | WiFi network scan (async, polled) |
| `/api/wifi` | POST | Connect to WiFi (SSID, password) |
| `/api/preview` | GET | 5 Hz strip preview (n LEDs, hex colors) |
| `/api/test` | POST | Test strip with solid color (3 s) |
| `/api/reboot` | POST | Restart device |
| `/api/reset` | POST | Factory reset (settings, WiFi) |
| `/api/update` | POST | Firmware upload |

**Authentication:** HTTP Basic Auth (user: `admin`) if password is set; none by default.

## WiFi & Captive Portal

**Two operating modes:**

1. **Station Mode (Primary)**
   - Device connects to stored WiFi network
   - Announces itself via mDNS (e.g., `music-visualizer.local`)
   - Hosts web UI on port 80

2. **Access Point Mode (Fallback / Setup)**
   - Triggered if: no WiFi stored, connection fails within 20s, or connection lost >2min
   - Opens own network: `MusicViz-XXXX` (last two MAC bytes)
   - Captive portal redirects all DNS to device IP (192.168.4.1)
   - Serves web UI with WiFi setup form
   - Transitions back to station mode once WiFi is configured and stable (5+ s)

**Captive Portal Probes Handled:**
- Android: `/generate_204`, `/connecttest.txt`
- iOS: `/hotspot-detect.html`
- Windows: `/connecttest.txt`, `/ncsi.txt`
- Generic fallback: redirect all unknown paths to home page

## LED Output & Picture Rendering

**Three visual effects:**

1. **Spectrum** (default for music)
   - Each LED shows interpolated value from spectrum band at its position
   - Bass in middle: spectrum mirrored around center LED
   - Bar rises instantly, falls gradually (smoothing parameter)
   - Color from palette at LED position
   - Peak flash brightens towards white

2. **VU Meter**
   - Number of illuminated LEDs proportional to loudness
   - Last LED partially lit for sub-LED resolution
   - Peak-hold LED (falls after 0.6 s)

3. **Pulse**
   - Entire strip pulses with loudness
   - Brightness ∝ loudness^1.4 (slight non-linearity)
   - Color from palette

**Common features:**
- Palettes: rainbow, fire, ocean, forest, green→red, single color
- Gamma correction (2.2) applied before sending to LEDs
- Idle behavior: dim breathing glow, slow rainbow, or off (no stream)
- Peak fade: 250 ms fade of beat-triggered brightening
- Smoothing: affects how fast bars fall (0-100%)
- Sensitivity/gain: multiplier on spectrum values (10-400%)

**Performance:**
- 60 fps refresh rate
- Up to ~500 LEDs at 60 fps, ~1000 at 30 fps (with margin)
- Real memory limit: ~20 bytes per LED + NeoPixel driver buffer

## Security Considerations

### Encryption & Authentication
- ✅ **Encrypted wire** via Noise protocol (ChaCha20-Poly1305)
- ⚠️ **Unpaired** (uses Sentinel PSK): no mutual authentication
  - Any device on the network can connect and drive the strip
  - Consequence: lights only; can be disabled via UI setting
- ✅ **Device identity** preserved in NVS (Curve25519 public key shown as device ID in UI)

### Input Validation
- HTTP requests: max 4 KiB
- WebSocket messages: max 64 KiB
- JSON payloads: max 16 KiB, depth ≤10
- Spectrum bins: max 256
- LED count: 1-1000
- Base64: strict validation

### Web UI Security
- ⚠️ **No TLS** (HTTP only; suitable for private WiFi only)
- ✅ **HTTP Basic Auth** when password is set
- ✅ **BOOT button + factory reset** for account recovery

## Memory & Stack Estimates

| Component | Size |
|-----------|------|
| sendspin_core (all modules, .o files) | ~200-250 KB |
| Arduino glue + libraries | ~100-150 KB |
| Adafruit NeoPixel library | ~30 KB |
| Firmware total (flash) | ~400-450 KB |
| Sendspin task stack | 12 KB |
| LED task stack | 4 KB |
| Heap (dynamic) | ~100-200 KB (varies with LED count) |
| **Total DRAM used** | ~300-400 KB |

**Free DRAM targets:**
- With 300 LEDs: ~50-100 KB free
- With 500 LEDs: ~20-50 KB free
- With 1000 LEDs: ~5-20 KB free (untested)

*(Measured values TBD after first board run)*

## Open Design Questions (Post-MVP)

- **O1**: Pairing support (Pairing PSK, long-term PSK, code-based pairing)
- **O2**: Device dialing outbound to a server address
- **O3**: RGBW strips and other LED types (APA102, etc.)
- **O4**: Beat frame handling (currently ignored)
- **O5**: Over-the-air updates from cloud vs local HTTP upload
- **O6**: Multiple simultaneous servers
- **O7**: Custom effects plugins or scripting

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
