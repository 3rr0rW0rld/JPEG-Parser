#include "JPEGParser.h"
#include "utils.h"

#include <print>

JPEGParser::JPEGParser(std::string_view filePathName){
    reader.loadFile(filePathName);
}

void JPEGParser::skipSegment() {
    int headerLength {reader.readBytes(2)};
    reader.readBytes(headerLength-2);
}

void JPEGParser::parseSegment(){
    ByteArray markerBytes {reader.readBytes(2)};
    std::println("{0:#x}", static_cast<int>(markerBytes));

    MarkerType markerType {markerBytes.getByte(1)};

    switch (markerType){

    case MarkerType::SOS:
        parseStartOfScanHeader();
        break;

    case MarkerType::S0F0:
        parseStartOfFrameHeader();
        break;

    case MarkerType::DQT:
        parseQuantizationTable();
        break;

    case MarkerType::DHT:
        parseHuffmanTable();
        break;

    case MarkerType::SOI:
        break;
    case MarkerType::EOI:
        break;

    default:
        skipSegment();
        
    };
}

void JPEGParser::parseHuffmanTable(){
    int headerLength {reader.readBytes(2)};

    int tableInfo {reader.readByte()};
    bool isAC {static_cast<bool>(tableInfo >> 4)};
    int id {tableInfo & 0x0F};
    
    ByteArray codeByLength {reader.readBytes(16)};

    std::array<ByteArray, 16> codes {};
    for (int i {}; i < 16; ++i){
        codes[i] = reader.readBytes(codeByLength.getByte(i));
    }
    
    huffmanDecoders.push_back(HuffmanDecoder{ HuffmanTable{id, isAC, codes} });

}

void JPEGParser::parseQuantizationTable(){
    int headerLength {reader.readBytes(2)};

    int id {reader.readByte()};
    ByteArray quantizationValues {reader.readBytes(64)};

    quantizationTables.push_back(QuantizationTable {id, quantizationValues});
}

void JPEGParser::parseStartOfScanHeader(){
    onScan = true;

    int headerLength {reader.readBytes(2)};

    nbColorComponents = reader.readByte();

    for (int i {}; i < nbColorComponents; ++i){
        int id {reader.readByte()};
        if (colorComponentSpecs.find(id) == colorComponentSpecs.end()){
            colorComponentSpecs.insert({id, ColorComponentSpecs{id}});
        }

        byte entropyCodingSelector {reader.readByte()};
        colorComponentSpecs[id].dcEntropyCodingSelector = entropyCodingSelector >> 4;
        colorComponentSpecs[id].acEntropyCodingSelector = entropyCodingSelector & 0x0F;
    }

    spectralSelectionStart = reader.readByte();
    spectralSelectionEnd = reader.readByte();
    byte bitPosition {reader.readByte()};

    precedingBitPosition = bitPosition >> 4;
    currentBitPosition = bitPosition & 0x0F;

}

void JPEGParser::parseStartOfFrameHeader(){
    int headerLength {reader.readBytes(2)};
 
    samplePrecision = reader.readByte();
    height = reader.readBytes(2);
    width = reader.readBytes(2);
    nbColorComponents = reader.readByte();

    for (int i {}; i < nbColorComponents; ++i){
        int id {reader.readByte()};
        if (colorComponentSpecs.find(id) == colorComponentSpecs.end()){
            colorComponentSpecs.insert({id, ColorComponentSpecs{id}});
        }

        byte samplingRatio {reader.readByte()};
        colorComponentSpecs[id].horizontalSamplingRatio = samplingRatio >> 4;
        colorComponentSpecs[id].verticalSamplingRatio = samplingRatio & 0x0F;

        colorComponentSpecs[id].quantizationTableIndex = reader.readByte();
    }
    std::println("Sample precision: {} bits", samplePrecision);
    
}

HuffmanDecoder& JPEGParser::getHuffmanDecoder(bool isAC, int id){
    for (auto& decoder : huffmanDecoders){
        if (decoder.isACTable() == isAC && decoder.getID() == id){
            return decoder;
        }
    }

    return huffmanDecoders[0];
}

std::vector<int> JPEGParser::getBlock(int componentId){
    std::vector<int> block {};

    int dcId {getComponentSpec(componentId).dcEntropyCodingSelector};
    int acId {getComponentSpec(componentId).acEntropyCodingSelector};

    HuffmanDecoder& dcDecoder {getHuffmanDecoder(false, dcId)};
    HuffmanDecoder& acDecoder {getHuffmanDecoder(true, acId)};
    
    while (!(dcDecoder.hasReachedCode())){
        bool bit {reader.readBit()};
        dcDecoder.findCode(bit);
    }
    
    byte category {dcDecoder.getCode()};

    int delta {0};
    if (category > 0){
        bool isNegative {reader.readBit() == 0};
        int residue {reader.readBits(category - 1)};
        //std::println("Negative: {}, Residue: {}", isNegative, residue);

        if (isNegative) {
            delta = residue - ((1 << (category))-1);
        }
        else {
            delta = (1 << (category-1)) + residue;
        }
    }

    int dcCoefficient {delta + previousDCCoefficients[componentId-1]};

    //std::println("AC={} DC={}", acId, dcId);
    //std::println();

    //if (componentId == 1){
        //std::println("Y");
    //}
    //else if (componentId == 2){
        //std::println("Cb");
    //}
    //else if (componentId == 3){
        //std::println("Cr");
    //}

    //std::println("DC: {}", dcCoefficient);
    //std::println("Category: {}", category);
    //std::println();
    block.push_back(dcCoefficient*static_cast<int>(getQuantizationTable(colorComponentSpecs[componentId].quantizationTableIndex).values.getByte(0)));
    previousDCCoefficients[componentId-1] = dcCoefficient;


    while (block.size() < 64){

        int encodedCode {};
        int length {};

        while (!(acDecoder.hasReachedCode())){

            // Byte stuffing
            if (reader.endOfByte() && reader.getCurrentByte() == 0xFF){
                reader.readByte();

                if (reader.getCurrentByte() != 0x00) {
                    // Found last block
                    return std::vector<int>{};
                }
            }

            bool bit {reader.readBit()};
            encodedCode <<= 1;
            encodedCode |= bit;
            ++length;
            acDecoder.findCode(bit);
        }

        byte acHuffmanCode {acDecoder.getCode()};

        if (acHuffmanCode == 0xF0){
            // 16 continuous zeroes

            for (int i {}; i < 16; ++i){
                block.push_back(0);
            }
        }
        else if (acHuffmanCode == 0x00){
            // END OF BLOCK / EOB

            while (block.size() < 64){
                block.push_back(0);
            }
        }
        else{
            int run {acHuffmanCode >> 4};
            int category {acHuffmanCode & 0x0F};

            bool isNegative {reader.readBit() == 0};
            int residue {reader.readBits(category - 1)};

            int acCoefficient {};

            if (isNegative) {
                acCoefficient = residue - ((1 << (category))-1);
            }
            else {
                acCoefficient = (1 << (category-1)) + residue;
            }

            for (int i {}; i < run; ++i){
                block.push_back(0);
            }
            acCoefficient *= getQuantizationTable(colorComponentSpecs[componentId].quantizationTableIndex).values.getByte(block.size());
            block.push_back(acCoefficient);
        }

    }
    
    return block;

}

void JPEGParser::parseScan(){
    
    while (!reader.hasEnded()){

        //std::println();
        //std::println("-----------------");
        //std::println("BLOCK");
        for (int c{1}; c <= nbColorComponents; ++c){
            int id {colorComponentSpecs[c].id};
            int nBlocks {colorComponentSpecs[c].horizontalSamplingRatio * colorComponentSpecs[c].verticalSamplingRatio};
            //std::print("NB BLOCKS: {}", nBlocks);
            for (int i{}; i < nBlocks; ++i){
                auto block {getBlock(id)};
                mcus[id-1].push_back(block);
            }

        }
    }

    for (int color_comp {1}; color_comp < 4; ++color_comp){
        int nbBlock {colorComponentSpecs[color_comp].horizontalSamplingRatio * colorComponentSpecs[color_comp].verticalSamplingRatio};
        for (int i{}; i < nbBlock; ++i){
            mcus[color_comp-1].pop_back();
        }
    }
}

void JPEGParser::dequantize(){
    for (int c{1}; c <= nbColorComponents; ++c){
        int quantizationTableId {colorComponentSpecs[c].quantizationTableIndex};
        const QuantizationTable& qtTable {getQuantizationTable(quantizationTableId)};
        
        for (int k {}; k < mcus[c-1].size(); ++k){
            std::vector<int> dequantizedBlock {};
            for (int i{}; i < 64; ++i){
                dequantizedBlock.push_back(static_cast<int>(qtTable.values.getByte(i)) * mcus[c-1][k][i]);
            }
            dequantizedMcus[c-1].push_back(dequantizedBlock);
        }

    }
}

void JPEGParser::inverseDCT(){

    std::println();
    for (int c{1}; c <= nbColorComponents; ++c){

        std::println("Color type {}", c);
        for (int k {}; k < mcus[c-1].size(); ++k){
            MinimumCodedUnit block {idctBlock(mcus[c-1][k])};

            //std::println();
            //std::print("IDCT MCU: ");
            //std::println("{}", static_cast<int>(block[0][0]));
            //for (int i {}; i < 7; ++i){
                //for (int j {}; j < 7; ++j){
                    //std::print("{}\t", static_cast<int>(block[i][j]));
                //}
                //std::println();
            //}
            idctMcus[c-1].push_back(block);
        }
        std::println();

    }

}