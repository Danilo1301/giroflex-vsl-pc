#include "pch.h"

std::ofstream Log::file;

void Log::Open(const std::string& path)
{
    if (file.is_open()) file.close();
    file.open(path, std::ios::out | std::ios::trunc);
}
