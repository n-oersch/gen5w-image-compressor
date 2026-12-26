#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

#include "../lz4/lz4.c"

const std::string ENCODED_HEADER = "\tLZ_ENJOYTOOLS\t";

/**
 * Prints the message & exits.
 */
[[noreturn]] static void fail(const std::string& message) {
    std::cerr << message << std::endl;
    std::exit(1);
}

/**
 * Reads a whole file. Errors print & exit.
 * @param name filename
 */
static std::string readFile(const std::string& name) {
    std::ifstream file(name, std::ios::binary);
    if (!file) {
        fail("File not found: \"" + name + "\"");
    }
    return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

/**
 * Creates or overwrites a file with the given data. Errors print & exit.
 * @param name filename
 */
static void writeFile(const std::string& name, const std::string& data) {
    std::ofstream file(name, std::ios::binary);
    if (!file) {
        fail("File could not be created: \"" + name + "\"");
    }
    file << data;
    file.close();
    if (!file) {
        fail("File could not be written: \"" + name + "\"");
    }
}

/**
 * Combines the header file and the decompressed data file into one readable file.
 */
void decompress(const std::string& dataFile, const std::string& headerFile, const std::string& outFile) {
    const std::string header = readFile(headerFile);
    const std::string data = readFile(dataFile);

    // check starting block
    std::uint64_t size = 0;
    const std::size_t blockStart = ENCODED_HEADER.size() + sizeof(size);
    if (data.size() < blockStart || data.rfind(ENCODED_HEADER, 0) != 0) {
        fail("Not a gen5w file: \"" + dataFile + "\"");
    }

    data.copy(reinterpret_cast<char*>(&size), sizeof(size), ENCODED_HEADER.size());
    if (size > LZ4_MAX_INPUT_SIZE) {
        fail("File is damaged: \"" + dataFile + "\"");
    }

    std::string result(size, '\0');
    const int written = LZ4_decompress_safe(
            data.data() + blockStart,
            &result[0],
            static_cast<int>(data.size() - blockStart),
            static_cast<int>(size));
    if (written < 0 || static_cast<std::uint64_t>(written) != size) {
        fail("File is damaged: \"" + dataFile + "\"");
    }

    writeFile(outFile, header + result);
}

/**
 * Compresses ASTC files into a header and a lz4 data file
 */
void compressAstc(const std::string& inFile, const std::string& dataFile, const std::string& headerFile) {const std::string ASTC_MAGIC = "\x13\xAB\xA1\x5C";
    const std::size_t ASTC_HEADER_SIZE = 16;
    const std::string file = readFile(inFile);
    if (file.size() <= ASTC_HEADER_SIZE || file.rfind(ASTC_MAGIC, 0) != 0) {
        fail("Not an ASTC file, cannot be read: \"" + inFile + "\"");
    }

    // cut out data part
    const std::string data = file.substr(ASTC_HEADER_SIZE);
    if (data.size() > LZ4_MAX_INPUT_SIZE) {
        fail("File cannot be encoded: \"" + dataFile + "\"");
    }

    std::string result(LZ4_compressBound(static_cast<int>(data.size())), '\0');
    const int written = LZ4_compress_default(
            data.data(),
            &result[0],
            static_cast<int>(data.size()),
            LZ4_compressBound(static_cast<int>(data.size())));
    if (written <= 0) {
        fail("File could not be compressed: \"" + inFile + "\"");
    }
    result.resize(written);  // cut off the unused rest

    // write header
    const std::string header = file.substr(0, ASTC_HEADER_SIZE);
    writeFile(headerFile, header);
    // write data
    const std::uint64_t size = data.size();
    const std::string sizeField(reinterpret_cast<const char*>(&size), sizeof(size));
    writeFile(dataFile,  ENCODED_HEADER + sizeField + result);
}

//void compress(char* filename, char* outputfile) {
//    FILE *fp_in = NULL;
//    FILE *fp_out = NULL;
//
//    size_t B = 0;
//    char buf[ENCODED_HEADER_LEN + 1] = { 0, };
//
//    char *result_buffer;
//    char *result;
//    size_t buf_len;
//    uint32_t result_len;
//
//    size_t extract_len;
//
//    char compress_filename[256];
//    char decompress_filename[256];
//
//
//    /* Compress */
//    // 파일 준비
//    if (argc != 2) {
//        fprintf(stderr, "Usage: filename.\n");
//        exit(0);
//    }
//
//    fp_in = fopen((char *)argv[1], "rb");
//    if (fp_in == NULL) {
//        fprintf(stderr, "File not found(%s)\n", argv[1]);
//        exit(0);
//    }
//
//    sprintf(compress_filename, "%s.lz4", argv[1]);
//    fp_out = fopen(compress_filename, "wb");
//    if (fp_out == NULL) {
//        exit(0);
//    }
//
//    fseek(fp_in, 0, SEEK_END);
//    buf_len = ftell(fp_in);
//    rewind(fp_in);
//
//    if (buf_len < 20) {
//        printf("Data is small.(must be > 20)\n");
//
//        fclose(fp_in);
//        fclose(fp_out);
//        exit(0);
//    }
//
//    result_buffer = (char*)malloc(buf_len + 1);
//    memset(result_buffer, 0, sizeof(char)*buf_len);
//    result = (char*)malloc(buf_len + 1);
//    memset(result, 0, sizeof(char)*buf_len);
//
//    B = fread(result_buffer, (size_t)sizeof(char), (size_t)(buf_len), fp_in);
//
//    result_len = LZ4_compress_default(result_buffer, result, (int)buf_len, LZ4_compressBound((int)buf_len));
//
//    fwrite(ENCODED_HEADER, ENCODED_HEADER_LEN, 1, fp_out);
//    fwrite(&buf_len, sizeof(size_t), 1, fp_out);
//    fwrite(result, result_len, 1, fp_out);
//
//    fclose(fp_in);
//    fclose(fp_out);
//
//    free(result);
//    free(result_buffer);
//}