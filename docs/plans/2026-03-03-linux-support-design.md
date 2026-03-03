# Linux Platform Support for 4JLibs

## Summary

Add Linux build and runtime support to 4JLibs using standard C++ replacements for Windows APIs. SDL3 replaces XInput for input on both platforms. Renderer is stubbed on Linux (D3D11 kept on Windows).

## Strategy: Standard C++ + Minimal #ifdefs

Replace Windows-specific APIs with C++ standard library equivalents on **both platforms**, reducing platform-specific code. Only use `#ifdef` for things with no standard equivalent (D3D11, XInput removal).

## Changes by Module

### 1. Platform.h

- `#ifdef _WIN32`: include `Windows.h`
- `#else`: define type aliases (`DWORD` = `uint32_t`, `HANDLE` = `void*`, `LPVOID` = `void*`, etc.)
- Stub XInput structs on Linux (`XINPUT_STATE`, `XINPUT_GAMEPAD`, `XINPUT_VIBRATION`)
- Common: `<cstdint>`, `<mutex>`, `<chrono>`

### 2. Build System (CMake)

- Remove `WIN32`-only fatal error
- Add GCC/Clang compiler flags alongside MSVC
- SDL3 via `find_package(SDL3)` or `FetchContent`
- Conditional D3D11 linking (Windows only)

### 3. Threading → std::mutex (both platforms)

| Before | After |
|--------|-------|
| `CRITICAL_SECTION cs` | `std::mutex m` |
| `InitializeCriticalSection(&cs)` | _(implicit)_ |
| `EnterCriticalSection(&cs)` | `m.lock()` or `std::lock_guard` |
| `LeaveCriticalSection(&cs)` | `m.unlock()` or scope exit |
| `DeleteCriticalSection(&cs)` | _(implicit)_ |

Files: `RendererCBuff.cpp`, `RendererCore.cpp`, `extraX64.h`

### 4. Timing → std::chrono (both platforms)

| Before | After |
|--------|-------|
| `LARGE_INTEGER counter` | `auto now = std::chrono::steady_clock::now()` |
| `QueryPerformanceCounter(&counter)` | `duration_cast<microseconds>(...)` |
| `QueryPerformanceFrequency(&freq)` | _(not needed)_ |

Files: `INP_Main.cpp`, `INP_ForceFeedback.cpp`

### 5. File I/O → std::filesystem + streams (both platforms)

| Before | After |
|--------|-------|
| `CreateFileA` + `ReadFile` | `std::ifstream` |
| `CreateFileA` + `WriteFile` | `std::ofstream` |
| `FindFirstFileExA` / `FindNextFileA` | `std::filesystem::directory_iterator` |
| `CreateDirectoryA` | `std::filesystem::create_directories` |
| `GetCurrentDirectoryA` | `std::filesystem::current_path` |
| Backslash paths | `std::filesystem::path` with `/` |

Files: `STO_SaveGame.cpp`, `STO_DLC.cpp`

### 6. Input → SDL3 (both platforms, replaces XInput)

- Remove all XInput code
- Use `SDL_Gamepad` API for controller state polling
- Use SDL3 haptics/rumble for force feedback
- Map SDL gamepad buttons → existing button constants

### 7. Renderer → D3D11 Windows / stubs Linux

- Wrap D3D11 code in `#ifdef _WIN32`
- Linux: all render functions compile as no-ops
- Public `C4JRender` API surface unchanged

### 8. Type & Utility Cleanup

- `ZeroMemory()` → `memset()`
- `strcpy_s()` / `sprintf()` → `snprintf()`
- `unsigned __int64` → `uint64_t`
- Microprofile: leverage existing `#ifdef _WIN32` paths
