#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <astcenc.h>

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_PNG
#include <ThirdParty/stb_image.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_IMAGE_WRITE_STATIC
#define STBI_WRITE_NO_STDIO
#include <ThirdParty/stb_image_write.h>

#include "astc.hpp"

namespace astc {

static const std::string MAGIC = "\x13\xAB\xA1\x5C";
static const std::size_t HEADER_SIZE = 16;
static const std::size_t BLOCK_BYTES = 16;
static const int CHANNELS = 4;
static const astcenc_swizzle RGBA = {ASTCENC_SWZ_R, ASTCENC_SWZ_G, ASTCENC_SWZ_B, ASTCENC_SWZ_A};

using Context = std::unique_ptr<astcenc_context, decltype(&astcenc_context_free)>;

/**
 * Throws the encoder's message if a step failed.
 */
static void check(astcenc_error error) {
    if (error != ASTCENC_SUCCESS) {
        throw std::runtime_error(std::string("ASTC error ") + astcenc_get_error_string(error));
    }
}

static Context createContext(unsigned int blockX, unsigned int blockY, unsigned int flags) {
    astcenc_config config{};
    check(astcenc_config_init(ASTCENC_PRF_LDR, blockX, blockY, 1, ASTCENC_PRE_THOROUGH, flags, &config));

    astcenc_context* context = nullptr;
    check(astcenc_context_alloc(&config, 1, &context, nullptr));
    return Context(context, astcenc_context_free);
}

/**
 * Size of all blocks in bytes. Incomplete blocks at the edges count as whole blocks.
 */
static std::size_t compressedSize(std::size_t width, std::size_t height, std::size_t blockX, std::size_t blockY) {
    return ((width + blockX - 1) / blockX) * ((height + blockY - 1) / blockY) * BLOCK_BYTES;
}

/**
 * Appends a number as 3 bytes, lowest byte first.
 */
static void appendSize(std::string& header, unsigned int value) {
    header += static_cast<char>(value & 0xFF);
    header += static_cast<char>((value >> 8) & 0xFF);
    header += static_cast<char>((value >> 16) & 0xFF);
}

static unsigned int readByte(const std::string& data, std::size_t position) {
    return static_cast<unsigned char>(data[position]);
}

static unsigned int readSize(const std::string& data, std::size_t position) {
    return readByte(data, position) | readByte(data, position + 1) << 8 | readByte(data, position + 2) << 16;
}

/**
 * Collects the PNG data from stb_image.
 */
static void appendData(void* target, void* data, int size) {
    static_cast<std::string*>(target)->append(static_cast<const char*>(data), size);
}

void compress(const std::string& png, BlockSize blockSize, std::string* astc) {
    int width = 0;
    int height = 0;
    const std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(
            stbi_load_from_memory(
                    reinterpret_cast<const stbi_uc*>(png.data()),
                    static_cast<int>(png.size()),
                    &width, &height, nullptr, CHANNELS),
            stbi_image_free);
    if (!pixels) {
        throw std::runtime_error("Not a PNG file, cannot be read");
    }

    const unsigned int block = static_cast<unsigned int>(blockSize);
    const Context context = createContext(block, block, 0);

    void* slice = pixels.get();
    astcenc_image image{};
    image.dim_x = static_cast<unsigned int>(width);
    image.dim_y = static_cast<unsigned int>(height);
    image.dim_z = 1;
    image.data_type = ASTCENC_TYPE_U8;
    image.data = &slice;

    std::string blocks(compressedSize(image.dim_x, image.dim_y, block, block), '\0');
    check(astcenc_compress_image(
            context.get(), &image, &RGBA,
            reinterpret_cast<std::uint8_t*>(blocks.data()), blocks.size(), 0));

    std::string header = MAGIC;
    header += static_cast<char>(block);
    header += static_cast<char>(block);
    header += static_cast<char>(1);
    appendSize(header, image.dim_x);
    appendSize(header, image.dim_y);
    appendSize(header, 1);
    *astc = header + blocks;
}

void decompress(const std::string& astc, std::string* png) {
    if (astc.size() <= HEADER_SIZE || !astc.starts_with(MAGIC)) {
        throw std::runtime_error("Not an ASTC file, cannot be read");
    }

    const unsigned int blockX = readByte(astc, 4);
    const unsigned int blockY = readByte(astc, 5);
    const unsigned int blockZ = readByte(astc, 6);
    const unsigned int width = readSize(astc, 7);
    const unsigned int height = readSize(astc, 10);
    const unsigned int depth = readSize(astc, 13);
    const std::size_t dataSize = astc.size() - HEADER_SIZE;
    if (blockX == 0 || blockY == 0 || blockZ != 1 || width == 0 || height == 0 || depth != 1
            || dataSize != compressedSize(width, height, blockX, blockY)) {
        throw std::runtime_error("File is damaged");
    }

    const Context context = createContext(blockX, blockY, ASTCENC_FLG_DECOMPRESS_ONLY);

    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(width) * height * CHANNELS);
    void* slice = pixels.data();
    astcenc_image image{};
    image.dim_x = width;
    image.dim_y = height;
    image.dim_z = 1;
    image.data_type = ASTCENC_TYPE_U8;
    image.data = &slice;
    check(astcenc_decompress_image(
            context.get(), reinterpret_cast<const std::uint8_t*>(astc.data() + HEADER_SIZE),
            dataSize, &image, &RGBA, 0));

    std::string result;
    if (!stbi_write_png_to_func(
            appendData, &result, static_cast<int>(width), static_cast<int>(height),
            CHANNELS, pixels.data(), static_cast<int>(width) * CHANNELS)) {
        throw std::runtime_error("PNG could not be created");
    }
    *png = result;
}

}
