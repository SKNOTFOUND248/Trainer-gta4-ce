#include "Logger.h"

#include <windows.h>
#include <cstdarg>
#include <cstdio>

namespace {
    CRITICAL_SECTION g_logCs;
    bool g_logCsInit = false;
    char g_logPath[MAX_PATH] = { 0 };

    void WriteLine(const char* level, const char* fmt, va_list args) {
        if (!g_logPath[0]) return;

        SYSTEMTIME st;
        GetLocalTime(&st);

        char msg[1024];
        vsnprintf(msg, sizeof(msg), fmt, args);
        msg[sizeof(msg) - 1] = '\0';

        char line[1200];
        int len = _snprintf_s(
            line, sizeof(line), _TRUNCATE,
            "[%04u-%02u-%02u %02u:%02u:%02u.%03u] [%s] %s\r\n",
            st.wYear, st.wMonth, st.wDay,
            st.wHour, st.wMinute, st.wSecond, st.wMilliseconds,
            level, msg
        );
        if (len <= 0) return;

        if (g_logCsInit) EnterCriticalSection(&g_logCs);
        HANDLE h = CreateFileA(
            g_logPath,
            FILE_APPEND_DATA,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            NULL,
            OPEN_ALWAYS,
            FILE_ATTRIBUTE_NORMAL,
            NULL
        );
        if (h != INVALID_HANDLE_VALUE) {
            DWORD written = 0;
            WriteFile(h, line, static_cast<DWORD>(len), &written, NULL);
            CloseHandle(h);
        }
        if (g_logCsInit) LeaveCriticalSection(&g_logCs);
    }
}

namespace TrainerLog {
    void Init(const char* logPath) {
        if (!g_logCsInit) {
            InitializeCriticalSection(&g_logCs);
            g_logCsInit = true;
        }
        if (logPath && logPath[0]) {
            strncpy_s(g_logPath, sizeof(g_logPath), logPath, _TRUNCATE);
        }
    }

    void Info(const char* fmt, ...) {
        va_list args;
        va_start(args, fmt);
        WriteLine("INFO", fmt, args);
        va_end(args);
    }

    void Warn(const char* fmt, ...) {
        va_list args;
        va_start(args, fmt);
        WriteLine("WARN", fmt, args);
        va_end(args);
    }

    void Error(const char* fmt, ...) {
        va_list args;
        va_start(args, fmt);
        WriteLine("ERROR", fmt, args);
        va_end(args);
    }
}
