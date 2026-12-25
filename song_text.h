#pragma once
// The scene's number in a red ring, then "bar / bars", in one size on one line, at one place on every
// screen: against the right edge, above stock's bottom row.
#include <opxy/extension.hpp>
#include "digits.h"

namespace song_text {
using opxy::u8;
using opxy::u32;
using opxy::extensions::Frame;

struct Colour { u32 r, g, b; };                                        // 5, 6 and 5 bits
const Colour light = {25, 51, 25}, dark = {0, 0, 0};                   // stock's own text greys
const Colour red = {30, 15, 5}, dark_red = {17, 8, 3};                 // the second on light grounds
const u32 ring_size = 17, ring_gap = 3;
const u32 digit_top = 1, digit_height = 7, digit_middle = 74;          // the digits' lines in a cell; the middle in sixteenths

inline void dot(const Frame& frame, u32 x, u32 y, const Colour& ink, u32 coverage) {
    if (x >= Frame::width || y >= Frame::height) return;
    unsigned short& p = frame.pixel(x, y);
    const u32 rest = 15 - coverage;
    p = static_cast<unsigned short>(((ink.r * coverage + (p >> 11) * rest) / 15) << 11 |
                                    ((ink.g * coverage + (p >> 5 & 63) * rest) / 15) << 5 |
                                    (ink.b * coverage + (p & 31) * rest) / 15);
}

inline const Glyph* glyph(char c) {
    for (const Glyph& g : glyphs) if (g.character == c) return &g;
    return nullptr;
}
inline u32 coverage(const Glyph& g, u32 column, u32 row) {
    const char c = g.rows[row][column];
    return c >= 'a' ? static_cast<u32>(c - 'a') + 10 : c >= '0' ? static_cast<u32>(c - '0') : 0;
}
inline void write(const Frame& frame, u32 x, u32 y, const char* text, u32 length, const Colour& ink) {
    for (u32 i = 0; i < length; ++i) {
        const Glyph* g = glyph(text[i]);
        if (!g) continue;
        for (u32 row = 0; row < glyph_height; ++row) for (u32 column = 0; column < g->width; ++column)
            if (const u32 c = coverage(*g, column, row)) dot(frame, x + column, y + row, ink, c);
        x += g->width;
    }
}
inline u32 print(u32 value, char* text) {
    u32 length = 0, scale = 1;
    while (value / scale > 9) scale *= 10;
    for (; scale; scale /= 10) text[length++] = static_cast<char>('0' + value / scale % 10);
    return length;
}
// Digits in cells of one width, the 1 in the middle of its own, so nothing moves as they count.
const u32 digit_width = 6, space = 3, slash_width = 4;
inline void write_digits(const Frame& frame, u32 x, u32 y, const char* text, u32 length, const Colour& ink) {
    for (u32 i = 0; i < length; ++i) {
        const Glyph* g = glyph(text[i]);
        write(frame, x + i * digit_width + (g && g->width < digit_width ? (digit_width - g->width) / 2 : 0), y, text + i, 1, ink);
    }
}

// Where a text looks centred: the middle of its drawn pixels, in sixteenths from its left. An edge
// column counts by its strongest pixel, so a narrow 1 is not measured by its cell.
inline u32 ink_middle(const char* text, u32 length) {
    u32 x = 0, first = 0, last = 0;
    bool any = false;
    for (u32 i = 0; i < length; ++i) {
        const Glyph* g = glyph(text[i]);
        if (!g) continue;
        for (u32 column = 0; column < g->width; ++column, ++x) {
            u32 most = 0;
            for (u32 row = 0; row < glyph_height; ++row) if (coverage(*g, column, row) > most) most = coverage(*g, column, row);
            if (!most) continue;
            if (!any) first = x * 16 + 16 - most * 16 / 15;
            last = x * 16 + most * 16 / 15;
            any = true;
        }
    }
    return (first + last) / 2;
}
// A ring one pixel thick, centred on (x, y) in sixteenths of a pixel.
inline void ring(const Frame& frame, u32 x, u32 y, const Colour& ink) {
    const int radius = static_cast<int>(ring_size) * 8 - 12;  // to the middle of its line, a little in
    const u32 left = (x - ring_size * 8) / 16, top = (y - ring_size * 8) / 16;
    for (u32 v = top; v <= top + ring_size; ++v) for (u32 h = left; h <= left + ring_size; ++h) {
        const int dx = static_cast<int>(h * 16 + 8) - static_cast<int>(x), dy = static_cast<int>(v * 16 + 8) - static_cast<int>(y);
        int off = (dx * dx + dy * dy - radius * radius) / (2 * radius);  // from the circle, to first order
        if (off < 0) off = -off;
        const int c = off < 4 ? 15 : 15 - (off - 4) * 5 / 4;
        if (c > 0) dot(frame, h, v, ink, static_cast<u32>(c));
    }
}

// `number`, its cells' top at y, in a ring on `axis` (sixteenths of a pixel). Digits start on whole
// pixels: the ring takes half of what is left between their middle and the axis, a quarter pixel at most.
inline void ringed(const Frame& frame, u32 axis, u32 y, const char* number, u32 length, const Colour& ink) {
    const u32 middle = ink_middle(number, length), at = (axis - middle + 8) / 16;
    ring(frame, (at * 16 + middle + axis) / 2, y * 16 + digit_middle, ink);
    write(frame, at, y, number, length, ink);
}

const u32 ring_top = 163, right = 477;           // the place: the ring's top and the text's right edge
const u32 arranger = 47, column = 54;            // the arranger's page, and what its columns have room for
// Com, devices, routing, and the settings with their list: they go without.
inline bool menu(u32 page) { return page == 42 || page == 67 || page == 66 || page == 57 || page == 58 || page == 40; }

enum Ground { on_dark, on_light, hidden };
// Makes the box ready to draw in. Where the screen's drawing crosses it, it gets a ground of its own;
// a box over the screen covers it.
inline Ground prepare(const Frame& frame, u32 left, u32 width) {
    const u32 x0 = left - 2, x1 = left + width + 2, y0 = ring_top - 2, y1 = ring_top + ring_size + 2;
    const u32 ground = frame.pixel(x0, y0 + 1);
    bool clear = true;
    for (u32 x = x0; clear && x < x1; ++x) for (u32 y = y0 + 1; y < y1 - 1; ++y) clear = clear && frame.pixel(x, y) == ground;
    if (clear) return (ground >> 5 & 63) > 24 ? on_light : on_dark;
    if (frame.overlay != Frame::no_page) return hidden;
    for (u32 x = x0; x < x1; ++x) for (u32 y = y0; y < y1; ++y) dot(frame, x, y, dark, 15);
    return on_dark;
}
inline void draw(const Frame& frame) {
    if (frame.page == Frame::no_page || menu(frame.page) || !frame.bars) return;
    char bar[12], bars[12], number[12];
    const u32 before = print(frame.bar, bar), after = print(frame.bars, bars), count = print(frame.scene + 1, number);
    // Room for the last bar's digits, so nothing moves as the bars go by.
    const u32 width = 2 * (after * digit_width + space) + slash_width, whole = ring_size + ring_gap + width;
    const u32 slash = right - after * digit_width - space - slash_width;
    // The arranger's columns are narrow and its own circle shows the scene: a long text goes alone there.
    const bool with_ring = frame.page != arranger || whole <= column;
    const u32 room = with_ring ? whole : width;
    const Ground ground = prepare(frame, right - room, room);
    if (ground == hidden) return;
    const Colour& ink = ground == on_light ? dark : light;
    const u32 line = ring_top + (ring_size - digit_height) / 2 - digit_top;
    if (with_ring) ringed(frame, (right - whole) * 16 + ring_size * 8, line, number, count, ground == on_light ? dark_red : red);
    write_digits(frame, slash - space - before * digit_width, line, bar, before, ink);
    write(frame, slash, line, "/", 1, ink);
    write_digits(frame, right - after * digit_width, line, bars, after, ink);
}
}  // namespace song_text
