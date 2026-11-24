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

ByteArray JPEGParser::getBlock(int componentId){
    ByteArray block {};

    int dcId {getComponentSpec(componentId).dcEntropyCodingSelector};
    int acId {getComponentSpec(componentId).acEntropyCodingSelector};

    HuffmanDecoder& dcDecoder {getHuffmanDecoder(false, dcId)};
    HuffmanDecoder& acDecoder {getHuffmanDecoder(true, acId)};
    
    while (!(dcDecoder.hasReachedCode())){
        bool bit {reader.readBit()};
        dcDecoder.findCode(bit);
    }
    
    byte category {dcDecoder.getCode()};

    int dcCoefficient {0};
    if (category > 0){
        bool isNegative {reader.readBit() == 0};
        int residue {reader.readBits(category - 1)};
        std::println("Negative: {}, Resiude: {}", isNegative, residue);

        dcCoefficient = (1 << (category-1)) + residue;
        if (isNegative){
            dcCoefficient *= -1;
        }
    }

    dcCoefficient += previousDCCoefficients[componentId-1];

    std::println("AC={} DC={}", acId, dcId);
    std::println("DC: {}", dcCoefficient);
    std::println("Category: {}", category);
    std::println();
    block.append(dcCoefficient);
    previousDCCoefficients[componentId-1] = dcCoefficient;


    while (block.size() < 64){

        int encodedCode {};
        int length {};

        while (!(acDecoder.hasReachedCode())){

            // Byte stuffing
            if (reader.endOfByte() && reader.getCurrentByte() == 0xFF){
                reader.readByte();
            }

            bool bit {reader.readBit()};
            encodedCode <<= 1;
            encodedCode |= bit;
            ++length;
            acDecoder.findCode(bit);
        }

        byte acHuffmanCode {acDecoder.getCode()};

        int run {acHuffmanCode >> 4};
        int category {acHuffmanCode & 0x0F};

        if (acHuffmanCode == 0xF0){
            // 16 continuous zeroes

            for (int i {}; i < 16; ++i){
                block.append(0);
            }
            continue;
        }
        else if (acHuffmanCode == 0x00){
            // END OF BLOCK / EOB

            while (block.size() < 64){
                block.append(0);
            }
            continue;
        }

        bool isNegative {reader.readBit() == 0};
        int residue {reader.readBits(category - 1)};

        int acCoefficient {(1 << (category-1)) + residue};
        if (isNegative){
            acCoefficient *= -1;
        }

        for (int i {}; i < run; ++i){
            block.append(0);
        }
        block.append(acCoefficient);
    }
    
    return block;

}

void JPEGParser::parseScan(){
    
    while (!reader.hasEnded()){

        for (int c{1}; c <= nbColorComponents; ++c){
            int id {colorComponentSpecs[c].id};
            for (int i{}; i < colorComponentSpecs[c].horizontalSamplingRatio * colorComponentSpecs[c].verticalSamplingRatio; ++i){
                auto block {getBlock(id)};
                mcus[id-1].push_back(block);
            }

        }
    }

    std::println("Y : {}", mcus[0].size());
    std::println("Cb : {}", mcus[1].size());
    std::println("Cr : {}", mcus[2].size());

}

void JPEGParser::dequantize(){
    for (int c{1}; c <= nbColorComponents; ++c){
        int quantizationTableId {colorComponentSpecs[c].quantizationTableIndex};
        const QuantizationTable& qtTable {getQuantizationTable(quantizationTableId)};
        
        for (int k {}; k < mcus[c-1].size(); ++k){
            ByteArray dequantizedBlock {};
            for (int i{}; i < 64; ++i){
                dequantizedBlock.append(qtTable.values.getByte(i) * mcus[c-1][k].getByte(i));
            }
            dequantizedMcus[c-1].push_back(dequantizedBlock);
        }

    }
}
