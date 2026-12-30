#pragma once

#include <string>

namespace lz4 {

/**
 * Combines the header file and the decompressed data file into one readable file.
 */
void decompress(const std::string& dataFile, const std::string& headerFile, const std::string& outFile);

/**
 * Compresses ASTC files into a header and a lz4 data file
 */
void compress(const std::string& inFile, const std::string& dataFile, const std::string& headerFile);

}
