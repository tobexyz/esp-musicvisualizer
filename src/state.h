// The state that the tasks share: the settings, what the Sendspin connection says, the picture for the preview.
#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include <string>
#include <vector>

#include "leds.h"
#include "role_visualizer.h"
#include "settings.h"

namespace state {

/// A scoped lock of a FreeRTOS mutex.
class Guard {
public:
    explicit Guard(SemaphoreHandle_t m) : m_(m) { xSemaphoreTake(m_, portMAX_DELAY); }
    ~Guard() { xSemaphoreGive(m_); }

private:
    SemaphoreHandle_t m_;
    Guard(const Guard&) = delete;
    Guard& operator=(const Guard&) = delete;
};

void init();

// ---- the settings
sp::Settings settings();
uint32_t settingsVersion();
/// Validates, applies and stores the change. @return false with the reason in err
bool changeSettings(const sp::Json& patch, std::string* err);
void resetSettings();

// ---- the Sendspin connection
struct Link {
    bool connected = false;
    std::string phase;
    std::string server;
    bool role = false;
    bool playback = false;
    bool clock = false;
    uint32_t frames = 0;
    std::string lastClose;
    std::string clientId;
    bool awaitingGesture = false;  // a server wants to pair with the static code and waits for the pairing window (hold BOOT for 2 s)
    bool codeAttempt = false;      // a pairing with the static code is running
    bool paired = false;  // the session is keyed by a long-term PSK (the server is paired with this device)
};
/// The visualizer role of the session that is running now (null if none); the LED task reads its picture through {@link picture}.
void setVisualizer(sp::VisualizerRole* role);
/// The owner of the session calls this around every use of the session and its role (onMessage, tick).
SemaphoreHandle_t sessionMutex();
void publishLink(const Link& link);
Link link();
/// What the visualizer shows now; {@code streaming} false if there is no stream.
sp::VizView picture(bool& streaming);

// ---- the strip
void publishPreview(const std::vector<sp::Rgb>& leds);
std::vector<sp::Rgb> preview();
/// Shows a colour on the whole strip for a few seconds (the test of the wiring).
void startTest(uint8_t r, uint8_t g, uint8_t b, uint32_t millis);
bool testActive(sp::Rgb& color);

}  // namespace state
