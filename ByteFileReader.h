#pragma once

#include <filesystem>
#include <fstream>

#include <string>
#include <vector>
#include <print>

using byte = uint8_t;
using byte_list = std::vector<byte>;

struct BitArray {
private:
    byte_list bits {};

public:
    byte getBit(int index) const { return bits[index]; }
    const byte_list& getBits() const {return bits;}

    void append(byte b) {bits.push_back(b);}
    int size() const {return bits.size();}

    void print(){
        for (byte b : bits){
            std::print("{0:#x} ", b);
        }
        std::println();
    }

    operator int(){
        int result {};
        int shiftCount {0};

        for (auto it {bits.rbegin()}; it != bits.rend(); ++it){
            result |= (*it) << shiftCount;
            shiftCount += 1;
        }
        
        return result;

    }

    operator unsigned int() {
        unsigned int result {};
        int shiftCount {0};

        for (auto it {bits.rbegin()}; it != bits.rend(); ++it){
            result |= (*it) << shiftCount;
            shiftCount += 1;
        }
        
        return result;


    }
};

struct ByteArray {

private:
    byte_list bytes {};

public:
    byte getByte(int index) const { return bytes[index]; }
    const byte_list& getBytes() const {return bytes;}

    void append(byte b) {bytes.push_back(b);}
    int size() const {return bytes.size();}

    void print(){
        for (byte b : bytes){
            std::print("{0:#x} ", b);
        }
        std::println();
    }

    operator int(){
        int result {};
        int shiftCount {0};

        for (auto it {bytes.rbegin()}; it != bytes.rend(); ++it){
            result |= (*it) << shiftCount;
            shiftCount += 8;
        }
        
        return result;

    }
};


inline std::array<std::array<int, 8>, 8> formatZigZag(const std::vector<int>& bytes){
    std::array<std::array<int, 8>, 8> block {};

    std::vector<int> zigzagOrder {
        0, 1, 8, 16, 9, 2, 3,10, 17, 24, 32, 25, 18, 11,
        4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13,
        6, 7, 14, 21, 28, 35, 42, 49, 56, 57, 50, 43, 36,
        29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38,
        31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63
    };

    //std::vector<std::vector<int>> zigzag {
        //{0,   1,  5,    6,  14,  15,  27,  28},
        //{2,   4,  7,   13,  16,  26,  29,  42},
        //{3,   8,  12,  17,  25,  30,  41,  43},
        //{9,  11,  18,  24,  31,  40,  44,  53},
        //{10, 19,  23,  32,  39,  45,  52,  54},
        //{20, 22,  33,  38,  46,  51,  55,  60},
        //{21, 34,  37,  47,  50,  56,  59,  61},
        //{35, 36,  48,  49,  57,  58,  62,  63},
    //}

    for (int i {}; i < 64; ++i){
        int blockIndex {zigzagOrder[i]};

        int col {blockIndex % 8};
        int lin {blockIndex / 8};

        block[col][lin] = bytes[i];
    }

    return block;


}

class ByteFileReader{
private:
    std::filesystem::path currentPath{};
    std::ifstream fileStream {};

    byte currentByte {};
    int bitIndex {};

public:
    ByteFileReader() = default;
    ByteFileReader(std::string_view filePathName);

    ~ByteFileReader() = default;

    void loadFile(std::string_view filePathName);
    void loadFile(const std::filesystem::path& filePath);

    std::string getFileName() const { return currentPath.filename().string(); }
    bool isOpen() const { return fileStream.is_open(); }
    bool hasEnded() const { return fileStream.eof(); }
    
    bool readBit();
    BitArray readBits(int count);

    byte readByte();
    ByteArray readBytes(int count);

    void skipToEndOfByte();

    byte getCurrentByte() const {return currentByte;}
    bool endOfByte() const {return bitIndex == 8;}
};