#include <iostream>
#include <print>

#include "JPEGParser.h"

int main(int argc, char* argv[]){

    std::string image_path {"images/input/"};

    std::string file_name {"profile"};
    if (argc > 1) {
        std::println("FIlename: {}", argv[1]);
        file_name = argv[1];
    }

    image_path += file_name;
    image_path += ".jpg";

    JPEGParser parser {image_path};
    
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

    //for (int i{}; i < 2; ++i){
        //const QuantizationTable& quantTable {parser.getQuantizationTable(i)};
        //std::println();
        //std::println("ID={}", quantTable.id);
        //for (int i{}; i < 64; ++i){
            //std::print("{} ", quantTable.values.getByte(i));
        //}
    //}
    //std::println();

    //for (int i{}; i < 4; ++i){
        //auto& hDecoder {parser.getHuffmanDecoder(i)};
        //hDecoder.print();
    //}



    parser.parseScan();

    std::println("Inverse DCT...");
    parser.inverseDCT();

    Image img {parser.reconstructImage()};
    img.saveToPPM("output-" + file_name);

}