#include <iostream>
#include <print>

#include "JPEGParser.h"

int main(){
    JPEGParser parser {"images/input/sample-green-red-64x64-v2.jpg"};
    //JPEGParser parser {"images/input/sample-multicolor-image.jpg"};
    
    while (!parser.isOnScan()){
        parser.parseSegment();
    }

    std::println("JPEG INFO: ");
    std::println("Image dimensions: {}x{}", parser.getWidth(), parser.getHeight());

    for (int id{1}; id <= parser.getNbColorComponents(); ++id){
        const ColorComponentSpecs& spec {parser.getComponentSpec(id)};
        std::println();
        std::println("id={} dc={} ac={} h={} v={} qtId={}", spec.id, spec.dcEntropyCodingSelector, spec.acEntropyCodingSelector, spec.horizontalSamplingRatio, spec.verticalSamplingRatio, spec.quantizationTableIndex);
    }

    for (int i{}; i < 2; ++i){
        const QuantizationTable& quantTable {parser.getQuantizationTable(i)};
        std::println();
        std::println("ID={}", quantTable.id);
        for (int i{}; i < 64; ++i){
            std::print("{0:#x} ", quantTable.values.getByte(i));
        }
    }
    std::println();

    for (int i{}; i < 4; ++i){
        auto& hDecoder {parser.getHuffmanDecoder(i)};
        hDecoder.print();
    }



    parser.parseScan();

    std::println("Dequantization...");
    parser.dequantize();

    std::println("Inverse DCT...");
    parser.inverseDCT();

    Image img {parser.reconstructImage()};
    img.saveToPPM("output-7");

}