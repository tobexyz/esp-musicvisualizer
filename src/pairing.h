// The pairing of the device (a Sendspin client): its pairing PSK (a secret of the device, shown as the pairing token) and the pairing records (a long-term PSK per
// server) in the flash. The protocol is in esp-sendspin-core (Session). The same code is in esp-device-kit; the visualizer takes it from there when it moves to the kit.
#pragma once
#include <Arduino.h>

#include "pairing_records.h"

namespace pairing {

/// Loads the pairing PSK (made from the hardware random number generator on the first start) and the records. Call after the store is usable.
void begin();
sp::PairingRecords& records();
const uint8_t* pairingPsk();
/// The version 0 pairing token ("SP:0..."): the public key of the device and its pairing PSK. A credential.
String token();
void saveRecords();
/// A new pairing PSK: the old token stops working; the servers that are paired stay.
void regenerate();

}  // namespace pairing
