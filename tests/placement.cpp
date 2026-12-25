#include "../song_text.h"
#include <cstdio>
using namespace song_text;
namespace {
unsigned short pixels[480 * 256], before[480 * 256];
Frame frame = {47, 81, 2, 23, 64, true, pixels};
int failures;
void check(bool ok, int line) { if (!ok) { std::printf("line %d\n", line); ++failures; } }
#define CHECK(x) check(x, __LINE__)
void box(u32 x0, u32 y0, u32 x1, u32 y1, unsigned short v) { for (u32 x = x0; x < x1; ++x) for (u32 y = y0; y < y1; ++y) frame.pixel(x, y) = v; }
void black() { box(0, 0, 480, 220, 0); }
void grey() { box(0, 0, 480, 220, 0xce79); }
// The arranger's layout: column lines, the patterns' row, the scene's box, a number and the menu.
void arranger_screen() {
    black();
    for (u32 x = 60; x < 480; x += 60) box(x - 1, 0, x + 1, 191, 0x6b6d);
    box(0, 95, 480, 125, 0xce79), box(213, 148, 263, 198, 0xce79), box(462, 164, 472, 177, 0xce79);
    for (u32 x = 19; x < 480; x += 132) box(x, 197, x + 40, 216, 0xce79);
}
void first_taken() { arranger_screen(); box(20, 170, 40, 172, 0xffff); }
void popup() { black(); box(0, 150, 480, 220, 0xffff); box(30, 205, 60, 210, 0); }
void crossed() { black(); box(0, 190, 480, 220, 0xffff); box(0, 205, 480, 206, 0); }
void full() { for (u32 i = 0; i < 480 * 256; ++i) pixels[i] = static_cast<unsigned short>(i * 7); }

struct Drawn { u32 n, left, right, top, bottom; };
Drawn changed() {
    Drawn d = {0, 480, 0, 220, 0};
    for (u32 x = 0; x < 480; ++x) for (u32 y = 0; y < 220; ++y) if (frame.pixel(x, y) != before[(479 - x) * 256 + y]) {
        ++d.n;
        if (x < d.left) d.left = x;
        if (x > d.right) d.right = x;
        if (y < d.top) d.top = y;
        if (y > d.bottom) d.bottom = y;
    }
    return d;
}
void keep() { for (u32 i = 0; i < 480 * 256; ++i) before[i] = pixels[i]; }
// Some frames of a screen, each drawn anew; what the last one's text changed.
Drawn frames(Bar& bar, u32 count, void (*screen)()) {
    for (; count; --count) { screen(); keep(); bar.draw(frame); }
    return changed();
}
bool within(const Drawn& d, u32 left, u32 right, u32 top, u32 bottom) {
    return d.n > 60 && d.left >= left && d.right < right && d.top >= top && d.bottom < bottom;
}
// The middle of what was drawn on black, across or down, by its edges' strongest pixels.
double middle(bool down) {
    double first = -1, last = 0;
    for (int i = 0; i < 40; ++i) {
        u32 most = 0;
        for (int k = 0; k < 40; ++k) { const u32 v = frame.pixel(down ? k : i, down ? i : k) >> 5 & 63; if (v > most) most = v; }
        if (!most) continue;
        if (first < 0) first = i + 1 - most / 63.;
        last = i + most / 63.;
    }
    return (first + last) / 2;
}
}
int main() {
    static Bar bar;
    // The arranger: in the first column, between its line and the edge, patterns above and menu below.
    CHECK(!frames(bar, settled, arranger_screen).n);
    CHECK(within(frames(bar, 1, arranger_screen), 1, 59, 161, 183));
    // The longest song's text still fits a column, without the ring.
    frame.bar = frame.bars = 380; CHECK(within(frames(bar, 1, arranger_screen), 1, 59, 161, 183));
    frame.bar = 23, frame.bars = 64;
    // Patterns there: gone at once, then in the next free column, where it stays.
    CHECK(!frames(bar, 1, first_taken).n);
    CHECK(within(frames(bar, 5 * settled + 1, first_taken), 61, 119, 161, 183));
    CHECK(within(frames(bar, 1, arranger_screen), 61, 119, 161, 183));
    // Any other screen: the lower left corner, dark ground or light, and there at once on return.
    frame.page = 13; CHECK(within(frames(bar, settled + 1, black), 3, 70, 199, 217));
    CHECK(within(frames(bar, 1, grey), 3, 70, 199, 217));
    frame.page = 47; CHECK(within(frames(bar, 1, arranger_screen), 61, 119, 161, 183));
    frame.page = 13; CHECK(within(frames(bar, 1, black), 3, 70, 199, 217));
    // A box over the screen hides it without moving it; a full screen never shows it.
    frame.overlay = 20; CHECK(!frames(bar, 9 * settled, popup).n);
    frame.overlay = 81; CHECK(within(frames(bar, 1, black), 3, 70, 199, 217));
    frame.page = 14; CHECK(!frames(bar, 9 * settled, full).n);
    frame.page = 81; CHECK(!frames(bar, 2 * settled, black).n);
    // An installed machine's screen: the corner too; crossed by its drawing, or full, on a ground of its own.
    frame.page = 82; CHECK(within(frames(bar, settled + 1, black), 3, 70, 199, 217));
    CHECK(within(frames(bar, 1, crossed), 2, 72, 198, 217));
    frame.page = 255; CHECK(!frames(bar, settled, full).n && within(frames(bar, 2 * settled, full), 2, 72, 198, 217));
    frame.overlay = 20; CHECK(!frames(bar, 9 * settled, full).n); frame.overlay = 81;
    frame.page = 15, frame.bars = 0; CHECK(!frames(bar, 2 * settled, black).n);
    // Nothing moves as the bars go by: the ring's pixels are the same at bar 1 and 64.
    frame.page = 13, frame.bars = 64, frame.bar = 1; frames(bar, 1, black); keep();
    frame.bar = 64; black(); bar.draw(frame);
    const Drawn moved = changed(); CHECK(moved.n && moved.left >= edge + ring_size + ring_gap);
    // Every scene's number: its drawn pixels' middle is its ring's, and it stays clear of the ring.
    const Colour white = {31, 63, 31};
    for (u32 scene = 1; scene <= 99; ++scene) {
        char number[12]; const u32 length = print(scene, number), at = ink_middle(number, length);
        black(); write(frame, 10, 10, number, length, white);
        const double across = middle(false), down = middle(true);
        static bool ink[40][40];
        for (u32 x = 0; x < 40; ++x) for (u32 y = 0; y < 40; ++y) ink[x][y] = (frame.pixel(x, y) >> 5 & 63) > 12;
        black(); ring(frame, 160 + at, 160 + digit_middle, white);
        const double x = middle(false) - across, y = middle(true) - down;
        CHECK(x < .15 && x > -.15 && y < .15 && y > -.15);
        for (u32 h = 0; h < 40; ++h) for (u32 v = 0; v < 40; ++v) CHECK(!ink[h][v] || (frame.pixel(h, v) >> 5 & 63) <= 12);
    }
    std::puts(failures ? "FAILED" : "PASS");
    return failures != 0;
}
