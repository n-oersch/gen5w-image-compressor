#include <cstdint>
#include <stdexcept>
#include <string>

#include <lz4.h>

#include "lz4.hpp"

namespace lz4 {

const std::string ENCODED_HEADER = "\tLZ_ENJOYTOOLS\t";

/**
 * Combines the header and the decompressed data into one readable ASTC file.
 */
void decompress(const std::string& header, const std::string& data, std::string* astc) {
    // check starting block
    std::uint64_t size = 0;
    const std::size_t blockStart = ENCODED_HEADER.size() + sizeof(size);
    if (data.size() < blockStart || data.rfind(ENCODED_HEADER, 0) != 0) {
        throw std::runtime_error("Not a gen5w file");
    }

    data.copy(reinterpret_cast<char*>(&size), sizeof(size), ENCODED_HEADER.size());
    if (size > LZ4_MAX_INPUT_SIZE) {
        throw std::runtime_error("File is damaged");
    }

    std::string result(size, '\0');
    const int written = LZ4_decompress_safe(
            data.data() + blockStart,
            &result[0],
            static_cast<int>(data.size() - blockStart),
            static_cast<int>(size));
    if (written < 0 || static_cast<std::uint64_t>(written) != size) {
        throw std::runtime_error("File is damaged");
    }

    *astc = header + result;
}

/**
 * Compresses an ASTC file into a header and lz4 data.
 */
void compress(const std::string& astc, std::string* header, std::string* data) {
    const std::string ASTC_MAGIC = "\x13\xAB\xA1\x5C";
    const std::size_t ASTC_HEADER_SIZE = 16;
    if (astc.size() <= ASTC_HEADER_SIZE || astc.rfind(ASTC_MAGIC, 0) != 0) {
        throw std::runtime_error("Not an ASTC file, cannot be read");
    }

    // cut out data part
    const std::string blocks = astc.substr(ASTC_HEADER_SIZE);
    if (blocks.size() > LZ4_MAX_INPUT_SIZE) {
        throw std::runtime_error("File cannot be encoded");
    }

    std::string result(LZ4_compressBound(static_cast<int>(blocks.size())), '\0');
    const int written = LZ4_compress_default(
            blocks.data(),
            &result[0],
            static_cast<int>(blocks.size()),
            LZ4_compressBound(static_cast<int>(blocks.size())));
    if (written <= 0) {
        throw std::runtime_error("File could not be compressed");
    }
    result.resize(written);  // cut off the unused buffer

    const std::uint64_t size = blocks.size();
    const std::string sizeField(reinterpret_cast<const char*>(&size), sizeof(size));
    *header = astc.substr(0, ASTC_HEADER_SIZE);
    *data = ENCODED_HEADER + sizeField + result;
}

}
