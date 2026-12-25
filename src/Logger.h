#pragma once

namespace TrainerLog {
    void Init(const char* logPath);
    void Info(const char* fmt, ...);
    void Warn(const char* fmt, ...);
    void Error(const char* fmt, ...);
}
