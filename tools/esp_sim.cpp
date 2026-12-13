// The device without the device: the Sendspin client of the firmware (WebSocket endpoint, Noise, session) on a Linux TCP socket, for tests
// against a real server. Prints a line per second with what the strip would show.
//   esp_sim <port> [--no-unpaired]
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>

#include "sp_base64.h"
#include "curve25519.h"
#include "leds.h"
#include "role_visualizer.h"
#include "session.h"
#include "settings.h"
#include "ws.h"

namespace {

int64_t nowMicros() {
    return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

void fillRandom(uint8_t* out, size_t len) {
    std::ifstream f("/dev/urandom", std::ios::binary);
    f.read((char*)out, len);
}

struct Hooks : sp::SessionHooks {
    int fd = -1;
    void writeAll(const std::vector<uint8_t>& frame) {
        size_t off = 0;
        while (off < frame.size()) {
            ssize_t n = send(fd, frame.data() + off, frame.size() - off, MSG_NOSIGNAL);
            if (n <= 0) return;
            off += (size_t)n;
        }
    }
    void sendText(const std::string& t) override { writeAll(sp::wsFrame(sp::kOpText, (const uint8_t*)t.data(), t.size())); }
    void sendBinary(const uint8_t* d, size_t n) override { writeAll(sp::wsFrame(sp::kOpBinary, d, n)); }
    int64_t nowMicros() override { return ::nowMicros(); }
    void randomBytes(uint8_t* out, size_t len) override { fillRandom(out, len); }
};

}  // namespace

int main(int argc, char** argv) {
    int port = argc > 1 ? atoi(argv[1]) : 8928;
    bool unpaired = !(argc > 2 && strcmp(argv[2], "--no-unpaired") == 0);
    int server = socket(AF_INET, SOCK_STREAM, 0);
    int one = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons((uint16_t)port);
    if (bind(server, (sockaddr*)&addr, sizeof(addr)) != 0 || listen(server, 1) != 0) {
        perror("bind");
        return 2;
    }
    printf("LISTENING %d\n", port);
    fflush(stdout);
    int fd = accept(server, nullptr, nullptr);
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));

    // the HTTP request
    std::string request;
    while (request.find("\r\n\r\n") == std::string::npos && request.size() < 8192) {
        char buf[512];
        ssize_t n = recv(fd, buf, sizeof(buf), 0);
        if (n <= 0) return 3;
        request.append(buf, (size_t)n);
    }
    size_t end = request.find("\r\n\r\n") + 4;
    std::string rest = request.substr(end);
    sp::WsAccept accepted = sp::wsAccept(request.substr(0, end), "/sendspin");
    send(fd, accepted.response.data(), accepted.response.size(), MSG_NOSIGNAL);
    if (!accepted.ok) return 4;

    sp::Settings settings;
    settings.allowUnpaired = unpaired;
    sp::SessionConfig cfg;
    cfg.name = settings.deviceName;
    cfg.allowUnpaired = settings.allowUnpaired;
    fillRandom(cfg.staticPrivate, 32);
    sp::x25519Base(cfg.staticPublic, cfg.staticPrivate);
    Hooks hooks;
    hooks.fd = fd;
    sp::Session session(cfg, hooks);
    sp::VisualizerRole viz(settings.request(), 24 * 1024);
    session.addRole(&viz);
    sp::Renderer renderer;
    renderer.configure(settings);
    std::vector<sp::Rgb> leds;
    sp::WsReader reader(1 << 20);
    session.start();
    if (!rest.empty()) reader.feed((const uint8_t*)rest.data(), rest.size());
    int64_t lastStatus = 0;
    bool ended = false;
    while (!session.closed() && !ended) {
        pollfd p{fd, POLLIN, 0};
        if (poll(&p, 1, 20) > 0) {
            uint8_t buf[4096];
            ssize_t n = recv(fd, buf, sizeof(buf), 0);
            if (n <= 0) break;
            reader.feed(buf, (size_t)n);
        }
        while (!ended) {
            sp::WsReader::Event e = reader.next();
            if (e == sp::WsReader::None) break;
            if (e == sp::WsReader::Message) {
                session.onMessage(reader.isText(), reader.data().data(), reader.data().size());
            } else if (e == sp::WsReader::Ping) {
                hooks.writeAll(sp::wsFrame(sp::kOpPong, reader.data().data(), reader.data().size()));
            } else {
                ended = true;
            }
        }
        session.tick();
        int64_t now = nowMicros();
        if (now - lastStatus >= 1000000) {
            lastStatus = now;
            sp::VizView v = viz.view();
            renderer.render(v, viz.visualizing(), now, leds);
            printf("STATUS phase=%d server=%s role=%d playback=%d clock=%d loud=%d bins=%zu spec0=%d peak=%.2f frames=%u led0=%d,%d,%d\n", (int)session.phase(),
                   session.serverName().c_str(), session.roleActive(), session.playback(), session.hasClock(), v.loudness, v.spectrum.size(),
                   v.spectrum.empty() ? -1 : v.spectrum[0], v.peak, session.frames(), leds[0].r, leds[0].g, leds[0].b);
            fflush(stdout);
        }
    }
    printf("CLOSED %s\n", session.closeReason().c_str());
    fflush(stdout);
    close(fd);
    return 0;
}
