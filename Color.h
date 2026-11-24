#pragma once

struct RGBColor {
    int r {};
    int g {};
    int b {};
};

struct YCbCrColor {
    int y {};
    int cb {};
    int cr {};
};


YCbCrColor ycbcrToRgb(RGBColor rgb);
RGBColor rgbToYcbcr(YCbCrColor ycbcr);