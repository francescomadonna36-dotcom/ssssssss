#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "rr_diag.h"

static SRWLOCK g_diag_lock = SRWLOCK_INIT;

static int hexa_diagnostic_path(wchar_t* out, size_t count) {
    wchar_t local[MAX_PATH];
    DWORD len = GetEnvironmentVariableW(L"LOCALAPPDATA", local, MAX_PATH);
    if (!len || len >= MAX_PATH) return 0;
    wchar_t folder[MAX_PATH];
    if (swprintf_s(folder, MAX_PATH, L"%ls\\hexacfg", local) < 0) return 0;
    if (!CreateDirectoryW(folder, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return 0;
    return swprintf_s(out, count, L"%ls\\diagnostics.log", folder) >= 0;
}

static void hexa_write_diagnostic(const char* message, int reset) {
    wchar_t path[MAX_PATH];
    if (!hexa_diagnostic_path(path, MAX_PATH)) return;
    AcquireSRWLockExclusive(&g_diag_lock);
    HANDLE file = CreateFileW(path, reset ? GENERIC_WRITE : FILE_APPEND_DATA,
                              FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                              reset ? CREATE_ALWAYS : OPEN_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, NULL);
    if (file != INVALID_HANDLE_VALUE) {
        SYSTEMTIME now;
        GetLocalTime(&now);
        char line[1200];
        int length = snprintf(line, sizeof(line),
            "%04u-%02u-%02u %02u:%02u:%02u.%03u pid=%lu tid=%lu tick=%llu %s\r\n",
            now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute,
            now.wSecond, now.wMilliseconds,
            (unsigned long)GetCurrentProcessId(), (unsigned long)GetCurrentThreadId(),
            (unsigned long long)GetTickCount64(), message ? message : "");
        if (length > 0) {
            DWORD written = 0;
            DWORD count = (DWORD)(length < (int)sizeof(line) ? length : sizeof(line) - 1);
            WriteFile(file, line, count, &written, NULL);
        }
        CloseHandle(file);
    }
    ReleaseSRWLockExclusive(&g_diag_lock);
}

void rr_diag_begin(const char* version) {
    char message[256];
    snprintf(message, sizeof(message), "SESSION START %s", version ? version : "diagnostic");
    hexa_write_diagnostic(message, 1);
}

void rr_diag(const char* format, ...) {
    char message[800];
    va_list args;
    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    message[sizeof(message) - 1] = 0;
    hexa_write_diagnostic(message, 0);
}
