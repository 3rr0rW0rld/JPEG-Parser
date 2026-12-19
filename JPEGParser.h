#pragma once

#include <unordered_map>
#include <print>
#include <algorithm>

#include "ByteFileReader.h"
#include "HuffmanDecoder.h"
#include "IDCT.h"
#include "Image.h"
#include "Color.h"

enum class MarkerType : uint8_t{
    SOI = 0xD8,
    S0F0 = 0xC0,
    S0F2 = 0xC2,
    DHT = 0xC4,
    DQT = 0xDB,
    DAC = 0xCC,
    DRI = 0xDD,
    SOS = 0xDA,
    RSTn = 0xD0,
    APPn = 0xE0,
    COM = 0xFE,
    EOI = 0xD9
};

struct ColorComponentSpecs {
    int id {};

    int acEntropyCodingSelector {};
    int dcEntropyCodingSelector {};

    int horizontalSamplingRatio {};
    int verticalSamplingRatio {};

    int quantizationTableIndex {};
};

struct QuantizationTable {
    int id {};
    ByteArray values {};
};


inline int mod(int a, int b){

    if (a > 0) {
        return a % b;
    }

    return b + (a % b);
}


class JPEGParser {
private:
    ByteFileReader reader {};


    int width {};
    int height {};

    int samplePrecision {8};

    int nbColorComponents {3};

    int spectralSelectionStart {0};
    int spectralSelectionEnd {0};
    int precedingBitPosition {0};
    int currentBitPosition {0};

    std::unordered_map<int, ColorComponentSpecs> colorComponentSpecs {};

    std::vector<QuantizationTable> quantizationTables {};
    std::vector<HuffmanDecoder> huffmanDecoders {};

    bool onScan {false};

    std::array<std::vector<std::vector<int>>, 4> mcus {};
    std::array<std::vector<std::vector<int>>, 4> dequantizedMcus {};
    std::array<std::vector<MinimumCodedUnit>, 4> idctMcus {};


    std::array<int, 4> previousDCCoefficients {0, 0, 0, 0};

public:
    JPEGParser(std::string_view filePathName);
    ~JPEGParser() = default;

    void parseSegment();

    void parseStartOfScanHeader();
    void parseStartOfFrameHeader();
    void parseHuffmanTable();
    void parseQuantizationTable();

    void parseScan();
    void dequantize();
    void inverseDCT();
    
    Image reconstructImage() {
        Image result {width, height};
        
        std::vector<std::vector<YCbCrColor>> ycbcrPixels{};

        for (int h{}; h < height; ++h){
            ycbcrPixels.push_back(std::vector<YCbCrColor>{});
            for (int w{}; w < width; ++w) {
                (*(ycbcrPixels.end()-1)).push_back(YCbCrColor{});
            }
        }

        int mcuGridWidth {width / 8};
        int mcuGridHeight {height / 8};

        for (int h{}; h < height; ++h){
            for (int w{}; w < width; ++w) {
                
                //int yFrequency {colorComponentSpecs[1].horizontalSamplingRatio * colorComponentSpecs[1].verticalSamplingRatio};
                //int cbFrequency {colorComponentSpecs[2].horizontalSamplingRatio * colorComponentSpecs[2].verticalSamplingRatio};
                //int crFrequency {colorComponentSpecs[3].horizontalSamplingRatio * colorComponentSpecs[3].verticalSamplingRatio};

                //int maxFreq {std::max_element(yFreq, cbFrequency, crFrequency)};

                //int ySr {colorComponentSpecs[1].horizontalSamplingRatio};
                //int cbSr {colorComponentSpecs[2].horizontalSamplingRatio};
                //int crSr {colorComponentSpecs[3].horizontalSamplingRatio};

                int hY {colorComponentSpecs[1].horizontalSamplingRatio};
                int vY {colorComponentSpecs[1].verticalSamplingRatio};

                //std::println("{}; {}", h, w);

                int index { (w/8) + (h/8) * (mcuGridWidth) };

                int x_index { index % mcuGridWidth};
                int y_index { index / mcuGridWidth };
                
                int x_block_index { x_index % hY };
                int y_block_index { y_index % vY };

                int block_nb { hY * vY };
                int block_index { ((x_index / hY) + (y_index / vY) * (mcuGridWidth/ hY)) * block_nb + x_block_index + hY*y_block_index};
                std::println("BLOCK INDEX: {}; RES={}; w={}; h={}", index, block_index, w, h);

                int y = idctMcus[0][block_index][h % 8][w %8];


                
                int cb = idctMcus[1][(w/(8*hY)) + (h/(8*vY)) * (mcuGridWidth/hY)][(h / vY) % 8][(w / hY)%8];
                int cr = idctMcus[2][(w/(8*hY)) + (h/(8*vY)) * (mcuGridWidth/hY)][(h / vY) % 8][(w / hY)%8];
                //ycbcrPixels[h][w].cb = idctMcus[1][(w / 16) + (h / 16) * (mcuGridWidth/2)][h%8][w%8];
                //ycbcrPixels[h][w].cr = idctMcus[2][(w / 16) + (h / 16) * (mcuGridWidth/2)][h%8][w%8];

                ycbcrPixels[h][w].y = y;
                ycbcrPixels[h][w].cb = cb;
                ycbcrPixels[h][w].cr = cr;
            }
        }

        for (int h{}; h < height; ++h){
            for (int w{}; w < width; ++w) {
                result.setPixel(w, h, ycbcrToRgb(ycbcrPixels[h][w]));
            }
        }
        
        std::println("W={}; H={}", width, height);

        return result;
    }

    void skipSegment();

    bool isOnScan() const {return onScan;}

    int getWidth() const {return width;}
    int getHeight() const {return height;}
    int getNbColorComponents() const {return nbColorComponents;}
    const ColorComponentSpecs& getComponentSpec(int id) {return colorComponentSpecs[id];}
    const QuantizationTable& getQuantizationTable(int index) {return quantizationTables[index];}
    HuffmanDecoder& getHuffmanDecoder(int index) {return huffmanDecoders[index];}
    HuffmanDecoder& getHuffmanDecoder(bool isAC, int id);

    ByteFileReader& getReader() {return reader;}

    std::vector<int> getBlock(int componentId);

};