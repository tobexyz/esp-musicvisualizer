#include "log_buffer.h"

#include <cstdio>

namespace sp {

namespace {
const size_t kLineOverhead = 16;  // what a line costs besides its text (the deque node, the string)
}

LogBuffer::LogBuffer(size_t capacityBytes, size_t maxLine) : capacity_(capacityBytes), maxLine_(maxLine) {}

void LogBuffer::add(uint32_t millis, const std::string& text) {
    size_t start = 0;
    while (start <= text.size()) {
        size_t end = text.find('\n', start);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(start, end - start);
        while (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) addLine(millis, line);
        start = end + 1;
    }
}

void LogBuffer::addLine(uint32_t millis, std::string text) {
    // colour codes of the system messages (ESC [ ... letter) are dropped
    std::string plain;
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == '\x1b' && i + 1 < text.size() && text[i + 1] == '[') {
            size_t j = i + 2;
            while (j < text.size() && (unsigned char)text[j] >= 0x30 && (unsigned char)text[j] <= 0x3f) j++;  // the digits and ;
            if (j < text.size()) {
                i = j;
                continue;
            }
        }
        plain += text[i];
    }
    text = plain;
    for (char& c : text) {
        if ((unsigned char)c < 0x20 && c != '\t') c = '?';
    }
    if (text.size() > maxLine_) text = text.substr(0, maxLine_) + "...";
    char stamp[24];
    snprintf(stamp, sizeof stamp, "%lu.%03lu ", (unsigned long)(millis / 1000), (unsigned long)(millis % 1000));
    std::string line = std::string(stamp) + text + "\n";
    used_ += line.size() + kLineOverhead;
    lines_.push_back({std::move(line)});
    next_++;
    while (used_ > capacity_ && lines_.size() > 1) {
        used_ -= lines_.front().text.size() + kLineOverhead;
        lines_.pop_front();
    }
}

LogBuffer::Chunk LogBuffer::since(uint32_t seq, size_t maxBytes) const {
    Chunk c;
    const uint32_t first = next_ - (uint32_t)lines_.size();
    if (seq > next_) {
        c.reset = true;
        seq = first;
    }
    if (seq < first) {
        c.lost = first - seq;
        seq = first;
    }
    uint32_t n = seq;
    for (size_t i = seq - first; i < lines_.size(); i++) {
        const std::string& t = lines_[i].text;
        if (!c.text.empty() && c.text.size() + t.size() > maxBytes) break;
        c.text += t;
        n++;
    }
    c.next = n;
    return c;
}

void LogBuffer::clear() {
    lines_.clear();
    used_ = 0;
}

}  // namespace sp
