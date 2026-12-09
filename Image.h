#pragma once

#include "Color.h"
#include <filesystem>
#include <vector>
#include <string_view>

class Image {
    std::vector<std::vector<RGBColor>> pixels{};
    int width{};
    int height{};

public:
    Image() = default;
    Image(int width, int height);
    void saveToPPM(std::string_view filename);

    RGBColor getPixel(int x, int y) const {return pixels[y][x];}
    void setPixel(int x, int y, RGBColor color);
};