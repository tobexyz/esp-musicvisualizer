#include "sendspin_server.h"

#include <WiFi.h>
#include <esp_system.h>
#include <esp_timer.h>

#include "link_rules.h"
#include "role_visualizer.h"
#include "session.h"
#include "sp_base64.h"
#include "identity.h"  // esp-sendspin-device
#include "pairing.h"
#include "state.h"
#include "ws.h"

namespace sendspin_server {

namespace {

uint8_t gPrivate[32];
uint8_t gPublic[32];
std::string gClientId;
WiFiServer gServer(kPort);
volatile bool gDrop = false;  // set by the web server task when a pairing changed, read by the serving task

class Hooks : public sp::SessionHooks {
public:
    explicit Hooks(WiFiClient& client) : client_(client), failed_(false) {}

    void sendText(const std::string& text) override { write(sp::wsFrame(sp::kOpText, (const uint8_t*)text.data(), text.size())); }
    void sendBinary(const uint8_t* data, size_t len) override { write(sp::wsFrame(sp::kOpBinary, data, len)); }
    int64_t nowMicros() override { return esp_timer_get_time(); }
    void randomBytes(uint8_t* out, size_t len) override { esp_fill_random(out, len); }
    void recordsChanged() override { sendspin_device::pairing::saveRecords(); }
    void writeRaw(const std::vector<uint8_t>& bytes) { write(bytes); }
    bool failed() const { return failed_; }

private:
    void write(const std::vector<uint8_t>& bytes) {
        size_t off = 0;
        uint32_t started = millis();
        while (off < bytes.size() && !failed_) {
            size_t n = client_.write(bytes.data() + off, bytes.size() - off);
            if (n == 0) {
                if (millis() - started > 2000 || !client_.connected()) failed_ = true;  // a server that does not read
                delay(2);
            } else {
                off += n;
            }
        }
    }

    WiFiClient& client_;
    bool failed_;
};

// Reads the HTTP request of the upgrade. @return false on a timeout, a closed socket or a request that is too long
bool readRequest(WiFiClient& client, std::string& request, std::string& rest) {
    uint32_t started = millis();
    request.clear();
    while (millis() - started < 5000 && client.connected()) {
        int avail = client.available();
        if (avail <= 0) {
            delay(5);
            continue;
        }
        uint8_t buf[256];
        int n = client.read(buf, avail < (int)sizeof(buf) ? avail : (int)sizeof(buf));
        if (n <= 0) continue;
        request.append((const char*)buf, (size_t)n);
        size_t end = request.find("\r\n\r\n");
        if (end != std::string::npos) {
            rest = request.substr(end + 4);
            request.resize(end + 4);
            return true;
        }
        if (request.size() > 4096) return false;
    }
    return false;
}

void serve(WiFiClient client) {
    client.setNoDelay(true);
    client.setTimeout(2);
    state::Link link;
    link.connected = true;
    link.phase = "handshaking";
    link.clientId = gClientId;
    state::publishLink(link);

    std::string request, rest;
    Hooks hooks(client);
    if (readRequest(client, request, rest)) {
        sp::WsAccept accepted = sp::wsAccept(request, kPath);
        hooks.writeRaw(std::vector<uint8_t>(accepted.response.begin(), accepted.response.end()));
        if (accepted.ok) {
            sp::Settings settings = state::settings();
            sp::SessionConfig cfg;
            cfg.name = settings.deviceName;
            cfg.productName = "esp-musicvisualizer";
            cfg.softwareVersion = FW_VERSION;
            memcpy(cfg.staticPrivate, gPrivate, 32);
            memcpy(cfg.staticPublic, gPublic, 32);
            cfg.allowUnpaired = settings.allowUnpaired;
            memcpy(cfg.pairingPsk, sendspin_device::pairing::pairingPsk(), 32);
            cfg.hasPairingPsk = true;
            cfg.records = &sendspin_device::pairing::records();
            if (sendspin_device::pairing::codeAvailable()) {  // the static pairing code needs the BOOT button: it opens the pairing window
                cfg.staticCode = sendspin_device::pairing::staticCode();
                cfg.window = &sendspin_device::pairing::window();
            }
            sp::Session session(cfg, hooks);
            sp::VisualizerRole viz(settings.request(), 24 * 1024);
            session.addRole(&viz);
            sp::WsReader reader(1 << 16);
            state::setVisualizer(&viz);  // takes the lock of the session by itself
            {
                state::Guard g(state::sessionMutex());
                session.start();
            }
            if (!rest.empty()) reader.feed((const uint8_t*)rest.data(), rest.size());
            uint32_t lastPublish = 0;
            uint32_t lastRx = millis();
            bool replaced = false;  // a new connection waits and this one was silent or asks for no playback: it is given up
            bool ended = false;
            while (!ended && client.connected() && !hooks.failed()) {
                if (gDrop) {  // a pairing was removed or the pairing key renewed on the page: the server has to connect again
                    gDrop = false;
                    break;
                }
                int avail = client.available();
                if (avail > 0) {
                    uint8_t buf[1024];
                    int n = client.read(buf, avail < (int)sizeof(buf) ? avail : (int)sizeof(buf));
                    if (n > 0) {
                        lastRx = millis();
                        reader.feed(buf, (size_t)n);
                    }
                } else {
                    delay(4);
                }
                while (!ended) {
                    sp::WsReader::Event e = reader.next();
                    if (e == sp::WsReader::None) break;
                    state::Guard g(state::sessionMutex());
                    if (e == sp::WsReader::Message) {
                        session.onMessage(reader.isText(), reader.data().data(), reader.data().size());
                    } else if (e == sp::WsReader::Ping) {
                        hooks.writeRaw(sp::wsFrame(sp::kOpPong, reader.data().data(), reader.data().size()));
                    } else if (e == sp::WsReader::Pong) {
                        // nothing to do
                    } else {
                        ended = true;  // a close frame or a violation of the framing
                    }
                    if (session.closed()) ended = true;
                }
                {
                    state::Guard g(state::sessionMutex());
                    session.tick();
                    if (session.closed()) ended = true;
                }
                // a server that was reachable a moment ago but whose frames stopped is found by the idle limit of the session
                uint32_t now = millis();
                if (now - lastPublish >= 500) {
                    lastPublish = now;
                    state::Guard g(state::sessionMutex());
                    static const char* names[] = {"idle", "waiting for server/init", "handshaking", "waiting for hello", "waiting for activation", "active", "closed"};
                    link.phase = names[(int)session.phase()];
                    link.server = session.serverName();
                    link.paired = session.paired();
                    link.awaitingGesture = session.awaitingGesture();
                    link.codeAttempt = session.codeAttempt();
                    link.role = session.roleActive();
                    link.playback = session.playback();
                    link.clock = session.hasClock();
                    link.frames = session.frames();
                    state::publishLink(link);
                }
                // a second server that connects meanwhile is turned away (one server at a time), unless the one that is served has gone quiet or only keeps the
                // connection open (the phone does, to show the state): a server that wants to play takes its place
                if (gServer.hasClient()) {
                    bool active, playback;
                    {
                        state::Guard g(state::sessionMutex());
                        active = session.phase() == sp::Session::Active;
                        playback = session.playback();
                    }
                    if (sendspin_device::newConnectionTakesOver(true, millis() - lastRx, active, playback)) {
                        replaced = true;
                        ended = true;  // the one that waits is accepted by the loop of the task
                    } else {
                        WiFiClient extra = gServer.available();
                        extra.stop();
                    }
                }
            }
            if (replaced) {
                link.lastClose = "replaced by a new connection (the old server was silent or asked for no playback)";
            } else if (session.closed()) {
                link.lastClose = session.closeReason();
            } else if (!client.connected()) {
                link.lastClose = "the server closed the connection";
            } else if (hooks.failed()) {
                link.lastClose = "the server does not read";
            } else {
                link.lastClose = "closed by the server";
            }
            state::setVisualizer(nullptr);  // the LED task does not read the role after this
        }
    }
    client.stop();
    link.connected = false;
    link.phase = "idle";
    link.role = link.playback = link.clock = false;
    state::publishLink(link);
}

void task(void*) {
    gServer.begin();
    gServer.setNoDelay(true);
    state::Link idle;
    idle.phase = "idle";
    idle.clientId = gClientId;
    state::publishLink(idle);
    while (true) {
        WiFiClient client = gServer.available();
        if (client) {
            serve(client);
        } else {
            delay(20);
        }
    }
}

}  // namespace

void dropConnection() { gDrop = true; }

const char* clientId() { return gClientId.c_str(); }

void start() {
    static bool started = false;
    if (started) return;
    started = true;
    sendspin_device::loadIdentity(gPrivate, gPublic);
    gClientId = sp::base64UrlEncode(gPublic, 32);
#if CONFIG_FREERTOS_UNICORE
    xTaskCreate(task, "sendspin", 12288, nullptr, 1, nullptr);
#else
    xTaskCreatePinnedToCore(task, "sendspin", 12288, nullptr, 1, nullptr, 0);
#endif
}

}  // namespace sendspin_server
