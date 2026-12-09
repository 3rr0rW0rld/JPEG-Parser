#include "Color.h"

#include <algorithm>

YCbCrColor rgbToYcbcr(RGBColor rgb){
    return YCbCrColor {
        0.299*rgb.r + 0.587*rgb.g + 0.114*rgb.b,
        -0.16875*rgb.r - 0.331260*rgb.g + 0.5*rgb.b,
        0.5*rgb.r - 0.41869*rgb.g - 0.08131*rgb.b
    };
}

RGBColor ycbcrToRgb(YCbCrColor ycbcr){
    RGBColor color {
        ycbcr.y + 1.402 * (ycbcr.cr - 128.0),
        ycbcr.y - 0.34413*(ycbcr.cb - 128.0) - 0.71414*(ycbcr.cr - 128.0),
        ycbcr.y + 1.772*(ycbcr.cb-128.0)
    };

    color.r = std::clamp(color.r, 0.0, 255.0);
    color.g = std::clamp(color.g, 0.0, 255.0);
    color.b = std::clamp(color.b, 0.0, 255.0);

    return color;

}
