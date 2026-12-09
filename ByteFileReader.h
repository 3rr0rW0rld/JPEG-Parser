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

    std::vector<int> order {
        1,  2,  6,  7,  15, 16, 28, 29,
        3,  5,  8,  14, 17, 27, 30, 43,
        4,  9,  13, 18, 26, 31, 42, 44,
        10, 12, 19, 25, 32, 41, 45, 54,
        11, 20, 24, 33, 40, 46, 53, 55,
        21, 23, 34, 39, 47, 52, 56, 61,
        22, 35, 38, 48, 51, 57, 60, 62,
        36, 37, 49, 50, 58, 59, 63, 64
    };

    for (int i {}; i < 64; ++i){
        int blockIndex {static_cast<int>(std::find(order.begin(), order.end(), i+1) - order.begin())};

        int col {blockIndex % 8};
        int lin {blockIndex / 8};

        block[lin][col] = bytes[i];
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