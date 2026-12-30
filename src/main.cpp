#include <cstdio>
#include <cstdlib>
#include <regex>
#include <stdexcept>
#include <string>

#include "astc.hpp"
#include "files.hpp"
#include "lz4.hpp"

// Empty if the option is not set.
struct Options {
    std::string compress;
    std::string decompress;
    std::string output;
};

struct FileNames {
    std::string decompressed;
    std::string compressedHeader;
    std::string compressedData;
};

static void printHelp(const char* program) {
    printf("Usage: %s (-c FILE | -d FILE)\n\n", program);
    printf("  -h, --help             Prints all options.\n");
    printf("  -c, --compress FILE    Compresses the given PNG file into the gen5w format.\n");
    printf("                         New $FILE.astc.header & $FILE.astc.lz4 files are created.\n");
    printf("  -d, --decompress FILE  Decompresses gen5w files into a single PNG file.\n");
    printf("                         The files are $FILE.header & $FILE.lz4\n");
    printf("  -o, --output FILE      Specifies the output filename.\n");
    printf("                         In compress mode $FILE.header & $FILE.lz4 are created.\n");
}

/**
 * Reads the command line arguments. Prints & exits on errors and for --help.
 */
static Options readOptions(int argc, char* argv[]) {
    Options options;

    if (argc < 2) {
        printHelp(argv[0]);
        exit(1);
    }
    for (int i = 1; i < argc; i++) {
        const std::string option = argv[i];
        std::string* target;

        if (option == "-h" || option == "--help") {
            printHelp(argv[0]);
            exit(0);
        } else if (option == "-c" || option == "--compress") {
            target = &options.compress;
        } else if (option == "-d" || option == "--decompress") {
            target = &options.decompress;
        } else if (option == "-o" || option == "--output") {
            target = &options.output;
        } else {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            exit(1);
        }

        if (i + 1 >= argc || argv[i + 1][0] == '\0' || argv[i + 1][0] == '-') {
            fprintf(stderr, "Missing file name after %s\n", argv[i]);
            exit(1);
        }
        *target = argv[++i];
    }
    if (options.compress.empty() == options.decompress.empty()) {
        fprintf(stderr, "Use either --compress or --decompress.\n");
        exit(1);
    }
    return options;
}

/**
 * Sets all three file names.
 * --compress "a.png":         a.png -> a.png.astc.header + a.png.astc.lz4
 * --decompress "a.png.astc":  a.png.astc.header + a.png.astc.lz4 -> a.png
 * --output replaces the out filename(s).
 */
static FileNames setFileNames(const Options& options) {
    FileNames files;

    if (!options.compress.empty()) {
        files.decompressed = options.compress;

        std::string outfile;
        if (!options.output.empty()) {
            outfile = options.output;
        } else {
            outfile = options.compress + ".astc";
        }
        files.compressedHeader = outfile + ".header";
        files.compressedData = outfile + ".lz4";
    } else {
        std::string name = options.decompress;
        // terminal autocomplete often attaches the last '.' if .header & .lz4 are present
        if (name.ends_with(".")) {
            name.pop_back();
        }
        files.compressedHeader = name + ".header";
        files.compressedData = name + ".lz4";

        std::string outfile;
        if (!options.output.empty()) {
            outfile = options.output;
        } else {
            outfile = std::regex_replace(name, std::regex("\\.astc$"), "");
        }
        if (!outfile.ends_with(".png")) {
            outfile += ".png";
        }
        files.decompressed = outfile;
    }
    return files;
}

int main(int argc, char* argv[]) {
    const Options options = readOptions(argc, argv);
    FileNames files = setFileNames(options);

    if (!options.compress.empty()) {
        const std::string png = readFile(files.decompressed);
        try {
            std::string astcData;
            astc::compress(png, astc::BlockSize::Size4x4, &astcData);

            std::string header;
            std::string data;
            lz4::compress(astcData, &header, &data);
            writeFile(files.compressedHeader, header);
            writeFile(files.compressedData, data);
        } catch (const std::runtime_error& error) {
            fail(std::string(error.what()) + ": \"" + files.decompressed + "\"");
        }
    } else {
        const std::string header = readFile(files.compressedHeader);
        const std::string data = readFile(files.compressedData);
        try {
            std::string astcData;
            lz4::decompress(header, data, &astcData);
            std::string png;
            astc::decompress(astcData, &png);
            writeFile(files.decompressed, png);
        } catch (const std::runtime_error& error) {
            fail(std::string(error.what()) + ": \"" + files.compressedData + "\"");
        }
    }
    return 0;
}
