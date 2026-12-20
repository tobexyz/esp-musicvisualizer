// The pairing of the device (a Sendspin client): its pairing PSK (a secret of the device, shown as the pairing token) and the pairing records (a long-term PSK per
// server) in the flash. The protocol is in esp-sendspin-core (Session). The same code is in esp-device-kit; the visualizer takes it from there when it moves to the kit.
#pragma once
#include <Arduino.h>

#include <string>

#include "pairing_records.h"
#include "pairing_window.h"

namespace pairing {

/// Loads the pairing PSK (made from the hardware random number generator on the first start) and the records. Call after the store is usable.
void begin();
sp::PairingRecords& records();
const uint8_t* pairingPsk();
/// The version 0 pairing token ("SP:0..."): the public key of the device and its pairing PSK. A credential.
String token();
void saveRecords();
/// The static pairing code (8 digits from the hardware random number generator, made at the first start, kept by a factory reset). Typed into the server while the pairing window is open.
const std::string& staticCode();
String staticCodeGrouped();
void regenerateCode();
/// The pairing window of the device, shared by its sessions; opened and cancelled by holding the BOOT button for two seconds (buttonState is fed by the web server loop).
sp::PairingWindow& window();
void buttonState(bool pressed, uint32_t nowMs);
/// "closed", "open" or "exhausted" (open, but the fifth wrong code has been tried), and the seconds an open window has left.
const char* windowState();
uint32_t windowSecondsLeft();
/// A new pairing PSK: the old token stops working; the servers that are paired stay.
void regenerate();

}  // namespace pairing
