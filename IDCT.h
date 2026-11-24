#pragma once

#include "ByteFileReader.h"
#include <cmath>

int idct(ByteArray block, int x, int y);

std::array<std::array<int, 8>, 8> idctBlock(ByteArray block);