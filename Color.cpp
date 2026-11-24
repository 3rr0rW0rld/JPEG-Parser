#include "Color.h"


YCbCrColor ycbcrToRgb(RGBColor rgb){
    return YCbCrColor {
        static_cast<int>(0.299*rgb.r + 0.587*rgb.g + 0.114*rgb.b),
        static_cast<int>(-0.16875*rgb.r - 0.331260*rgb.g + 0.5*rgb.b),
        static_cast<int>(0.5*rgb.r - 0.41869*rgb.g - 0.08131*rgb.b)
    };
}

RGBColor rgbToYcbcr(YCbCrColor ycbcr){
    return RGBColor {
        static_cast<int>(ycbcr.y + 1.402*ycbcr.cr),
        static_cast<int>(ycbcr.y - 0.34413*ycbcr.cb - 0.71414*ycbcr.cr),
        static_cast<int>(ycbcr.y + 1.772*ycbcr.cb)
    };
}
