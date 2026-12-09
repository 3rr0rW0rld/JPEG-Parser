#pragma once

#include "ByteFileReader.h"
#include <cmath>

using MinimumCodedUnit = std::array<std::array<double, 8>, 8>;

double idct(const std::vector<int>& block, int x, int y);

MinimumCodedUnit idctBlock(const std::vector<int>& block);