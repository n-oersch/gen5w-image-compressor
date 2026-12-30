#pragma once

#include <string>

/**
 * Prints the message & exits.
 */
[[noreturn]] void fail(const std::string& message);

/**
 * Reads a whole file. Errors print & exit.
 * @param name filename
 */
std::string readFile(const std::string& name);

/**
 * Creates or overwrites a file with the given data. Errors print & exit.
 * @param name filename
 */
void writeFile(const std::string& name, const std::string& data);
