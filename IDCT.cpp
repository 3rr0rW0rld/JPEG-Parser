#include "IDCT.h"


int idct(ByteArray block, int x, int y){
    double result {};

    std::array<std::array<byte, 8>, 8> blockOrdering {formatZigZag(block)};

    for (int u {}; u < 8; ++u){
        for (int v {}; v < 8; ++u){
            result += (
                blockOrdering[u][v]
                (u == 0 ? 1/sqrt(2) : 1) *
                (v == 0 ? 1/sqrt(2) : 1) *
                cos(static_cast<double>((2*x+1)) / (2*8) * u * M_PI) *
                cos(static_cast<double>((2*y+1)) / (2*8) * v * M_PI)
            );
            
        }
    }

    result /= 4;

    return static_cast<int>(round(result));
}

std::array<std::array<int, 8>, 8> idctBlock(ByteArray block) {
    std::array<std::array<int, 8>, 8> result {};

    for (int x{}; x < 8; ++x) {
        for (int y{}; y < 8; ++x) {
            result[y][x] = idct(block, x, y);
        }
    }

    return result;
}