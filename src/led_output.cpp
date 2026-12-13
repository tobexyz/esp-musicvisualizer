#include "led_output.h"

#include <Adafruit_NeoPixel.h>
#include <esp_timer.h>

#include <memory>

#include "leds.h"
#include "state.h"

namespace led_output {

namespace {

neoPixelType typeOf(const std::string& order) {
    if (order == "RGB") return NEO_RGB + NEO_KHZ800;
    if (order == "RBG") return NEO_RBG + NEO_KHZ800;
    if (order == "GBR") return NEO_GBR + NEO_KHZ800;
    if (order == "BRG") return NEO_BRG + NEO_KHZ800;
    if (order == "BGR") return NEO_BGR + NEO_KHZ800;
    return NEO_GRB + NEO_KHZ800;
}

void task(void*) {
    std::unique_ptr<Adafruit_NeoPixel> strip;
    sp::Renderer renderer;
    std::vector<sp::Rgb> out;
    uint32_t version = 0;
    sp::Settings settings;
    TickType_t wake = xTaskGetTickCount();
    uint32_t previewAt = 0;
    while (true) {
        uint32_t v = state::settingsVersion();
        if (v != version || !strip) {
            version = v;
            settings = state::settings();
            renderer.configure(settings);
            strip.reset(new Adafruit_NeoPixel((uint16_t)settings.ledCount, (int16_t)settings.ledPin, typeOf(settings.colorOrder)));
            strip->begin();
            strip->clear();
            strip->show();
        }
        sp::Rgb test;
        const std::vector<sp::Rgb>* shown = &out;  // what the web UI draws: the picture before the gamma curve of the strip
        if (state::testActive(test)) {
            out.assign((size_t)settings.ledCount, test);
        } else {
            bool streaming = false;
            sp::VizView view = state::picture(streaming);
            renderer.render(view, streaming, esp_timer_get_time(), out);
            shown = &renderer.preview();
        }
        for (size_t i = 0; i < out.size(); i++) strip->setPixelColor((uint16_t)i, out[i].r, out[i].g, out[i].b);
        strip->show();
        uint32_t now = millis();
        if (now - previewAt >= 200) {  // the web UI draws the strip
            previewAt = now;
            state::publishPreview(*shown);
        }
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(16));
    }
}

}  // namespace

void start() {
#if CONFIG_FREERTOS_UNICORE
    xTaskCreate(task, "leds", 4096, nullptr, 2, nullptr);
#else
    xTaskCreatePinnedToCore(task, "leds", 4096, nullptr, 2, nullptr, 1);
#endif
}

}  // namespace led_output
