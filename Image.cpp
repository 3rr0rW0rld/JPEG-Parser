#include "Image.h"
#include <fstream>


Image::Image(int width, int height):
    width{width}, height{height}
{

    for (int h{}; h < height; ++h){
        pixels.push_back(std::vector<RGBColor>{});
        for (int w{}; w < width; ++w) {
            (*(pixels.end()-1)).push_back(RGBColor{});
        }
    }

};

void Image::setPixel(int x, int y, RGBColor color){
    pixels[y][x] = color;
}

void Image::saveToPPM(std::string_view filename){
    std::ofstream file {};

    std::string path {"images/output/"};
    path += filename;
    path += ".ppm";

    file.open(path);

    if (file.is_open()){

        file << "P3\n";
        file << width << ' ' << height << '\n';
        file << "255" << '\n';

        for (int y{}; y < height; ++y){
            for (int x{}; x < width; ++x){

                RGBColor color {getPixel(x, y)};
                file << std::to_string(static_cast<int>(color.r)) << ' ';
                file << std::to_string(static_cast<int>(color.g)) << ' ';
                file << std::to_string(static_cast<int>(color.b)) << '\n';

            }
        }
    }



}