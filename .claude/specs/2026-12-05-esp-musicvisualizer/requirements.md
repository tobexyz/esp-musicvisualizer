# esp-musicvisualizer: an ESP32 Sendspin visualizer for an RGB LED strip

Status: IMPLEMENTED on a computer, firmware not yet run on a board (2026-12-05). Owner's task: "set the repo up as an ESP32 repo implementing the
visualizer role with an RGB LED stripe output. The device should have a captive portal to enter the WiFi connection and it should be possible to
enter needed settings using the web UI of the device."

Partner work: the `visualizer@v1` role of the YAACC Sendspin server and player (yaacc-code, issue 356, branch `feat/issue356`, notes in
`.claude/specs/2026-11-24-issue325-sendspin/visualizer.md` of that repository). Normative source: the Sendspin specification (`github.com/Sendspin/spec`),
section "Visualizer messages" and "Communication"/"Encryption" (the README of `main` as read on 2026-12-05, sha256
`bfa5eb231370019ce9963723e90b68fa217289e8ef91c0ec08367c760513b83f`; the encryption sections as implemented by YAACC at the pin `2cfe197`).

## Problem
A Sendspin server (YAACC, other servers) can analyse the audio it plays and send the result (loudness, spectrum, beats) to clients that have the
`visualizer` role. Nothing turns that into light. A small, cheap device that does, without a microphone and in step with the speakers, is the use case:
a strip behind the television or on a shelf that dances to what plays.

## Goals
- G1. An ESP32 that is a Sendspin **client with only the `visualizer@v1` role** and draws what the server sends on a WS2812-type RGB strip.
- G2. **Set up from a phone**: no network stored (or the stored one is not reachable) makes the device open its own Wi-Fi network with a captive
  portal that leads to the setup page.
- G3. **All settings in a web UI** on the device: Wi-Fi, strip (LED count, data pin, colour order), picture (effect, palette, sensitivity,
  smoothing, flash on beats, mirror, reverse, idle picture), what to ask of the server, the name, a password for the UI, firmware update, restart,
  factory reset.
- G4. Works with the YAACC server out of the box (the device is announced as `_sendspin._tcp` and a server connects to it).
- G5. The picture is **in time** with the speakers: the device shows each frame at the moment it belongs to, by an estimate of the server's clock.
- G6. The protocol and the picture are **tested on a computer**; the CI builds the firmware for ESP32, ESP32-S3 and ESP32-C3.

## Non-goals (first version)
- Pairing (Pairing PSK, long-term PSK, pairing with a code) and therefore servers that insist on a paired client.
- Other roles (player, controller, metadata, artwork): the device has no audio output and no display.
- The device connecting out to a server it was told the address of (the server connects to it, as to a player).
- The older unencrypted wire of Sendspin.
- Analysing audio on the device (microphone input, FFT): the server does it.
- TLS for the web UI, accounts, a cloud.

## Constraints and facts
- Sendspin requires the encrypted wire (`Noise_KKpsk2_25519_ChaChaPoly_SHA256`); a client without a PSK answers under the published Sentinel PSK
  ("unpaired"), which a server admits only if the client's `unpaired_access` says so.
- The YAACC server serves the visualizer role only on the encrypted wire and only with the `playback` activity.
- The toolchain of the ESP32 could not be downloaded in the session that wrote this (the sandbox allows only some hosts): the firmware (`src/`) was
  written without being compiled; the CI was the compiler (it compiled for ESP32 and ESP32-S3 at the first try). `lib/viz_core` and the library esp-sendspin-core are plain C++17 and are built and run on the computer.

## Acceptance
- A. The cryptographic primitives equal independent implementations on generated and RFC vectors; the Noise responder interoperates with the
  `noiseprotocol` Python package (random keys and ephemerals, transport both ways, tampering and a wrong PSK are refused).
- B. The client session, driven by a test server (the Noise initiator written in the tests), passes the handshake, hello, activation (every admission
  case), state, clock bursts, stream start/clear/end, frames, fragments, and every violation that must end the connection.
- C. The same core, run as `esp_sim` on a TCP socket, **works against the real YAACC hub** (handshake, activation, the visualizer state, the clock,
  frames of a 1 kHz tone reach the renderer). Done on 2026-12-05 with a throw-away JUnit test in yaacc-code.
- D. The CI builds all three firmware variants and the host tests (done 2026-12-05, see `tasks.md`).
- E. (open) On a board: the captive portal opens on a phone, the web UI works, the strip lights, and a YAACC server drives it.
