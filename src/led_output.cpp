#include "led_output.h"

#include <Adafruit_NeoPixel.h>
#include <esp_timer.h>

#include <algorithm>
#include <memory>

#include "applog.h"
#include "leds.h"
#include "viz_stats.h"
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
    sp::VizStats stats;  // one line every 5 seconds: what the server sends and how bright the strip is (the serial monitor)
    uint32_t statsAt = millis();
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
            float level = 0.f;  // the mean brightness of the strip, 1 = every LED at the brightness setting
            for (const sp::Rgb& c : *shown) level += (float)std::max(c.r, std::max(c.g, c.b)) / (float)std::max(1, settings.brightness);
            stats.add(view, streaming, shown->empty() ? 0.f : std::min(1.f, level / (float)shown->size()));
        }
        for (size_t i = 0; i < out.size(); i++) strip->setPixelColor((uint16_t)i, out[i].r, out[i].g, out[i].b);
        strip->show();
        uint32_t now = millis();
        if (now - statsAt >= 5000) {
            const state::Link link = state::link();
            stats.setLink(link.frames, link.clock, link.playback);
            applog::print("%s", stats.report((float)(now - statsAt) / 1000.f).c_str());
            statsAt = now;
        }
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
