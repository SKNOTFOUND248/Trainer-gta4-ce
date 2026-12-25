#pragma once

#include <windows.h>
#include <cstdio>

namespace VersionCheck {
    struct GameVersionInfo {
        WORD major;
        WORD minor;
        WORD build;
        WORD revision;
        bool valid;
    };

    // Loader-lock-safe version check: reads VS_FIXEDFILEINFO directly from the mapped GTAIV.exe resource section.
    inline GameVersionInfo ReadMainExeVersion() {
        GameVersionInfo out = { 0, 0, 0, 0, false };
        HMODULE exe = GetModuleHandleA(NULL);
        if (!exe) return out;

        HRSRC res = FindResourceA(exe, MAKEINTRESOURCEA(1), RT_VERSION);
        if (!res) return out;

        HGLOBAL data = LoadResource(exe, res);
        if (!data) return out;

        const BYTE* ptr = static_cast<const BYTE*>(LockResource(data));
        DWORD size = SizeofResource(exe, res);
        if (!ptr || size < sizeof(VS_FIXEDFILEINFO) + 6) return out;

        // Locate VS_FIXEDFILEINFO signature (0xFEEF04BD) safely within resource bounds.
        for (DWORD off = 0; off + sizeof(VS_FIXEDFILEINFO) <= size; off += 4) {
            const VS_FIXEDFILEINFO* ffi = reinterpret_cast<const VS_FIXEDFILEINFO*>(ptr + off);
            if (ffi->dwSignature == VS_FFI_SIGNATURE) {
                out.major = HIWORD(ffi->dwFileVersionMS);
                out.minor = LOWORD(ffi->dwFileVersionMS);
                out.build = HIWORD(ffi->dwFileVersionLS);
                out.revision = LOWORD(ffi->dwFileVersionLS);
                out.valid = true;
                return out;
            }
        }
        return out;
    }

    inline bool IsSupportedVersion(const GameVersionInfo& v) {
        return v.valid && v.major == 1 && v.minor == 2 && v.build == 0 && v.revision == 43;
    }

    inline void FormatVersion(const GameVersionInfo& v, char* buf, size_t bufSize) {
        if (!v.valid) {
            _snprintf_s(buf, bufSize, _TRUNCATE, "unknown");
            return;
        }
        _snprintf_s(buf, bufSize, _TRUNCATE, "%u.%u.%u.%u", v.major, v.minor, v.build, v.revision);
    }
}
