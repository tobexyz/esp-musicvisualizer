#include "state.h"

#include "store.h"  // esp-device-kit

namespace state {

namespace {
const char* kSettingsKey = "settings";  // the settings are one JSON text under one key of the store (as before the kit: the same key, the same namespace)

void loadSettings(sp::Settings& out) {
    out = sp::Settings();
    String text = store::getString(kSettingsKey, "");
    if (text.length() == 0) return;
    sp::Json json;
    if (!sp::Json::parse(text.c_str(), text.length(), json)) return;
    sp::Settings loaded;
    if (loaded.apply(json, nullptr)) out = loaded;  // a damaged or out of range value: all the defaults
}

void saveSettings(const sp::Settings& settings) { store::putString(kSettingsKey, settings.toJson(true).dump().c_str()); }

SemaphoreHandle_t gSettingsMutex;
SemaphoreHandle_t gSessionMutex;
SemaphoreHandle_t gLinkMutex;
sp::Settings gSettings;
uint32_t gVersion = 1;
sp::VisualizerRole* gViz = nullptr;
Link gLink;
std::vector<sp::Rgb> gPreview;
sp::Rgb gTestColor;
uint32_t gTestUntil = 0;
}  // namespace

void init() {
    gSettingsMutex = xSemaphoreCreateMutex();
    gSessionMutex = xSemaphoreCreateMutex();
    gLinkMutex = xSemaphoreCreateMutex();
    loadSettings(gSettings);
}

sp::Settings settings() {
    Guard g(gSettingsMutex);
    return gSettings;
}

uint32_t settingsVersion() {
    Guard g(gSettingsMutex);
    return gVersion;
}

bool changeSettings(const sp::Json& patch, std::string* err) {
    Guard g(gSettingsMutex);
    sp::Settings next = gSettings;
    if (!next.apply(patch, err)) return false;
    gSettings = next;
    gVersion++;
    saveSettings(gSettings);
    return true;
}

void resetSettings() {
    Guard g(gSettingsMutex);
    gSettings = sp::Settings();
    gVersion++;
}

void setVisualizer(sp::VisualizerRole* role) {
    Guard g(gSessionMutex);
    gViz = role;
}

SemaphoreHandle_t sessionMutex() { return gSessionMutex; }

void publishLink(const Link& link) {
    Guard g(gLinkMutex);
    gLink = link;
}

Link link() {
    Guard g(gLinkMutex);
    return gLink;
}

sp::VizView picture(bool& streaming) {
    Guard g(gSessionMutex);
    streaming = false;
    if (gViz == nullptr) return sp::VizView();
    sp::VizView v = gViz->view();
    streaming = gViz->visualizing();
    return v;
}

void publishPreview(const std::vector<sp::Rgb>& leds) {
    Guard g(gLinkMutex);
    gPreview = leds;
}

std::vector<sp::Rgb> preview() {
    Guard g(gLinkMutex);
    return gPreview;
}

void startTest(uint8_t r, uint8_t g, uint8_t b, uint32_t millisToShow) {
    Guard g2(gLinkMutex);
    gTestColor = sp::Rgb{r, g, b};
    gTestUntil = millis() + millisToShow;
}

bool testActive(sp::Rgb& color) {
    Guard g(gLinkMutex);
    if (gTestUntil == 0 || (int32_t)(gTestUntil - millis()) <= 0) {
        gTestUntil = 0;
        return false;
    }
    color = gTestColor;
    return true;
}

}  // namespace state
