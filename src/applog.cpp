#include "applog.h"

#include <Arduino.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include <cstdarg>
#include <cstdio>

namespace applog {

namespace {

sp::LogBuffer gLog(24000, 200);
SemaphoreHandle_t gMutex = nullptr;
vprintf_like_t gPrevious = nullptr;

void store(const char* text) {
    if (!gMutex) return;
    if (xSemaphoreTake(gMutex, pdMS_TO_TICKS(20)) != pdTRUE) return;  // a line is lost rather than a task stuck
    gLog.add(millis(), text);
    xSemaphoreGive(gMutex);
}

// The messages of the system (ESP_LOGx, and the log_e of the Arduino core): to the serial port as before and into the log.
int systemLog(const char* fmt, va_list args) {
    char line[256];
    va_list copy;
    va_copy(copy, args);
    vsnprintf(line, sizeof line, fmt, copy);
    va_end(copy);
    store(line);
    return gPrevious ? gPrevious(fmt, args) : vprintf(fmt, args);
}

}  // namespace

void begin() {
    gMutex = xSemaphoreCreateMutex();
    gPrevious = esp_log_set_vprintf(systemLog);
}

void print(const char* fmt, ...) {
    char line[256];
    va_list args;
    va_start(args, fmt);
    vsnprintf(line, sizeof line, fmt, args);
    va_end(args);
    Serial.println(line);
    store(line);
}

void printSerial(const char* fmt, ...) {
    char line[256];
    va_list args;
    va_start(args, fmt);
    vsnprintf(line, sizeof line, fmt, args);
    va_end(args);
    Serial.println(line);
}

sp::LogBuffer::Chunk since(uint32_t seq) {
    if (!gMutex || xSemaphoreTake(gMutex, pdMS_TO_TICKS(200)) != pdTRUE) {
        sp::LogBuffer::Chunk c;
        c.next = seq;
        return c;
    }
    sp::LogBuffer::Chunk c = gLog.since(seq, 4000);
    xSemaphoreGive(gMutex);
    return c;
}

void clear() {
    if (!gMutex || xSemaphoreTake(gMutex, pdMS_TO_TICKS(200)) != pdTRUE) return;
    gLog.clear();
    xSemaphoreGive(gMutex);
}

}  // namespace applog
