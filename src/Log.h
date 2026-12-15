#pragma once

#include "pch.h"

#include <cstdarg>
#include <cstdio>
#include <ctime>
#include <mutex>

inline void Log(const char* a_format, ...)
{
    static std::mutex logMutex;
    std::lock_guard<std::mutex> lock(logMutex);

    std::FILE* file = std::fopen("Data\\F4SE\\Plugins\\TPSAimFix.log", "a");
    if (!file) {
        return;
    }

    std::time_t now = std::time(nullptr);
    std::tm local{};
    if (::localtime_s(&local, &now) == 0) {
        std::fprintf(file, "[%04d-%02d-%02d %02d:%02d:%02d] ",
            local.tm_year + 1900, local.tm_mon + 1, local.tm_mday,
            local.tm_hour, local.tm_min, local.tm_sec);
    }

    va_list args;
    va_start(args, a_format);
    std::vfprintf(file, a_format, args);
    va_end(args);
    std::fputc('\n', file);
    std::fclose(file);
}
