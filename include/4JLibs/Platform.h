#pragma once

#ifdef _WIN32

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <Xinput.h>

#else // Linux

#include <cstdint>
#include <cstring>
#include <cwchar>

// ---------------------------------------------------------------------------
// Basic Windows type aliases
// ---------------------------------------------------------------------------
typedef uint32_t    DWORD;
typedef uint64_t    ULONGLONG;
typedef int32_t     LONG;
typedef int64_t     LONGLONG;
typedef uint16_t    WORD;
typedef uint8_t     BYTE;
typedef int8_t      __int8;
typedef int32_t     BOOL;
typedef int32_t     INT;
typedef unsigned int UINT;
typedef float       FLOAT;
typedef void        VOID;
typedef char        CHAR;
typedef wchar_t     WCHAR;

// ---------------------------------------------------------------------------
// Pointer types
// ---------------------------------------------------------------------------
typedef void*           PVOID;
typedef void*           LPVOID;
typedef void*           HANDLE;
typedef const char*     LPCSTR;
typedef const wchar_t*  LPCWSTR;
typedef wchar_t*        LPWSTR;
typedef BYTE*           PBYTE;
typedef DWORD*          LPDWORD;

// ---------------------------------------------------------------------------
// Size types
// ---------------------------------------------------------------------------
typedef size_t      SIZE_T;
typedef uintptr_t   ULONG_PTR;

// ---------------------------------------------------------------------------
// HRESULT
// ---------------------------------------------------------------------------
typedef int32_t HRESULT;

#define S_OK     ((HRESULT)0)
#define E_FAIL   ((HRESULT)0x80004005L)

#define SUCCEEDED(hr) (((HRESULT)(hr)) >= 0)
#define FAILED(hr)    (((HRESULT)(hr)) <  0)

// ---------------------------------------------------------------------------
// LARGE_INTEGER
// ---------------------------------------------------------------------------
typedef union _LARGE_INTEGER {
    struct {
        uint32_t LowPart;
        int32_t  HighPart;
    };
    int64_t QuadPart;
} LARGE_INTEGER;

// ---------------------------------------------------------------------------
// FILETIME
// ---------------------------------------------------------------------------
typedef struct _FILETIME {
    DWORD dwLowDateTime;
    DWORD dwHighDateTime;
} FILETIME;

// ---------------------------------------------------------------------------
// SYSTEMTIME
// ---------------------------------------------------------------------------
typedef struct _SYSTEMTIME {
    WORD wYear;
    WORD wMonth;
    WORD wDayOfWeek;
    WORD wDay;
    WORD wHour;
    WORD wMinute;
    WORD wSecond;
    WORD wMilliseconds;
} SYSTEMTIME, _SYSTEMTIME;

// ---------------------------------------------------------------------------
// Miscellaneous macros and constants
// ---------------------------------------------------------------------------
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#define ZeroMemory(dest, len) memset((dest), 0, (len))
#define FILE_ATTRIBUTE_DIRECTORY 0x10
#define CONST const
#define TRUE 1
#define FALSE 0
#define GENERIC_READ  0x80000000L
#define GENERIC_WRITE 0x40000000L
#define OPEN_EXISTING 3
#define CREATE_ALWAYS 2
#define FILE_ATTRIBUTE_NORMAL 0x80

// RTL_CRITICAL_SECTION alias
typedef struct _CRITICAL_SECTION _RTL_CRITICAL_SECTION;

// ---------------------------------------------------------------------------
// XInput structs
// ---------------------------------------------------------------------------
typedef struct _XINPUT_GAMEPAD {
    WORD  wButtons;
    BYTE  bLeftTrigger;
    BYTE  bRightTrigger;
    short sThumbLX;
    short sThumbLY;
    short sThumbRX;
    short sThumbRY;
} XINPUT_GAMEPAD;

typedef struct _XINPUT_STATE {
    DWORD          dwPacketNumber;
    XINPUT_GAMEPAD Gamepad;
} XINPUT_STATE;

typedef struct _XINPUT_VIBRATION {
    WORD wLeftMotorSpeed;
    WORD wRightMotorSpeed;
} XINPUT_VIBRATION;

// ---------------------------------------------------------------------------
// XInput button constants
// ---------------------------------------------------------------------------
#define XINPUT_GAMEPAD_DPAD_UP        0x0001
#define XINPUT_GAMEPAD_DPAD_DOWN      0x0002
#define XINPUT_GAMEPAD_DPAD_LEFT      0x0004
#define XINPUT_GAMEPAD_DPAD_RIGHT     0x0008
#define XINPUT_GAMEPAD_START          0x0010
#define XINPUT_GAMEPAD_BACK           0x0020
#define XINPUT_GAMEPAD_LEFT_THUMB     0x0040
#define XINPUT_GAMEPAD_RIGHT_THUMB    0x0080
#define XINPUT_GAMEPAD_LEFT_SHOULDER  0x0100
#define XINPUT_GAMEPAD_RIGHT_SHOULDER 0x0200
#define XINPUT_GAMEPAD_A              0x1000
#define XINPUT_GAMEPAD_B              0x2000
#define XINPUT_GAMEPAD_X              0x4000
#define XINPUT_GAMEPAD_Y              0x8000

// ---------------------------------------------------------------------------
// CRITICAL_SECTION stub
// ---------------------------------------------------------------------------
typedef struct _CRITICAL_SECTION {
    int _unused;
} CRITICAL_SECTION;

inline void InitializeCriticalSection(CRITICAL_SECTION*) {}
inline void InitializeCriticalSectionAndSpinCount(CRITICAL_SECTION*, DWORD) {}
inline void EnterCriticalSection(CRITICAL_SECTION*) {}
inline void LeaveCriticalSection(CRITICAL_SECTION*) {}
inline void DeleteCriticalSection(CRITICAL_SECTION*) {}

#endif // _WIN32 / Linux

// ---------------------------------------------------------------------------
// Common includes and types
// ---------------------------------------------------------------------------
#include <assert.h>
#include <cstdint>

#ifdef _WIN32
typedef unsigned __int64 __uint64;
#else
typedef uint64_t __uint64;
#endif
