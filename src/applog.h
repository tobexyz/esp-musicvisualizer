// The system log: every line goes to the serial port and into a buffer that the web UI shows (a board without a USB connection to a computer has no other way).
#pragma once
#include <string>

#include "log_buffer.h"

namespace applog {

/// Call once after Serial.begin(): the messages of the system (Wi-Fi errors and so on) go into the log too.
void begin();

/// One line, printf style, to the serial port and the log.
void print(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

/// One line to the serial port only (what repeats every few seconds would push everything else out of the buffer).
void printSerial(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

/// The lines from number @p seq on (see sp::LogBuffer::since).
sp::LogBuffer::Chunk since(uint32_t seq);

void clear();

}  // namespace applog
