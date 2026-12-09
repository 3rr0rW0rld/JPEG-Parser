#pragma once

struct RGBColor {
    double r {};
    double g {};
    double b {};
};

struct YCbCrColor {
    double y {};
    double cb {};
    double cr {};
};


RGBColor ycbcrToRgb(YCbCrColor rgb);
YCbCrColor rgbToYcbcr(RGBColor ycbcr);