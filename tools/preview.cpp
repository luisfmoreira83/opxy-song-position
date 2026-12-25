// Draws the README's images with the extension's own code, as PPM files four times as large:
// c++ -std=c++11 -I<patched open-xy>/sdk/include tools/preview.cpp -o preview && ./preview images
#include "../song_text.h"
#include <cstdio>
#include <string>
using namespace song_text;
static unsigned short pixels[480 * 256];
static Frame frame = {13, 81, 2, 23, 64, true, pixels};
static void save(const std::string& path, u32 x0, u32 y0, u32 width, u32 height) {
    std::FILE* f = std::fopen(path.c_str(), "wb");
    std::fprintf(f, "P6 %u %u 255\n", width * 4, height * 4);
    for (u32 y = 0; y < height * 4; ++y) for (u32 x = 0; x < width * 4; ++x) {
        const u32 p = frame.pixel(x0 + x / 4, y0 + y / 4);
        const unsigned char c[3] = {static_cast<unsigned char>((p >> 11) * 255 / 31), static_cast<unsigned char>((p >> 5 & 63) * 255 / 63), static_cast<unsigned char>((p & 31) * 255 / 31)};
        std::fwrite(c, 1, 3, f);
    }
    std::fclose(f);
}
int main(int, char** argv) {
    const std::string folder = argv[1];
    static Bar bar;
    for (u32 i = 0; i <= settled; ++i) bar.draw(frame);
    save(folder + "/bar.ppm", 0, 190, 120, 30);
    for (unsigned short& p : pixels) p = 0;
    const u32 scenes[] = {1, 2, 3, 4, 7, 10, 11, 12, 36, 99};
    for (u32 i = 0; i < 10; ++i) {
        char number[12];
        const u32 length = print(scenes[i], number), middle = ink_middle(number, length), x = 4 + i * 24 + (18 * 8 - middle + 8) / 16;
        ring(frame, x * 16 + middle, 10 * 16 + digit_middle, red);
        write(frame, x, 10, number, length, red);
    }
    save(folder + "/scenes.ppm", 0, 0, 244, 28);
}
