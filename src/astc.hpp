#pragma once

#include <string>

namespace astc {

enum class BlockSize {
    Size4x4 = 4,  // better quality, 8 bits per pixel
    Size6x6 = 6,  // smaller files, 3.56 bits per pixel
};

/**
 * Compresses the contents of a PNG file into the contents of an ASTC file.
 * Throws std::runtime_error if the data is invalid.
 * @param astc is set to the contents of the ASTC file
 */
void compress(const std::string& png, BlockSize blockSize, std::string* astc);

/**
 * Decompresses the contents of an ASTC file into the contents of an upright PNG file.
 * The block size is read from the ASTC header.
 * Throws std::runtime_error if the data is invalid.
 * @param png is set to the contents of the PNG file
 */
void decompress(const std::string& astc, std::string* png);

}
