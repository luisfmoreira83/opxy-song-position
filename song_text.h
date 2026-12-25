#pragma once
// The scene's number in a red ring, then "bar / bars", in one size on one line; and where on a screen
// it goes: only where a whole cell is one colour, so it never covers anything of stock's screens.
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
inline u32 width_of(const char* text, u32 length) {
    u32 width = 0;
    for (u32 i = 0; i < length; ++i) if (const Glyph* g = glyph(text[i])) width += g->width;
    return width;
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
inline u32 print(u32 bar, u32 bars, char* text) {  // at most 23 characters
    u32 length = print(bar, text);
    for (const char* s = " / "; *s; ++s) text[length++] = *s;
    return length + print(bars, text + length);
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

const u32 pages = 256, arranger = 47;            // stock's end at 80, installed machines' start at 82
const u32 columns = 8, edge = 3, settled = 12;   // stock's eight columns of 60; frames a cell must stay empty
const u8 rows[] = {199, 163, 4};                 // the rings' tops, the lowest preferred; the arranger's own is 163
const u32 row_count = sizeof(rows);

class Bar {
    u8 cells[pages];                             // a screen's cell, 1 + its number, once settled on
    u32 page, trial, frames, hidden, wait;

    // A row's columns from the left, then its right edge. The arranger's columns are drawn: centred in them.
    static u32 left(u32 page, u32 cell, u32 width) {
        const u32 column = cell % (columns + 1);
        return column == columns ? Frame::width - edge - 1 - width : column * 60 + (page == arranger ? (60 - width) / 2 : edge);
    }
    static u32 top(u32 cell) { return rows[cell / (columns + 1)]; }
    static bool empty(const Frame& frame, u32 cell, u32 width) {
        const u32 x0 = left(frame.page, cell, width), y0 = top(cell);
        if (x0 + width + 2 > Frame::width) return false;
        const u32 ground = frame.pixel(x0 - 2, y0 - 2);
        for (u32 x = x0 - 2; x < x0 + width + 2; x += 2)
            for (u32 y = y0 - 2; y < y0 + ring_size + 2; y += 2)
                if (frame.pixel(x, y) != ground) return false;
        return true;
    }
    static u32 find(const Frame& frame, u32 width) {
        const u32 first = frame.page == arranger ? 1 : 0;
        for (u32 r = 0; r < row_count; ++r) for (u32 c = 0; c <= columns; ++c) {
            // The row's left, its right edge, then between.
            const u32 cell = (r + first) % row_count * (columns + 1) + (first ? c : c == 0 ? 0 : c == 1 ? columns : c - 1);
            if (empty(frame, cell, width)) return cell + 1;
        }
        return 0;
    }

public:
    constexpr Bar() : cells(), page(pages), trial(0), frames(0), hidden(0), wait(0) {}
    // A screen keeps its cell; one that stays covered by the screen itself is given up for another.
    // An installed machine's own screen always has the text: where its drawing crosses the cell, or
    // leaves none, on a small ground of its own.
    void draw(const Frame& frame) {
        if (frame.page >= pages || frame.page == Frame::no_page || !frame.bars) return;
        if (frame.page != page) page = frame.page, trial = frames = hidden = wait = 0;
        char text[24], number[12];
        // Room for the last bar's text, so nothing moves as the bars go by.
        const u32 width = width_of(text, print(frame.bars, frame.bars, text)), whole = ring_size + ring_gap + width;
        // The arranger's columns are narrow and its own circle shows the scene: a long text goes alone there.
        const bool ringed = page != arranger || whole <= 60 - 2 * edge;
        const u32 room = ringed ? whole : width;
        const bool machine = page > Frame::no_page, alone = frame.overlay == Frame::no_page;
        bool covered = false;
        if (cells[page] && !empty(frame, cells[page] - 1u, room)) {
            if (!alone) return;
            const bool long_since = ++hidden >= 4 * settled;
            if (machine) {
                covered = true;
                if (long_since)
                    if (const u32 found = find(frame, room)) cells[page] = static_cast<u8>(found), covered = false, hidden = 0;
            } else {
                if (!long_since) return;
                cells[page] = 0;
            }
        } else hidden = 0;
        if (!cells[page]) {
            const u32 found = find(frame, room);
            ++wait;
            if (!found || found != trial) trial = found, frames = 0;
            else ++frames;
            if (found && frames >= settled) cells[page] = static_cast<u8>(found);
            else if (machine && alone && wait >= 2 * settled) cells[page] = 1, covered = true;  // no room: the lower left corner
            else return;
            frames = hidden = wait = 0;
        }
        const u32 cell = cells[page] - 1u, y = top(cell), line = y + (ring_size - digit_height) / 2 - digit_top;
        u32 x = left(page, cell, room);
        if (covered)
            for (u32 h = x - 1; h < x + room + 2; ++h) for (u32 v = y - 1; v < y + ring_size + 1; ++v) dot(frame, h, v, dark, 15);
        const bool bright = (frame.pixel(x, y) >> 5 & 63) > 24;
        if (ringed) {
            const u32 length = print(frame.scene + 1, number), middle = ink_middle(number, length);
            const u32 at = x + ((ring_size + 1) * 8 - middle + 8) / 16;
            ring(frame, at * 16 + middle, line * 16 + digit_middle, bright ? dark_red : red);
            write(frame, at, line, number, length, bright ? dark_red : red);
            x += ring_size + ring_gap;
        }
        write(frame, x, line, text, print(frame.bar, frame.bars, text), bright ? dark : light);
    }
};
}  // namespace song_text
