#include "IDCT.h"


double idct(const std::vector<int>& block, int x, int y){
    double result {};

    std::array<std::array<int, 8>, 8> blockOrdering {formatZigZag(block)};

    for (int u {}; u < 8; ++u){
        for (int v {}; v < 8; ++v){
            result += (
                blockOrdering[u][v] *
                ((u == 0) ? (1.0/sqrt(2.0)) : 1.0) *
                ((v == 0) ? (1.0/sqrt(2.0)) : 1.0) *
                cos((2.*x+1.) / (16.) * u * M_PI) *
                cos((2.*y+1.) / (16.) * v * M_PI)
            );
        }
    }

    result /= 4.0;
    result += 128.0;

    return result;
}

std::array<std::array<double, 8>, 8> idctBlock(const std::vector<int>& block) {
    std::array<std::array<double, 8>, 8> result {};

    for (int x{}; x < 8; ++x) {
        for (int y{}; y < 8; ++y) {
            result[y][x] = idct(block, x, y);
        }
    }

    return result;
}