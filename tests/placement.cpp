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
// One frame of a screen; what the text changed.
Drawn shown(void (*screen)()) { screen(); keep(); draw(frame); return changed(); }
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
    // The arranger: in its last column, above the menu. The longest song's text fits too, without the ring.
    frame.bar = 3, frame.bars = 8; CHECK(within(shown(arranger_screen), 420, 480, 161, 182));
    frame.bar = frame.bars = 380; CHECK(within(shown(arranger_screen), 420, 480, 161, 182));
    frame.bar = 23, frame.bars = 64;
    // The same place on every screen, stock's or an installed machine's, light or dark, and with its
    // drawing there: then on a ground of its own.
    const u32 places[] = {0, 2, 13, 32, 82, 255};
    for (u32 page : places) {
        frame.page = page;
        const Drawn on_black = shown(black), on_grey = shown(grey), on_full = shown(full);
        CHECK(within(on_black, 410, 480, 163, 181) && on_black.right >= 475);
        CHECK(on_grey.left == on_black.left && on_grey.right == on_black.right);
        CHECK(within(on_full, 408, 480, 161, 182) && on_full.left < on_black.left && frame.pixel(478, 170) == 0);
    }
    // Never on a menu, without a page or a bar, or under a box over the screen.
    const u32 without[] = {40, 42, 57, 58, 66, 67, 81};
    for (u32 page : without) { frame.page = page; CHECK(!shown(black).n); }
    frame.page = 13, frame.bars = 0; CHECK(!shown(black).n); frame.bars = 64;
    frame.overlay = 20; CHECK(!shown(full).n && shown(black).n); frame.overlay = 81;
    // Nothing but the bar's own digits moves as the bars go by: the ring, the "/" and the length stay.
    const u32 lengths[] = {8, 64, 128};
    for (u32 bars : lengths) {
        const u32 digits = bars > 99 ? 3 : bars > 9 ? 2 : 1, slash = right - digits * digit_width - space - slash_width;
        frame.bars = bars, frame.bar = 1; const u32 left = shown(black).left; keep();
        frame.bar = bars; black(); draw(frame);
        const Drawn moved = changed(); CHECK(moved.n && moved.left >= left + ring_size && moved.right < slash);
    }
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
        // Drawn on an axis, the ring stays within a quarter pixel of it.
        black(); ringed(frame, 18 * 16 + 8, 10, number, length, white);
        CHECK(middle(false) > 18.1 && middle(false) < 18.9);
    }
    std::puts(failures ? "FAILED" : "PASS");
    return failures != 0;
}
