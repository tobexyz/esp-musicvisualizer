// The system log for the web UI: the newest lines in a buffer of fixed size, numbered, so that a page asks only for what is new.
#pragma once
#include <cstddef>
#include <cstdint>
#include <deque>
#include <string>

namespace sp {

class LogBuffer {
public:
    struct Chunk {
        std::string text;   // the lines, "seconds.milliseconds text\n"
        uint32_t next = 0;  // ask for this number the next time
        uint32_t lost = 0;  // lines the reader wanted that were pushed out of the buffer
        bool reset = false; // the reader's number is from a run before a restart: the text starts again at the first line
    };

    /// @param capacityBytes what the buffer may hold (the text and 16 bytes per line) @param maxLine characters per line, longer ones are cut
    explicit LogBuffer(size_t capacityBytes = 24000, size_t maxLine = 200);

    /// One or more lines (split at newlines; empty lines are dropped) with the time since the start in milliseconds.
    void add(uint32_t millis, const std::string& text);

    /// The number the next line gets.
    uint32_t next() const { return next_; }

    /// The lines from number @p seq on, as much as fits in @p maxBytes (at least one line, so that a reader always moves on).
    Chunk since(uint32_t seq, size_t maxBytes = 4000) const;

    /// Drops the lines; the numbering goes on.
    void clear();

private:
    struct Line {
        std::string text;
    };
    void addLine(uint32_t millis, std::string text);

    size_t capacity_, maxLine_, used_ = 0;
    uint32_t next_ = 0;
    std::deque<Line> lines_;  // the newest lines; the number of lines_.front() is next_ - lines_.size()
};

}  // namespace sp
