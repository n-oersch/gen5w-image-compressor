#pragma once

#include <string>

namespace lz4 {

/**
 * Combines the header and the decompressed data into one readable ASTC file.
 * Throws std::runtime_error if the data is invalid.
 * @param astc is set to the contents of the ASTC file
 */
void decompress(const std::string& header, const std::string& data, std::string* astc);

/**
 * Compresses an ASTC file into a header and lz4 data.
 * Throws std::runtime_error if the data is invalid.
 * @param header is set to the contents of the .header file
 * @param data is set to the contents of the .lz4 file
 */
void compress(const std::string& astc, std::string* header, std::string* data);

}
