# Tasks: esp-musicvisualizer

Comprehensive task breakdown organized by development phase and component.

## Phase 1: Specification & Design (✅ COMPLETE)

- [x] **1. Requirements capture** (G1-G6)
  - Device spec, goals, constraints, acceptance criteria documented
  - Partner work identified (YAACC Sendspin server)
  - Non-goals clarified (pairing, other roles, outbound dialing)

- [x] **2. Architecture design** (Design document)
  - System diagram and dataflow
  - Module responsibilities defined
  - Concurrency model (3 FreeRTOS tasks)
  - Protocol sequences documented
  - Security considerations noted

- [x] **3. Decision record** (Decisions document)
  - D1: Own primitives (no external crypto libs)
  - D2: Device listens on 8928 (server connects in)
  - D3: Unpaired only (Sentinel PSK, no pairing)
  - D4-D12: Infrastructure, storage, licensing decisions

---

## Phase 2: Core Protocol & Crypto (✅ COMPLETE)

### Cryptographic Primitives (lib/sendspin_core/src)

- [x] **4. Hashing & authentication**
  - [x] SHA-1 (for WebSocket handshake)
  - [x] SHA-256 (for Noise, HKDF)
  - [x] HMAC-SHA-256
  - [x] HKDF key derivation (RFC 5869)
  - Tested against: Python `hashlib`, RFC vectors

- [x] **5. Key agreement**
  - [x] X25519 (Curve25519) implementation
  - [x] Portable C (TweetNaCl style)
  - [x] Fixed-time constant operations
  - Tested against: Python `cryptography`, RFC 7748 vectors

- [x] **6. Symmetric encryption**
  - [x] ChaCha20 stream cipher
  - [x] Poly1305 authenticator
  - [x] Combined AEAD (Authenticated Encryption with Associated Data)
  - [x] 16-byte authentication tags
  - Tested against: Python `cryptography`, RFC 7539 vectors

- [x] **7. Encoding**
  - [x] Base64 (standard)
  - [x] Base64url (URL-safe, no padding in protocol)
  - [x] Strict validation (reject invalid input)

### Protocol Implementation

- [x] **8. Noise KKpsk2 protocol**
  - [x] Responder-side implementation only
  - [x] Message 1: `e, es, ss` (server initiates, device responds)
  - [x] Message 2: `e, ee, se, psk` (device sends second message)
  - [x] Prologue: concatenated `client/init` and `server/init` messages
  - [x] Transport mode: ChaCha20-Poly1305 with implicit 64-bit counters
  - [x] Interoperability: tested against `noiseprotocol` Python package
  - [x] Tampering detection: modified ciphertexts rejected
  - [x] Wrong PSK handling: Sentinel PSK always accepted

- [x] **9. WebSocket server** (RFC 6455)
  - [x] Upgrade handshake validation
  - [x] Key computation (SHA-1 based)
  - [x] Version check (13)
  - [x] Path validation (must be `/sendspin`)
  - [x] Origin header rejection (security: prevent cross-origin)
  - [x] Frame parsing (opcode, length, masking)
  - [x] Fragmentation support (continuation frames)
  - [x] Message size limits (64 KiB max)
  - [x] Text and binary frame support

- [x] **10. JSON parser/writer**
  - [x] Strict parsing (no relaxed JSON)
  - [x] Depth limit: 10 (prevents stack exhaustion)
  - [x] UTF-8 validation
  - [x] Exact 64-bit integer precision (no float approximation)
  - [x] Parser: object, array, string, number, boolean, null
  - [x] Writer: compact representation (no extra whitespace)
  - [x] Error reporting with position info
  - [x] Tests on malformed JSON, edge cases, deeply nested structures

---

## Phase 3: Session Management (✅ COMPLETE)

- [x] **11. Sendspin client session** (Handshake → Activation → Stream)
  - [x] Opening exchange:
    - [x] Send `client/init` (client_id, version, suite)
    - [x] Receive `server/init` (server_id)
  - [x] Noise handshake:
    - [x] Parse server's message 1 (base64url-encoded)
    - [x] Generate message 2 response
    - [x] Transition to transport mode
  - [x] Hello exchange:
    - [x] Receive `server/hello` (name, supported roles)
    - [x] Send `client/hello` (supported roles, buffer capacity)
  - [x] Activation sequence:
    - [x] Receive `server/activate` (activities, roles)
    - [x] Admission rules: check activity type (playback, pairing)
    - [x] Role activation: set visualizer active
    - [x] Send `client/state` with visualizer request
  - [x] Clock synchronization:
    - [x] Send clock bursts (8 × `client/time` messages every 3 seconds)
    - [x] Receive `server/time` responses
    - [x] Estimate server clock offset (minimum round-trip wins)
    - [x] Smoothing filter (1/4 adaption rate per burst)
    - [x] Jump detection and immediate follow
  - [x] Stream lifecycle:
    - [x] Parse `stream/start` (visualizer config)
    - [x] Handle `stream/clear` (drop frames from timestamp)
    - [x] Handle `stream/end` (clear all frames)
  - [x] Fragment reassembly:
    - [x] Collect message ID byte (0=complete, 1=fragmented)
    - [x] Reassemble split messages
    - [x] Timeout on incomplete sequences
  - [x] Error handling:
    - [x] Closed on wrong message types in wrong order
    - [x] Closed on malformed JSON
    - [x] Closed on 20 s without server word (while active)
    - [x] Closed on 30 s handshake timeout
    - [x] Closed on repeated message (counter check)
  - [x] Tests with fake server (all paths, error cases)

- [x] **12. Visualizer frame handling**
  - [x] Frame types 16-20:
    - [x] 16 (Loudness): uint16 value
    - [x] 17 (Beat): uint16 value (peak strength)
    - [x] 18 (Frequency peak): uint16 frequency Hz
    - [x] 19 (Spectrum): array of uint16 bands
    - [x] 20 (Peak): uint16 value (alternative to 17)
  - [x] Timestamp validation and ordering
  - [x] Buffering: max 256 frames, 4096 spectrum values
  - [x] Peak fade: 250 ms exponential decay
  - [x] View generation: return current state to display
  - [x] Tests on bounds, ordering, malformed frames

- [x] **13. Clock offset estimation**
  - [x] Round-trip time (RTT) measurement
  - [x] Network latency compensation (RTT/2)
  - [x] Offset smoothing: `offset_new = offset_old + (measurement - offset_old) / 4`
  - [x] Jump detection: >0.5 s difference → immediate follow
  - [x] Tests on various latency patterns

- [x] **14. Settings schema & validation**
  - [x] Settings struct (all fields with defaults)
  - [x] JSON serialization (to NVS)
  - [x] JSON deserialization (from NVS or web API)
  - [x] Bounds validation:
    - [x] LED count: 1-1000
    - [x] Pin: 0-39
    - [x] Brightness: 1-255
    - [x] Sensitivity: 10-400%
    - [x] Smoothing: 0-100
    - [x] Updates per second: 10-50
    - [x] Spectrum bands: 8-64
  - [x] Enum validation (effect, palette, color order, idle mode)
  - [x] Server request generation (rates, spectrum config)
  - [x] Tests on schema compliance, invalid inputs, edge cases

---

## Phase 4: Picture Rendering (✅ COMPLETE)

- [x] **15. Spectrum effect**
  - [x] LED position → spectrum band mapping
  - [x] Interpolation between bands
  - [x] Bass-in-middle mode (mirror around center)
  - [x] Bar rise time (instant) and fall time (smoothing parameter)
  - [x] Color from palette at LED position
  - [x] Peak flash overlay (white brightening)

- [x] **16. VU meter effect**
  - [x] Number of illuminated LEDs from loudness value
  - [x] Sub-LED resolution (last LED partially lit)
  - [x] Peak-hold LED (falls after 0.6 s)
  - [x] Color progression across palette

- [x] **17. Pulse effect**
  - [x] Entire strip single color
  - [x] Brightness ∝ loudness^1.4 (slight non-linearity)
  - [x] Color from palette

- [x] **18. Palettes**
  - [x] Rainbow (HSV sweep)
  - [x] Fire (red→yellow→white gradient)
  - [x] Ocean (blue→cyan→green gradient)
  - [x] Forest (green gradient)
  - [x] Green→red (spectrum-like)
  - [x] Single color (hue selectable)
  - [x] Smooth color interpolation
  - [x] Tests on palette accuracy

- [x] **19. Gamma correction**
  - [x] Gamma factor: 2.2
  - [x] Convert linear brightness to perceived brightness
  - [x] Applied before sending to LEDs
  - [x] Tests on gamma curve accuracy

- [x] **20. Peak handling**
  - [x] Beat-triggered brightening (white overlay)
  - [x] 250 ms exponential fade
  - [x] Blends with underlying effect
  - [x] Tests on fade timing

- [x] **21. Idle modes**
  - [x] Dim breathing glow (slow sine wave)
  - [x] Slow rainbow (rotating hue)
  - [x] Off (black)
  - [x] No stream: idle picture shown instead

---

## Phase 5: Host Testing Infrastructure (✅ COMPLETE)

- [x] **22. Test framework**
  - [x] Custom C++ assertion macros (CHECK, CHECK_EQ, etc.)
  - [x] Test runner (`test/main.cpp`)
  - [x] CMake build configuration
  - [x] Automatic test discovery

- [x] **23. Fake Sendspin server** (`test/fake_server.h`)
  - [x] Noise initiator (mirror of responder role)
  - [x] Session state machine (server side)
  - [x] Generate test messages (hello, activate, frames)
  - [x] Error injection for negative tests
  - [x] Response timing (simulated latency)

- [x] **24. Crypto test vectors**
  - [x] Python script (`gen_vectors.py`) to generate test cases
  - [x] SHA-1, SHA-256 vectors (FIPS 180-4)
  - [x] HMAC-SHA-256 vectors (RFC 4231)
  - [x] X25519 vectors (RFC 7748)
  - [x] ChaCha20-Poly1305 vectors (RFC 7539)
  - [x] Stored in `vectors.inc` for C++ inclusion
  - [x] Tests verify exact match

- [x] **25. Interoperability tests**
  - [x] `noise_cli`: standalone Noise protocol tester
  - [x] `noise_interop.py`: tests against `noiseprotocol` Python package
  - [x] Random keys and ephemeral keys
  - [x] Bi-directional transport mode
  - [x] Tampering detection
  - [x] Wrong PSK detection

- [x] **26. Real server validation**
  - [x] `esp_sim`: standalone client on TCP socket
  - [x] Can connect to real Sendspin servers
  - [x] Tested against YAACC server ✅ **PASSED 2026-12-05**
  - [x] Verified: handshake, activation, clock, visualizer frames

---

## Phase 6: Firmware Build & CI (✅ COMPLETE)

- [x] **27. PlatformIO configuration**
  - [x] ESP32 DevKit environment (default board)
  - [x] ESP32-S3 environment
  - [x] ESP32-C3 environment (with USB CDC config)
  - [x] Common build flags (C++17, debug level, serial speed)
  - [x] Adafruit NeoPixel dependency

- [x] **28. CMake host test build**
  - [x] Compile `sendspin_core` library
  - [x] Compile test suite
  - [x] Noise interop test integration
  - [x] esp_sim compilation (Unix/Linux only)
  - [x] Single-command build: `cmake -S . -B build && cmake --build build -j`

- [x] **29. GitHub CI/CD** (`.github/workflows/ci.yml`)
  - [x] Build firmware for ESP32
  - [x] Build firmware for ESP32-S3
  - [x] Build firmware for ESP32-C3 ✅ (required USB CDC flags)
  - [x] Run host unit tests
  - [x] Generate firmware.bin artifacts
  - [x] ✅ **Status: All three boards compile successfully**

---

## Phase 7: Arduino Glue Layer (✅ COMPLETE)

### Storage & State Management

- [x] **30. Persistent storage** (`src/store.{h,cpp}`)
  - [x] NVS (Non-Volatile Storage) wrapper
  - [x] Device identity key generation (Curve25519) on first boot
  - [x] Settings serialization (JSON format in NVS blob)
  - [x] WiFi SSID/password storage (via WiFi manager)
  - [x] Factory reset (erase all NVS)
  - [x] Error handling (corrupted data → use defaults)

- [x] **31. Shared state** (`src/state.{h,cpp}`)
  - [x] Session container (Noise state, visualizer, clock)
  - [x] Settings container (all device config)
  - [x] Picture buffer (RGB values for each LED)
  - [x] FreeRTOS mutexes:
    - [x] `session_mutex` (protects session and visualizer)
    - [x] `settings_mutex` (protects device settings)
  - [x] State update API for all tasks
  - [x] Thread-safe getters/setters

### Networking & WiFi

- [x] **32. WiFi manager** (`src/wifi_manager.{h,cpp}`)
  - [x] Station mode (STA):
    - [x] Connect to stored SSID
    - [x] Auto-reconnect on disconnection
    - [x] 20 s timeout → fallback to AP
    - [x] 2 min timeout (no connection) → fallback to AP
  - [x] Access point mode (AP):
    - [x] SSID: `MusicViz-XXXX` (last two MAC bytes)
    - [x] 1 Mbps data rate
    - [x] WPA2 (open with WPA for future use)
    - [x] Max 4 clients
  - [x] Captive portal DNS:
    - [x] Redirect all DNS queries to device IP
    - [x] Serve setup page at `http://192.168.4.1`
  - [x] mDNS announcements:
    - [x] Service: `_http._tcp` (web UI)
    - [x] Service: `_sendspin._tcp` (Sendspin server)
    - [x] Hostname from device name
  - [x] WiFi events:
    - [x] Connected → close AP (after 5 s stable)
    - [x] Disconnected → try reconnect
    - [x] AP started → DNS captive portal active
  - [x] BOOT button (GPIO 0):
    - [x] 10 s hold → factory reset
    - [x] Clears all settings and WiFi
    - [x] Triggers AP startup

### Web Server & UI

- [x] **33. Web server** (`src/web_server.{h,cpp}`)
  - [x] HTTP server on port 80
  - [x] Single embedded page (no external resources)
  - [x] JSON API endpoints

- [x] **34. HTTP API endpoints**
  - [x] `GET /` → Serve embedded HTML+CSS+JS page
  - [x] `GET /api/status` → Device state (firmware, name, uptime, memory, WiFi, Sendspin, strip)
  - [x] `GET /api/settings` → Current settings (without password)
  - [x] `POST /api/settings` → Update settings (partial patch, validated)
  - [x] `GET /api/wifi/scan` → WiFi network list (async, polled)
  - [x] `POST /api/wifi` → Connect to WiFi (SSID, password)
  - [x] `GET /api/preview` → 5 Hz strip preview (n LEDs, hex colors)
  - [x] `POST /api/test` → Test strip with solid color (3 s)
  - [x] `POST /api/reboot` → Restart device
  - [x] `POST /api/reset` → Factory reset
  - [x] `POST /api/update` → Firmware upload

- [x] **35. Web UI** (`src/web_page.h`)
  - [x] Single embedded page (embedded in C++ header)
  - [x] No external resources (all CSS/JS inline)
  - [x] Responsive design (phone, tablet)
  - [x] Pages/sections:
    - [x] Status (device info, WiFi, Sendspin state, strip preview)
    - [x] WiFi setup (scan, connect, stored SSID)
    - [x] Strip & colors (LEDs, pin, color order, test button, effect settings)
    - [x] System (settings, reboot, reset, firmware update)
  - [x] Settings form (live validation, patch update)
  - [x] Progress UI (WiFi connect, firmware upload)

- [x] **36. HTTP authentication**
  - [x] HTTP Basic Auth
  - [x] Username: `admin` (fixed)
  - [x] Password: from settings (empty by default)
  - [x] 401 Unauthorized if password set and not provided
  - [x] No TLS (HTTP only)

- [x] **37. WiFi scan** (async polling)
  - [x] Initiate scan on demand
  - [x] Poll for results
  - [x] Return SSID, RSSI, security type
  - [x] Cache results

### Sendspin Protocol Server

- [x] **38. TCP listener** (`src/sendspin_server.{h,cpp}`)
  - [x] Listen on port 8928
  - [x] Accept one connection at a time
  - [x] Reject second connection (close immediately)
  - [x] mDNS advertisement: `_sendspin._tcp`, path TXT record

- [x] **39. WebSocket upgrade**
  - [x] Handshake validation (key, version, path)
  - [x] Reject Origin header (security)
  - [x] Upgrade to binary protocol

- [x] **40. Noise handshake** (in socket loop)
  - [x] Receive message 1 (base64url)
  - [x] Send message 2 (base64url)
  - [x] Transition to transport mode
  - [x] Error handling on bad input

- [x] **41. Session state machine**
  - [x] Receive and process messages in order
  - [x] Encryption/decryption per message
  - [x] Timeout handling (30 s handshake, 20 s idle)
  - [x] Fragment reassembly
  - [x] Update visualization state

- [x] **42. Error handling & closure**
  - [x] Protocol violations → close immediately
  - [x] Timeout → close immediately
  - [x] Handshake failure → close immediately
  - [x] Logging of closure reason

### LED Output

- [x] **43. LED output task** (`src/led_output.{h,cpp}`)
  - [x] FreeRTOS task on core 1
  - [x] 60 Hz refresh rate (16.7 ms per frame)
  - [x] Read state under mutex (brief lock)
  - [x] Call picture rendering (spectrum, VU, pulse)
  - [x] Adafruit NeoPixel integration
  - [x] Send colors to strip via GPIO
  - [x] Brightness control
  - [x] Gamma correction applied
  - [x] Error recovery (dropped frames, skip and resume)

- [x] **44. Adafruit NeoPixel integration**
  - [x] Initialize with GPIO pin, LED count, type
  - [x] Set pixel colors (GRB, RGB, etc., per settings)
  - [x] Send all colors in one burst
  - [x] Handle different chip types (WS2812B, SK6812)

### Main Entry

- [x] **45. Main firmware** (`src/main.cpp`)
  - [x] Serial debug output on startup
  - [x] Firmware version printing
  - [x] Initialization sequence:
    - [x] Initialize state (store, settings, mutexes)
    - [x] Start LED task
    - [x] Start WiFi manager
    - [x] Start web server
  - [x] Main loop:
    - [x] Call `wifi_manager::loop()`
    - [x] Call `web_server::loop()`
    - [x] Small delay (2 ms)

---

## Phase 8: Board Testing & Validation (🚧 IN PROGRESS / ❌ NOT YET DONE)

### Hardware Verification

- [ ] **46. First board run** (Critical path, Owner: TBD)
  - [ ] Physical hardware assembly:
    - [ ] ESP32 DevKit ✅ (available)
    - [ ] WS2812B strip (60 LEDs, 5V)
    - [ ] 5V power supply (3A)
    - [ ] 330 Ω resistor (data line)
    - [ ] 1000 µF capacitor (power)
    - [ ] 74HCT125 level shifter (optional)
  - [ ] Flash firmware via USB
  - [ ] Serial monitor verification
  - [ ] ✅ Firmware boots (expected behavior TBD)

### Captive Portal & WiFi

- [ ] **47. Captive portal on devices**
  - [ ] iPhone (iOS):
    - [ ] Join `MusicViz-XXXX` network
    - [ ] Captive portal opens automatically
    - [ ] Can load setup page at `http://192.168.4.1`
    - [ ] Can navigate between pages
  - [ ] Android:
    - [ ] Same as iOS
  - [ ] Windows laptop:
    - [ ] Same as above
  - [ ] Fallback: manual URL entry works
  - [ ] Responsive layout on small screens

- [ ] **48. WiFi connection** (from AP mode)
  - [ ] Scan network list
  - [ ] Enter SSID and password
  - [ ] Device connects to network
  - [ ] Closes AP after 5 s stable connection
  - [ ] Device announced on network via mDNS (`music-visualizer.local`)
  - [ ] Can access web UI at `http://music-visualizer.local`

- [ ] **49. WiFi persistence & recovery**
  - [ ] Settings saved to NVS
  - [ ] Device reconnects on reboot
  - [ ] Device reconnects after WiFi dropout
  - [ ] Device reopens AP after 20 s without connection
  - [ ] Device reopens AP after 2 min of disconnection
  - [ ] BOOT button 10 s resets WiFi and settings

### Web UI & Settings

- [ ] **50. Web UI functionality**
  - [ ] Load page without errors
  - [ ] All pages accessible (Status, WiFi, Strip, System)
  - [ ] Forms responsive to touch/mouse
  - [ ] Settings display current values
  - [ ] Settings patch successfully
  - [ ] Changes persist on reboot
  - [ ] Firmware upload form works
  - [ ] Progress bars animate smoothly

- [ ] **51. Settings validation**
  - [ ] LED count 1-1000 accepted
  - [ ] Invalid values rejected with error message
  - [ ] Bounds enforced (pin 0-39, brightness 1-255)
  - [ ] Effect/palette selections work
  - [ ] Password field works (doesn't echo)
  - [ ] Factory reset erases all settings

### LED Strip Output

- [ ] **52. LED rendering**
  - [ ] Strip lights up (not permanently off)
  - [ ] Idle picture displays (breathing or rainbow)
  - [ ] No flickering or color glitches
  - [ ] All LEDs addressable (test color command)
  - [ ] No stuck LEDs

- [ ] **53. Effect rendering**
  - [ ] Spectrum effect displays correctly
  - [ ] VU meter effect displays correctly
  - [ ] Pulse effect displays correctly
  - [ ] Effect change is instant
  - [ ] Palette changes apply correctly

- [ ] **54. Spectrum synchronization**
  - [ ] Connect YAACC server
  - [ ] Play audio (1 kHz test tone)
  - [ ] Spectrum bars respond to audio
  - [ ] Response is smooth (no jitter)
  - [ ] Bars animate in time with music
  - [ ] Peak flash triggers on beats

### Performance & Diagnostics

- [ ] **55. Timing measurements**
  - [ ] Handshake time: target <1 s
  - [ ] Frame latency: 16.7 ms ±5% at 60 Hz
  - [ ] Spectrum update delay: <100 ms from server to LED

- [ ] **56. Memory profiling**
  - [ ] Free heap at startup: >100 KB
  - [ ] Free heap with 60 LEDs: >50 KB
  - [ ] Free heap with 300 LEDs: >20 KB
  - [ ] Free heap with 1000 LEDs: >5 KB (target minimum)
  - [ ] No heap corruption or fragmentation
  - [ ] Stack sufficient for all tasks (no overflow)

- [ ] **57. Network stress testing**
  - [ ] Multiple simultaneous HTTP requests
  - [ ] High frame rate from server (up to 50 Hz)
  - [ ] WiFi signal weak (2 bars): stays connected
  - [ ] WiFi signal switches (AP → STA → AP) gracefully

- [ ] **58. Power consumption** (optional, with power meter)
  - [ ] Idle (AP mode, no LEDs): ~100 mA
  - [ ] WiFi connected, default brightness: ~150 mA
  - [ ] Full white strip (60 LEDs at 255 brightness): ~3600 mA
  - [ ] Full white strip (300 LEDs): >3 A power supply needed

### End-to-End Integration

- [ ] **59. Full workflow test**
  - [ ] Power device (no WiFi stored)
  - [ ] Join `MusicViz-XXXX` from phone
  - [ ] Configure WiFi (home network)
  - [ ] Device connects and closes AP
  - [ ] Access web UI at `music-visualizer.local`
  - [ ] Adjust settings (LED count, brightness, effect)
  - [ ] Start YAACC or other Sendspin server
  - [ ] Connect to device (auto-discovered or manual)
  - [ ] Play music → spectrum animates on strip
  - [ ] Adjust settings live → effect updates immediately
  - [ ] Reboot → settings persist, WiFi reconnects
  - [ ] Hold BOOT 10 s → factory reset works

- [ ] **60. Firmware update verification**
  - [ ] Upload new firmware via web UI
  - [ ] Progress bar shows during upload
  - [ ] Device reboots and runs new firmware
  - [ ] Settings preserved after update

---

## Phase 9: Future Work (🔮 POST-MVP)

### Pairing & Authentication

- [ ] **O1. Pairing support**
  - [ ] Pairing PSK exchange and storage
  - [ ] Long-term PSK management
  - [ ] Code-based pairing (QR code or PIN)
  - [ ] Paired server verification
  - [ ] Pairing reset via UI or BOOT button

### Advanced Features

- [ ] **O2. Device dialing outbound**
  - [ ] Server address configuration in web UI
  - [ ] Outbound TCP connection (reverse Noise initiator)
  - [ ] mDNS service discovery (`_sendspin-server._tcp`)
  - [ ] Failover between multiple server addresses

- [ ] **O3. RGBW and other LED types**
  - [ ] SK6812 RGBW support
  - [ ] APA102 (SPI, bi-directional)
  - [ ] ADDR_8266 compatibility
  - [ ] Settings UI for LED type and color order
  - [ ] Picture rendering for RGBW (white channel control)

- [ ] **O4. Beat handling**
  - [ ] `beat` frame type parsing
  - [ ] Stutter or pulse effect on detected beats
  - [ ] Beat timing display in web UI
  - [ ] Beat indicator in status page

- [ ] **O5. Advanced settings**
  - [ ] Speed/tempo setting (animation speed multiplier)
  - [ ] Multiple WiFi networks (SSID priority list)
  - [ ] Time-based brightness scheduling
  - [ ] Per-effect favorite palettes
  - [ ] Custom animation frame rate (10-60 fps)

- [ ] **O6. Cloud & firmware updates**
  - [ ] Cloud update check
  - [ ] Delta (OTA) updates
  - [ ] Rollback on failed boot (watchdog)
  - [ ] Update history and changelog
  - [ ] Beta firmware opt-in

- [ ] **O7. Diagnostics & monitoring**
  - [ ] Real-time spectrum & loudness graphing in web UI
  - [ ] Latency measurement display
  - [ ] Network signal strength graph
  - [ ] Server connection logs
  - [ ] Frame drop statistics
  - [ ] CPU/memory usage graph

- [ ] **O8. Home automation integration**
  - [ ] Home Assistant support
  - [ ] MQTT bridge
  - [ ] REST API for external control
  - [ ] Integration with other Sendspin devices
  - [ ] Scene management (on/off, brightness, effect)

- [ ] **O9. Advanced rendering**
  - [ ] Custom effect editor
  - [ ] Lua scripting for effects
  - [ ] Synchronized multi-device rendering
  - [ ] Microphone input (beat detection on device)
  - [ ] Equalizer 3-band visual mode

---

## Completion Criteria & Acceptance

### Code Acceptance (from Requirements A-D)
- **A** ✅ Cryptographic primitives match independent implementations
  - SHA-1/256, HMAC, X25519, ChaCha20-Poly1305 tested against Python
  - RFC test vectors (5869, 7748, 7539) validated
- **B** ✅ Client session passes all tests with fake server
  - Handshake, hello, activation (all admission cases)
  - State, clock bursts, streams, frames, fragments
  - Every protocol violation correctly detected
- **C** ✅ Real YAACC server interop confirmed (2026-12-05)
  - Connected `esp_sim` to real server
  - Verified: handshake, activation, clock, 1 kHz spectrum data
- **D** ✅ CI builds all firmware variants
  - ESP32, ESP32-S3, ESP32-C3 compile without errors
  - Artifacts generated: firmware.bin

### Hardware Acceptance (from Requirement E)
- **E** ⏳ First board run succeeds (pending task 46-60)
  - Captive portal on phone ⏳
  - Web UI responsive ⏳
  - Strip output working ⏳
  - YAACC server drives visualizer ⏳

### Code Quality Standards
- All source follows C++17 standard
- No external crypto libraries (security reviewable)
- Core protocol code is host-testable (no Arduino dependencies in lib/)
- Memory usage tracked and within ESP32 constraints
- Error handling complete (no panics or hangs)
- Thread-safe concurrent access (mutexes where needed)

### Documentation Standards
- Design document complete (architecture, sequences, security)
- Protocol sequence documented (happy path + error cases)
- Settings schema defined (bounds, types, defaults)
- API documentation in source code (web_page.h, state.h, etc.)
- README with build, test, and usage instructions
- Known limitations listed in README and decisions

---

## Status Summary (as of 2026-12-05)

| Phase | Status | Comment |
|-------|--------|---------|
| Specification | ✅ Complete | Requirements, design, decisions finalized |
| Protocol & Crypto | ✅ Complete | All primitives and protocols implemented |
| Session Management | ✅ Complete | Full lifecycle tested with fake server |
| Picture Rendering | ✅ Complete | All effects, palettes, gamma working |
| Testing Infrastructure | ✅ Complete | Unit tests, interop tests, real server validated |
| Firmware Build | ✅ Complete | CI builds all three board variants |
| Arduino Glue | ✅ Complete | All modules implemented (not yet board-tested) |
| Board Testing | ⏳ In Progress | Awaiting first real hardware run (task 46+) |
| Pairing | ❌ Not Started | Post-MVP (O1) |
| Advanced Features | ❌ Not Started | Post-MVP (O2-O9) |

**Next Critical Path:** Task 46 (first board run) → collect real-world feedback and measurements
