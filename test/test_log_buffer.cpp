#include <string>

#include "check.h"
#include "log_buffer.h"

using sp::LogBuffer;

TEST(log_lines_get_the_time_and_a_newline) {
    LogBuffer log(1000);
    log.add(12345, "Wi-Fi: up");
    log.add(61007, "second");
    LogBuffer::Chunk c = log.since(0);
    CHECK_EQ(c.text, std::string("12.345 Wi-Fi: up\n61.007 second\n"));
    CHECK_EQ((int)c.next, 2);
    CHECK_EQ((int)c.lost, 0);
    CHECK(!c.reset);
}

TEST(log_time_pads_the_milliseconds) {
    LogBuffer log(1000);
    log.add(5, "a");
    log.add(3600000u + 2050u, "b");
    CHECK_EQ(log.since(0).text, std::string("0.005 a\n3602.050 b\n"));
}

TEST(log_since_returns_only_the_new_lines) {
    LogBuffer log(1000);
    log.add(1000, "one");
    log.add(2000, "two");
    LogBuffer::Chunk first = log.since(0);
    log.add(3000, "three");
    LogBuffer::Chunk more = log.since(first.next);
    CHECK_EQ(more.text, std::string("3.000 three\n"));
    CHECK_EQ((int)more.next, 3);
    LogBuffer::Chunk none = log.since(more.next);
    CHECK_EQ(none.text, std::string(""));
    CHECK_EQ((int)none.next, 3);
}

TEST(log_text_with_several_lines_is_split_and_empty_lines_are_dropped) {
    LogBuffer log(1000);
    log.add(1000, "a\r\n\nb\n");
    CHECK_EQ(log.since(0).text, std::string("1.000 a\n1.000 b\n"));
    CHECK_EQ((int)log.next(), 2);
    log.add(2000, "");
    log.add(2000, "\n");
    CHECK_EQ((int)log.next(), 2);
}

TEST(log_long_lines_are_cut_and_control_characters_replaced) {
    LogBuffer log(1000, 10);
    log.add(1000, "0123456789ABCDEF");
    log.add(1000, std::string("a\x01" "b\tc"));
    CHECK_EQ(log.since(0).text, std::string("1.000 0123456789...\n1.000 a?b\tc\n"));
    LogBuffer exact(1000, 10);
    exact.add(1000, "0123456789");
    CHECK_EQ(exact.since(0).text, std::string("1.000 0123456789\n"));
}

TEST(log_the_oldest_lines_leave_when_the_buffer_is_full_and_the_reader_is_told) {
    LogBuffer log(150);  // each of these lines costs 17 bytes of text plus 16 of bookkeeping
    for (int i = 0; i < 10; i++) {
        char t[20];
        snprintf(t, sizeof t, "line number %02d", i);
        log.add(1000, t);
    }
    CHECK_EQ((int)log.next(), 10);
    LogBuffer::Chunk c = log.since(0);
    CHECK(c.lost > 0);
    CHECK(c.lost < 10);
    CHECK(c.text.find("line number 09") != std::string::npos);
    CHECK(c.text.find("line number 00") == std::string::npos);
    CHECK_EQ((int)c.next, 10);
    // the lines that are kept are the newest ones, without a gap
    int kept = 10 - (int)c.lost;
    int count = 0;
    for (char ch : c.text) count += ch == '\n';
    CHECK_EQ(count, kept);
    // a reader that is up to date loses nothing
    CHECK_EQ((int)log.since(10).lost, 0);
}

TEST(log_lost_counts_exactly_the_lines_that_are_gone) {
    LogBuffer log(110);  // a line "0.000 ab0\n" is 10 bytes and costs 26 with its bookkeeping: four lines cost 104, five 130 > 110
    for (int i = 0; i < 5; i++) log.add(0, std::string("ab") + (char)('0' + i));
    LogBuffer::Chunk c = log.since(0);
    CHECK_EQ((int)c.lost, 1);
    CHECK_EQ(c.text, std::string("0.000 ab1\n0.000 ab2\n0.000 ab3\n0.000 ab4\n"));
    // a reader that wanted line 3 onward loses nothing
    LogBuffer::Chunk d = log.since(3);
    CHECK_EQ((int)d.lost, 0);
    CHECK_EQ(d.text, std::string("0.000 ab3\n0.000 ab4\n"));
    // a reader at line 1 lost line 0 only
    CHECK_EQ((int)log.since(1).lost, 0);
    CHECK_EQ((int)log.since(0).lost, 1);
}

TEST(log_a_reader_gets_at_most_the_limit_and_comes_back_for_the_rest) {
    LogBuffer log(10000);
    for (int i = 0; i < 6; i++) log.add(0, "0123456789");  // each line is 6 + 10 + 1 = 17 bytes of text
    LogBuffer::Chunk a = log.since(0, 40);                  // two lines fit
    CHECK_EQ((int)a.text.size(), 34);
    CHECK_EQ((int)a.next, 2);
    LogBuffer::Chunk b = log.since(a.next, 40);
    CHECK_EQ((int)b.next, 4);
    LogBuffer::Chunk c = log.since(b.next, 40);
    CHECK_EQ((int)c.next, 6);
    // a limit below one line still returns one line, so that a reader always advances
    LogBuffer::Chunk d = log.since(0, 5);
    CHECK_EQ((int)d.next, 1);
    CHECK_EQ((int)d.text.size(), 17);
}

TEST(log_a_reader_from_before_a_restart_starts_again) {
    LogBuffer log(1000);
    log.add(1000, "x");
    log.add(2000, "y");
    LogBuffer::Chunk c = log.since(57);  // the page remembers 57 from the run before the restart
    CHECK(c.reset);
    CHECK_EQ(c.text, std::string("1.000 x\n2.000 y\n"));
    CHECK_EQ((int)c.next, 2);
    CHECK(!log.since(2).reset);  // exactly up to date is no restart
}

TEST(log_clear_empties_the_buffer_and_keeps_counting) {
    LogBuffer log(1000);
    log.add(1000, "x");
    log.add(2000, "y");
    log.clear();
    CHECK_EQ(log.since(0).text, std::string(""));
    CHECK_EQ((int)log.next(), 2);
    log.add(3000, "z");
    LogBuffer::Chunk c = log.since(2);
    CHECK_EQ(c.text, std::string("3.000 z\n"));
    CHECK_EQ((int)c.lost, 0);
    // a reader that had not seen lines 0 and 1 is told that they are gone
    CHECK_EQ((int)log.since(0).lost, 2);
}

static int lineCount(const std::string& text) {
    int n = 0;
    for (char c : text) n += c == '\n';
    return n;
}

TEST(log_the_capacity_is_exact_in_bytes_with_16_for_each_line) {
    // a line "0.000 ab0\n" is 10 bytes and costs 26: four lines cost 104
    LogBuffer exact(104);
    for (int i = 0; i < 4; i++) exact.add(0, std::string("ab") + (char)('0' + i));
    CHECK_EQ(lineCount(exact.since(0).text), 4);
    exact.add(0, "ab4");
    CHECK_EQ(lineCount(exact.since(0).text), 4);
    LogBuffer roomy(129);  // five lines cost 130
    for (int i = 0; i < 5; i++) roomy.add(0, std::string("ab") + (char)('0' + i));
    CHECK_EQ(lineCount(roomy.since(0).text), 4);
}

TEST(log_the_newest_line_stays_even_when_it_is_bigger_than_the_buffer) {
    LogBuffer tiny(10, 200);
    tiny.add(0, "a line that does not fit");
    CHECK_EQ(tiny.since(0).text, std::string("0.000 a line that does not fit\n"));
    tiny.add(0, "next");
    CHECK_EQ(tiny.since(0).text, std::string("0.000 next\n"));
}

TEST(log_the_limit_of_a_chunk_is_inclusive) {
    LogBuffer log(10000);
    for (int i = 0; i < 3; i++) log.add(0, "0123456789");  // 17 bytes each
    CHECK_EQ((int)log.since(0, 34).next, 2);
    CHECK_EQ((int)log.since(0, 33).next, 1);
}

TEST(log_clear_gives_the_room_back) {
    LogBuffer log(104);
    for (int i = 0; i < 4; i++) log.add(0, std::string("ab") + (char)('0' + i));
    log.clear();
    for (int i = 0; i < 4; i++) log.add(0, std::string("cd") + (char)('0' + i));
    CHECK_EQ(lineCount(log.since(4).text), 4);
    CHECK_EQ((int)log.since(4).lost, 0);
}

TEST(log_colour_codes_of_the_system_messages_are_dropped) {
    LogBuffer log(1000);
    log.add(0, "\x1b[0;31mE (1234) wifi: failed\x1b[0m");
    CHECK_EQ(log.since(0).text, std::string("0.000 E (1234) wifi: failed\n"));
    LogBuffer other(1000);
    other.add(0, "a\x1b[1;32;40mb");   // several parameters
    other.add(0, "tail\x1b[");         // an unfinished code at the end is not a code
    other.add(0, "x\x1by1z");          // ESC alone is no code
    other.add(0, "a[0mb");              // a bracket alone is no code
    CHECK_EQ(other.since(0).text, std::string("0.000 ab\n0.000 tail?[\n0.000 x?y1z\n0.000 a[0mb\n"));
    // the colour codes do not count for the length of the line
    LogBuffer cut(1000, 5);
    cut.add(0, "\x1b[0;31m12345\x1b[0m");
    CHECK_EQ(cut.since(0).text, std::string("0.000 12345\n"));
}
