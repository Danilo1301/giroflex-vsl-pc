#pragma once

#include <fstream>
#include <string>

class Log {
public:
    static std::ofstream file;
    static void Open(const std::string& path);
};

#define LOG(msg) do { if (Log::file.is_open()) { Log::file << msg << std::endl; } } while (0)
