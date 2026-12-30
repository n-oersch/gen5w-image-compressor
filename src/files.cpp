#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

#include "files.hpp"

void fail(const std::string& message) {
    std::cerr << message << std::endl;
    std::exit(1);
}

std::string readFile(const std::string& name) {
    std::ifstream file(name, std::ios::binary);
    if (!file) {
        fail("File not found: \"" + name + "\"");
    }
    return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

void writeFile(const std::string& name, const std::string& data) {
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
