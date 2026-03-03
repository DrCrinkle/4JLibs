# Linux Platform Support Implementation Plan

> **For Claude:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Enable 4JLibs to compile and link on Linux using standard C++ replacements for Windows APIs, SDL3 for input, and renderer stubs.

**Architecture:** Platform.h becomes a routing header that provides Windows type definitions on Linux. Standard C++ (std::mutex, std::chrono, std::filesystem) replaces Windows-specific APIs on both platforms. D3D11 types are forward-declared as stubs on Linux. SDL3 replaces XInput on both platforms.

**Tech Stack:** C++20, CMake 3.24+, SDL3, std::mutex, std::chrono, std::filesystem

---

### Task 1: Platform.h — Cross-Platform Routing Header

**Files:**
- Modify: `include/4JLibs/Platform.h`

**Step 1: Rewrite Platform.h with conditional compilation**

```cpp
#pragma once

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <Xinput.h>
#else
// --- Windows type compatibility layer for Linux ---
#include <cstdint>
#include <cstring>
#include <cwchar>

// Basic types
typedef uint32_t DWORD;
typedef uint64_t ULONGLONG;
typedef int32_t LONG;
typedef int64_t LONGLONG;
typedef uint16_t WORD;
typedef uint8_t BYTE;
typedef int32_t BOOL;
typedef int32_t INT;
typedef unsigned int UINT;
typedef float FLOAT;
typedef void VOID;
typedef char CHAR;
typedef wchar_t WCHAR;

// Pointer types
typedef void *PVOID;
typedef void *LPVOID;
typedef void *HANDLE;
typedef const char *LPCSTR;
typedef const wchar_t *LPCWSTR;
typedef wchar_t *LPWSTR;
typedef BYTE *PBYTE;
typedef DWORD *LPDWORD;

// Size types
typedef size_t SIZE_T;
typedef uintptr_t ULONG_PTR;

// HRESULT
typedef int32_t HRESULT;
#define S_OK ((HRESULT)0)
#define E_FAIL ((HRESULT)0x80004005)
#define SUCCEEDED(hr) (((HRESULT)(hr)) >= 0)
#define FAILED(hr) (((HRESULT)(hr)) < 0)

// LARGE_INTEGER (used in timing code that will be replaced, but needed for struct compat)
typedef union _LARGE_INTEGER {
    struct { uint32_t LowPart; int32_t HighPart; };
    int64_t QuadPart;
} LARGE_INTEGER;

// FILETIME
typedef struct _FILETIME {
    DWORD dwLowDateTime;
    DWORD dwHighDateTime;
} FILETIME;

// SYSTEMTIME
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

// Handle sentinel
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)

// Memory helpers
#define ZeroMemory(dest, size) memset((dest), 0, (size))

// File attributes
#define FILE_ATTRIBUTE_DIRECTORY 0x10

// XInput stubs
typedef struct _XINPUT_GAMEPAD {
    WORD wButtons;
    BYTE bLeftTrigger;
    BYTE bRightTrigger;
    short sThumbLX;
    short sThumbLY;
    short sThumbRX;
    short sThumbRY;
} XINPUT_GAMEPAD;

typedef struct _XINPUT_STATE {
    DWORD dwPacketNumber;
    XINPUT_GAMEPAD Gamepad;
} XINPUT_STATE;

typedef struct _XINPUT_VIBRATION {
    WORD wLeftMotorSpeed;
    WORD wRightMotorSpeed;
} XINPUT_VIBRATION;

// XInput button constants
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

// CRITICAL_SECTION stub (will be replaced by std::mutex in Task 4+5)
// Needed temporarily for headers that reference the type before we convert them
typedef struct _RTL_CRITICAL_SECTION {
    void *padding[5];
} CRITICAL_SECTION, _RTL_CRITICAL_SECTION;

inline void InitializeCriticalSection(CRITICAL_SECTION *) {}
inline void InitializeCriticalSectionAndSpinCount(CRITICAL_SECTION *, DWORD) {}
inline void EnterCriticalSection(CRITICAL_SECTION *) {}
inline void LeaveCriticalSection(CRITICAL_SECTION *) {}
inline void DeleteCriticalSection(CRITICAL_SECTION *) {}

#endif // _WIN32

#include <assert.h>
#include <cstdint>

#ifndef _WIN32
typedef uint64_t __uint64;
#else
typedef unsigned __int64 __uint64;
#endif
```

**Step 2: Verify compilation of Platform.h alone**

Run: `echo '#include "4JLibs/Platform.h"' | g++ -std=c++20 -I include -x c++ -c - -o /dev/null`
Expected: Compiles with no errors.

**Step 3: Commit**

```bash
git add include/4JLibs/Platform.h
git commit -m "feat: make Platform.h cross-platform with Linux type definitions"
```

---

### Task 2: Root CMakeLists.txt — Cross-Platform Build System

**Files:**
- Modify: `CMakeLists.txt`

**Step 1: Replace Windows-only gate with cross-platform configuration**

Replace the file contents with:

```cmake
cmake_minimum_required(VERSION 3.24)

if(POLICY CMP0141)
    cmake_policy(SET CMP0141 NEW)
endif()

project(4JLibs LANGUAGES C CXX)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Use a 64-bit generator/toolchain (x64).")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Platform detection
if(WIN32)
    set(FOURJ_PLATFORM "Windows")
elseif(UNIX AND NOT APPLE)
    set(FOURJ_PLATFORM "Linux")
else()
    message(FATAL_ERROR "Unsupported platform. Only Windows and Linux are supported.")
endif()

message(STATUS "Building 4JLibs for ${FOURJ_PLATFORM}")

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT
        "$<$<CONFIG:Debug>:Embedded>$<$<CONFIG:RelWithDebInfo>:ProgramDatabase>"
    )
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS UNICODE _UNICODE)
    add_compile_options(
        $<$<COMPILE_LANGUAGE:C,CXX>:/W3>
        $<$<COMPILE_LANGUAGE:C,CXX>:/MP>
        $<$<COMPILE_LANGUAGE:C,CXX>:/FS>
        $<$<COMPILE_LANGUAGE:CXX>:/EHsc>
    )
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(
        -Wall
        -Wextra
        -Wno-unused-parameter
        -Wno-missing-field-initializers
    )
endif()

# SDL3 (used by Input module on all platforms)
find_package(SDL3 QUIET)
if(NOT SDL3_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        SDL3
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG main
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(SDL3)
endif()

add_subdirectory(Input)
add_subdirectory(Profile)
add_subdirectory(Render)
add_subdirectory(Storage)

install(
    FILES
        include/4JLibs/4J_Input.h
        include/4JLibs/4J_Profile.h
        include/4JLibs/4J_Render.h
        include/4JLibs/4J_Storage.h
        include/4JLibs/Platform.h
        include/4JLibs/extraX64.h
    DESTINATION include/4JLibs
)

# Use platform-neutral target names
set(_INSTALL_TARGETS
    4JLibs.${FOURJ_PLATFORM}.Input
    4JLibs.${FOURJ_PLATFORM}.Profile
    4JLibs.${FOURJ_PLATFORM}.Render
    4JLibs.${FOURJ_PLATFORM}.Storage
)

install(TARGETS ${_INSTALL_TARGETS}
    ARCHIVE DESTINATION lib/$<CONFIG>
)
```

**Step 2: Test CMake configuration on Linux**

Run: `cmake -B build -DCMAKE_BUILD_TYPE=Debug`
Expected: Configuration succeeds (build will fail until module CMakeLists are updated).

**Step 3: Commit**

```bash
git add CMakeLists.txt
git commit -m "feat: make root CMakeLists.txt cross-platform with SDL3 support"
```

---

### Task 3: Module CMakeLists.txt — Platform-Aware Targets

**Files:**
- Modify: `Input/CMakeLists.txt`
- Modify: `Profile/CMakeLists.txt`
- Modify: `Render/CMakeLists.txt`
- Modify: `Storage/CMakeLists.txt`

**Step 1: Update Input/CMakeLists.txt**

```cmake
cmake_minimum_required(VERSION 3.25 FATAL_ERROR)

project(4JLibs.${FOURJ_PLATFORM}.Input LANGUAGES CXX)

add_library(${PROJECT_NAME} STATIC
    4J_Input.cpp
    INP_ForceFeedback.cpp
    INP_Keyboard.cpp
    INP_Main.cpp
    INP_StringCheck.cpp
    LinkedList.cpp
    stdafx.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(${PROJECT_NAME} PRIVATE SDL3::SDL3)

target_precompile_headers(${PROJECT_NAME} PRIVATE
    stdafx.h
)

set_target_properties(${PROJECT_NAME} PROPERTIES
    PREFIX ""
    OUTPUT_NAME "4J_Input"
)
```

**Step 2: Update Profile/CMakeLists.txt**

```cmake
cmake_minimum_required(VERSION 3.25 FATAL_ERROR)

project(4JLibs.${FOURJ_PLATFORM}.Profile LANGUAGES CXX)

add_library(${PROJECT_NAME} STATIC
    4J_Profile.cpp
    PRO_AwardManager.cpp
    PRO_Data.cpp
    PRO_Main.cpp
    PRO_RichPresence.cpp
    PRO_Sys.cpp
    stdafx.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/include
)

target_precompile_headers(${PROJECT_NAME} PRIVATE
    stdafx.h
)

set_target_properties(${PROJECT_NAME} PROPERTIES
    PREFIX ""
    OUTPUT_NAME "4J_Profile"
)
```

**Step 3: Update Render/CMakeLists.txt**

```cmake
cmake_minimum_required(VERSION 3.25 FATAL_ERROR)

project(4JLibs.${FOURJ_PLATFORM}.Render LANGUAGES C CXX)

set(LIBPNG_SOURCES
    libpng/png.c
    libpng/pngerror.c
    libpng/pngget.c
    libpng/pngmem.c
    libpng/pngpread.c
    libpng/pngread.c
    libpng/pngrio.c
    libpng/pngrtran.c
    libpng/pngrutil.c
    libpng/pngset.c
    libpng/pngtest.c
    libpng/pngtrans.c
    libpng/pngwio.c
    libpng/pngwrite.c
    libpng/pngwtran.c
    libpng/pngwutil.c
)

add_library(${PROJECT_NAME} STATIC
    ${LIBPNG_SOURCES}
    4J_Render.cpp
    microprofile/microprofile.cpp
    RendererCBuff.cpp
    RendererCore.cpp
    RendererMatrix.cpp
    RendererState.cpp
    RendererTexture.cpp
    RendererVertex.cpp
    stdafx.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/libpng
    ${CMAKE_CURRENT_SOURCE_DIR}/microprofile
    ${CMAKE_CURRENT_SOURCE_DIR}/zlib
)

target_precompile_headers(${PROJECT_NAME} PRIVATE
    stdafx.h
)

set_target_properties(${PROJECT_NAME} PROPERTIES
    PREFIX ""
    OUTPUT_NAME "4J_Render"
)

set_source_files_properties(${LIBPNG_SOURCES} PROPERTIES
    SKIP_PRECOMPILE_HEADERS ON
)
```

**Step 4: Update Storage/CMakeLists.txt**

```cmake
cmake_minimum_required(VERSION 3.25 FATAL_ERROR)

project(4JLibs.${FOURJ_PLATFORM}.Storage LANGUAGES CXX)

add_library(${PROJECT_NAME} STATIC
    4J_Storage.cpp
    stdafx.cpp
    STO_DLC.cpp
    STO_Main.cpp
    STO_SaveGame.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/include
)

target_precompile_headers(${PROJECT_NAME} PRIVATE
    stdafx.h
)

set_target_properties(${PROJECT_NAME} PROPERTIES
    PREFIX ""
    OUTPUT_NAME "4J_Storage"
)
```

**Step 5: Commit**

```bash
git add Input/CMakeLists.txt Profile/CMakeLists.txt Render/CMakeLists.txt Storage/CMakeLists.txt
git commit -m "feat: make module CMakeLists.txt platform-aware"
```

---

### Task 4: D3D11 Stubs for Linux — Render Public API Compatibility

**Files:**
- Create: `include/4JLibs/D3D11Stubs.h`
- Modify: `include/4JLibs/4J_Render.h`
- Modify: `Render/stdafx.h`
- Modify: `Render/Renderer.h`

The 4J_Render.h public header uses D3D11 types directly (ID3D11Device*, IDXGISwapChain*, etc.) and defines GL_ constants referencing D3D11 blend/comparison enums. On Linux, we need stub definitions.

**Step 1: Create D3D11Stubs.h**

```cpp
#pragma once
// D3D11 type and enum stubs for Linux compilation.
// These allow headers that reference D3D11 types to compile on non-Windows.
// The actual renderer is stubbed (no-op) on Linux.

#ifndef _WIN32

#include <cstdint>

// Forward-declare D3D11 interfaces as opaque structs
struct ID3D11Device;
struct ID3D11DeviceContext;
struct IDXGISwapChain;
struct ID3D11Texture2D;
struct ID3D11Buffer;
struct ID3D11ShaderResourceView;
struct ID3D11RenderTargetView;
struct ID3D11DepthStencilView;
struct ID3D11PixelShader;
struct ID3D11VertexShader;
struct ID3D11InputLayout;
struct ID3D11BlendState;
struct ID3D11DepthStencilState;
struct ID3D11RasterizerState;
struct ID3D11SamplerState;
struct ID3DUserDefinedAnnotation;

// D3D11 structures (minimal stubs)
typedef struct D3D11_RECT {
    long left, top, right, bottom;
} D3D11_RECT;

typedef struct D3D11_MAPPED_SUBRESOURCE {
    void *pData;
    uint32_t RowPitch;
    uint32_t DepthPitch;
} D3D11_MAPPED_SUBRESOURCE;

typedef struct D3D11_VIEWPORT {
    float TopLeftX, TopLeftY, Width, Height, MinDepth, MaxDepth;
} D3D11_VIEWPORT;

// Blend desc stub
typedef struct D3D11_RENDER_TARGET_BLEND_DESC {
    int BlendEnable;
    int SrcBlend, DestBlend, BlendOp;
    int SrcBlendAlpha, DestBlendAlpha, BlendOpAlpha;
    uint8_t RenderTargetWriteMask;
} D3D11_RENDER_TARGET_BLEND_DESC;

typedef struct D3D11_BLEND_DESC {
    int AlphaToCoverageEnable;
    int IndependentBlendEnable;
    D3D11_RENDER_TARGET_BLEND_DESC RenderTarget[8];
} D3D11_BLEND_DESC;

typedef struct D3D11_DEPTH_STENCILOP_DESC {
    int StencilFailOp, StencilDepthFailOp, StencilPassOp, StencilFunc;
} D3D11_DEPTH_STENCILOP_DESC;

typedef struct D3D11_DEPTH_STENCIL_DESC {
    int DepthEnable;
    int DepthWriteMask;
    int DepthFunc;
    int StencilEnable;
    uint8_t StencilReadMask;
    uint8_t StencilWriteMask;
    D3D11_DEPTH_STENCILOP_DESC FrontFace;
    D3D11_DEPTH_STENCILOP_DESC BackFace;
} D3D11_DEPTH_STENCIL_DESC;

typedef struct D3D11_RASTERIZER_DESC {
    int FillMode, CullMode;
    int FrontCounterClockwise, DepthBias;
    float DepthBiasClamp, SlopeScaledDepthBias;
    int DepthClipEnable, ScissorEnable, MultisampleEnable, AntialiasedLineEnable;
} D3D11_RASTERIZER_DESC;

// Enums as integer constants
enum D3D11_BLEND {
    D3D11_BLEND_ZERO = 1,
    D3D11_BLEND_ONE = 2,
    D3D11_BLEND_SRC_COLOR = 3,
    D3D11_BLEND_INV_SRC_COLOR = 4,
    D3D11_BLEND_SRC_ALPHA = 5,
    D3D11_BLEND_INV_SRC_ALPHA = 6,
    D3D11_BLEND_DEST_ALPHA = 7,
    D3D11_BLEND_INV_DEST_ALPHA = 8,
    D3D11_BLEND_DEST_COLOR = 9,
    D3D11_BLEND_INV_DEST_COLOR = 10,
    D3D11_BLEND_BLEND_FACTOR = 14,
    D3D11_BLEND_INV_BLEND_FACTOR = 15,
};

enum D3D11_COMPARISON_FUNC {
    D3D11_COMPARISON_NEVER = 1,
    D3D11_COMPARISON_LESS = 2,
    D3D11_COMPARISON_EQUAL = 3,
    D3D11_COMPARISON_LESS_EQUAL = 4,
    D3D11_COMPARISON_GREATER = 5,
    D3D11_COMPARISON_NOT_EQUAL = 6,
    D3D11_COMPARISON_GREATER_EQUAL = 7,
    D3D11_COMPARISON_ALWAYS = 8,
};

enum D3D_PRIMITIVE_TOPOLOGY {
    D3D_PRIMITIVE_TOPOLOGY_UNDEFINED = 0,
    D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST = 4,
    D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP = 5,
    D3D_PRIMITIVE_TOPOLOGY_LINELIST = 2,
    D3D_PRIMITIVE_TOPOLOGY_LINESTRIP = 3,
};

enum DXGI_FORMAT {
    DXGI_FORMAT_UNKNOWN = 0,
    DXGI_FORMAT_R8G8B8A8_UNORM = 28,
    DXGI_FORMAT_B8G8R8A8_UNORM = 87,
};

// DirectXMath stubs
namespace DirectX {
    struct XMMATRIX {
        float m[4][4];
    };
    struct XMFLOAT4 {
        float x, y, z, w;
    };
}

#endif // !_WIN32
```

**Step 2: Modify 4J_Render.h to conditionally include D3D11**

At the top of `include/4JLibs/4J_Render.h`, change:
```cpp
#pragma once

#include "Platform.h"

#ifdef _WIN32
#include <d3d11.h>
#include <d3d11_1.h>
#else
#include "D3D11Stubs.h"
#endif
```

**Step 3: Modify Render/stdafx.h to conditionally include D3D11**

```cpp
#ifndef PCH_H
#define PCH_H
// (keep existing license header)
#include "4JLibs/Platform.h"

#ifdef _WIN32
#include <d3d11.h>
#include <d3d11_1.h>
#include <DirectXMath.h>
#else
#include "4JLibs/D3D11Stubs.h"
#endif

#endif //PCH_H
```

**Step 4: Commit**

```bash
git add include/4JLibs/D3D11Stubs.h include/4JLibs/4J_Render.h Render/stdafx.h
git commit -m "feat: add D3D11 type stubs for Linux compilation"
```

---

### Task 5: Renderer — Stub All D3D11 Calls on Linux

**Files:**
- Modify: `Render/RendererCore.cpp`
- Modify: `Render/RendererCBuff.cpp`
- Modify: `Render/RendererState.cpp`
- Modify: `Render/RendererTexture.cpp`
- Modify: `Render/RendererVertex.cpp`
- Modify: `Render/4J_Render.cpp`
- Modify: `Render/Renderer.h`
- Modify: `Render/microprofile/microprofile.config.h`

**Strategy:** Wrap each file's implementation in `#ifdef _WIN32` blocks. On Linux, provide empty/no-op function bodies for every method. The `Renderer.h` struct members that are D3D11 types need `#ifdef _WIN32` guards.

**Step 1: Update microprofile.config.h**

```cpp
#define MICROPROFILE_ENABLED 1
#ifdef _WIN32
#define MICROPROFILE_GPU_TIMERS_D3D11 1
#define MICROPROFILE_GPU_TIMERS_D3D12 1
#else
#define MICROPROFILE_GPU_TIMERS_D3D11 0
#define MICROPROFILE_GPU_TIMERS_D3D12 0
#endif
```

**Step 2: Wrap Renderer.h D3D11 members**

In `Render/Renderer.h`, the `Context` struct and `Renderer` class have many D3D11 pointer members. Wrap them:

For each D3D11 member field (ID3D11Device*, ID3D11Buffer*, etc.):
```cpp
#ifdef _WIN32
    ID3D11Device *m_pDevice;
    // ... all other D3D11 members ...
#endif
```

For the `Context` constructor signature:
```cpp
#ifdef _WIN32
    Context(ID3D11Device *device, ID3D11DeviceContext *deviceContext);
#else
    Context();
#endif
```

For `CommandBuffer::EndRecording`:
```cpp
#ifdef _WIN32
    void EndRecording(ID3D11Device *device);
#else
    void EndRecording();
#endif
```

**Step 3: Wrap each Renderer .cpp file**

For each of RendererCore.cpp, RendererCBuff.cpp, RendererState.cpp, RendererTexture.cpp, RendererVertex.cpp, 4J_Render.cpp:

Wrap ALL D3D11 API calls in `#ifdef _WIN32`. Where the entire function body is D3D11-specific, provide a Linux no-op:

Example pattern for RendererCore.cpp:
```cpp
void Renderer::Initialise(ID3D11Device *pDevice, IDXGISwapChain *pSwapChain)
{
#ifdef _WIN32
    // ... existing D3D11 initialization code ...
#endif
}
```

For functions that return values, return sensible defaults:
```cpp
bool Renderer::IsWidescreen()
{
#ifdef _WIN32
    // ... existing code ...
#else
    return true;
#endif
}
```

**Step 4: Replace CRITICAL_SECTION with std::mutex in RendererCBuff.cpp and Renderer.h**

In `Render/Renderer.h`:
```cpp
#include <mutex>
// ...
// Replace: static _RTL_CRITICAL_SECTION totalAllocCS;
static std::mutex totalAllocMutex;
// Replace: _RTL_CRITICAL_SECTION m_commandBufferCS;
std::mutex m_commandBufferMutex;
```

In `Render/RendererCBuff.cpp`, replace all:
- `EnterCriticalSection(&Renderer::totalAllocCS)` → `Renderer::totalAllocMutex.lock()`
- `LeaveCriticalSection(&Renderer::totalAllocCS)` → `Renderer::totalAllocMutex.unlock()`
- `EnterCriticalSection(&m_commandBufferCS)` → `m_commandBufferMutex.lock()`
- `LeaveCriticalSection(&m_commandBufferCS)` → `m_commandBufferMutex.unlock()`

In `Render/RendererCore.cpp`:
- Remove `InitializeCriticalSection(&totalAllocCS)` and `InitializeCriticalSection(&m_commandBufferCS)` calls

**Step 5: Commit**

```bash
git add Render/
git commit -m "feat: stub D3D11 renderer on Linux, replace CRITICAL_SECTION with std::mutex"
```

---

### Task 6: extraX64.h — Replace CRITICAL_SECTION with std::mutex

**Files:**
- Modify: `include/4JLibs/extraX64.h`

**Step 1: Replace CRITICAL_SECTION in XLockFreeStack**

Change the XLockFreeStack class:
```cpp
#include <mutex>

template <typename T> class XLockFreeStack
{
    std::vector<T *> intStack;
public:
    XLockFreeStack() {}
    ~XLockFreeStack() {}
    void Initialize() {}
    void Push(T *data)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        intStack.push_back(data);
    }
    T *Pop()
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (intStack.size())
        {
            T* ret = intStack.back();
            intStack.pop_back();
            return ret;
        }
        return NULL;
    }
private:
    std::mutex m_mutex;
};
```

**Step 2: Commit**

```bash
git add include/4JLibs/extraX64.h
git commit -m "feat: replace CRITICAL_SECTION with std::mutex in XLockFreeStack"
```

---

### Task 7: Input Module — SDL3 Replacement for XInput

**Files:**
- Modify: `Input/INP_Main.h`
- Modify: `Input/INP_Main.cpp`
- Modify: `Input/INP_ForceFeedback.h`
- Modify: `Input/INP_ForceFeedback.cpp`

**Step 1: Update INP_Main.h — Replace XINPUT_STATE and LARGE_INTEGER**

Replace the JOYPAD::m_pInputStates member type and TimeInfo timing fields:
```cpp
#include <SDL3/SDL.h>
#include <chrono>

// In JOYPAD struct:
// Remove: XINPUT_STATE *m_pInputStates;
// Add:    SDL_Gamepad *m_pGamepad;

// In TimeInfo struct, replace LARGE_INTEGER with chrono:
struct TimeInfo
{
    std::chrono::steady_clock::time_point m_startTime;
    std::chrono::steady_clock::duration m_totalHoldDuration;
    float m_fTotalHoldTime;
    float m_fLastRepeatTime;
    bool m_bInitialPressHandled;
};

// Replace LARGE_INTEGER m_LastActivityTime with:
std::chrono::steady_clock::time_point m_LastActivityTime[MAX_JOYPADS];

// Remove: LPVOID m_pDebugSequenceParam;
// Replace: void *m_pDebugSequenceParam;

// Remove: float m_fTickToSeconds;
// (no longer needed with std::chrono)
```

**Step 2: Rewrite INP_Main.cpp UpdateJoypads() to use SDL3**

Replace `XInputGetState(i, ...)` with SDL3 gamepad polling:
```cpp
#include <SDL3/SDL.h>

// In CInput::Initialise — initialize SDL gamepad subsystem:
SDL_Init(SDL_INIT_GAMEPAD);
for (int i = 0; i < MAX_JOYPADS; i++)
{
    m_Joypads[i].m_pGamepad = nullptr;
    // ... existing init code minus XINPUT_STATE allocation ...
}

// In UpdateJoypads — poll SDL gamepads:
bool CInput::UpdateJoypads()
{
    SDL_UpdateGamepads();

    for (int i = 0; i < MAX_JOYPADS; i++)
    {
        JOYPAD *pThisPad = &m_Joypads[i];
        pThisPad->m_uiOldButtons = pThisPad->m_uiButtons;
        pThisPad->m_uiButtons = 0;
        // reset axes...
    }

    // Open/close gamepads as they connect/disconnect
    int count = 0;
    SDL_JoystickID *joysticks = SDL_GetGamepads(&count);

    for (int i = 0; i < MAX_JOYPADS; i++)
    {
        JOYPAD *pThisPad = &m_Joypads[i];
        bool bOldIsConnected = pThisPad->m_bIsConnected;

        if (i < count && joysticks)
        {
            if (!pThisPad->m_pGamepad)
            {
                pThisPad->m_pGamepad = SDL_OpenGamepad(joysticks[i]);
            }
            pThisPad->m_bIsConnected = (pThisPad->m_pGamepad != nullptr);
        }
        else
        {
            if (pThisPad->m_pGamepad)
            {
                SDL_CloseGamepad(pThisPad->m_pGamepad);
                pThisPad->m_pGamepad = nullptr;
            }
            pThisPad->m_bIsConnected = false;
        }

        // ... connection state tracking same as before ...

        if (pThisPad->m_bIsConnected)
        {
            SetJoypadValues(pThisPad);
            // ... button pressed/released same as before ...
        }
    }
    SDL_free(joysticks);
    return true;
}
```

**Step 3: Rewrite SetJoypadValues() to read from SDL3**

```cpp
void CInput::SetJoypadValues(JOYPAD *pThisPad)
{
    SDL_Gamepad *pad = pThisPad->m_pGamepad;
    if (!pad) return;

    // Buttons — map SDL to existing _360_JOY_BUTTON_* constants
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_SOUTH))
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_A;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_EAST))
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_B;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_WEST))
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_X;
    if (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_NORTH))
        pThisPad->m_uiButtons |= _360_JOY_BUTTON_Y;
    // ... map all buttons (start, back, shoulders, dpad, thumbs) ...

    // Triggers
    int16_t lt = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
    int16_t rt = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
    pThisPad->m_ucLeftTriggerState = (lt >> 7) & 0xFF;  // Scale 0-32767 to 0-255
    pThisPad->m_ucRightTriggerState = (rt >> 7) & 0xFF;
    if (lt > 16383) pThisPad->m_uiButtons |= _360_JOY_BUTTON_LT;
    if (rt > 16383) pThisPad->m_uiButtons |= _360_JOY_BUTTON_RT;

    // Analog sticks
    int16_t lx = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX);
    int16_t ly = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY);
    int16_t rx = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTX);
    int16_t ry = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTY);

    // Apply deadzone and normalize (reuse existing deadzone logic)
    // ... same pattern as original but reading from lx/ly/rx/ry instead of XINPUT_GAMEPAD ...
}
```

**Step 4: Replace QueryPerformanceCounter with std::chrono**

In `INP_Main.cpp`:
```cpp
void CInput::InitTime(void)
{
    // No longer needed — std::chrono handles this
    for (int i = 0; i < MAX_JOYPADS; i++)
    {
        m_LastActivityTime[i] = std::chrono::steady_clock::time_point{};
    }
}

void CInput::GetStartTime(int iPad, int iKey)
{
    auto now = std::chrono::steady_clock::now();
    m_Timers[iPad][iKey].m_startTime = now;
    m_Timers[iPad][iKey].m_totalHoldDuration = std::chrono::steady_clock::duration::zero();
    m_Timers[iPad][iKey].m_fTotalHoldTime = 0;
    m_Timers[iPad][iKey].m_fLastRepeatTime = 0;
    m_Timers[iPad][iKey].m_bInitialPressHandled = false;
    m_LastActivityTime[iPad] = now;
}

void CInput::UpdateTime(int iPad, int iKey)
{
    auto now = std::chrono::steady_clock::now();
    auto delta = now - m_Timers[iPad][iKey].m_startTime;
    m_Timers[iPad][iKey].m_totalHoldDuration += delta;
    m_Timers[iPad][iKey].m_startTime = now;
    float deltaSecs = std::chrono::duration<float>(delta).count();
    m_Timers[iPad][iKey].m_fTotalHoldTime += deltaSecs;
    m_LastActivityTime[iPad] = now;
}

FLOAT CInput::GetIdleSeconds(int iPad)
{
    auto now = std::chrono::steady_clock::now();
    return std::chrono::duration<float>(now - m_LastActivityTime[iPad]).count();
}
```

**Step 5: Rewrite INP_ForceFeedback.cpp to use SDL3 + std::chrono**

```cpp
void CForceFeedback::Initialise(...)
{
    m_Effects = new FF_EFFECT[MAX_EFFECTS];
    m_EffectC = 0;
    m_TicksPerSecond = 1.0f; // Not used with chrono
    m_unkBool = 0;
}

void CForceFeedback::AddRumble(unsigned int uiPad, WORD leftMotorSpeed, WORD rightMotorSpeed, float fSeconds)
{
    RUMBLE_EFFECT *pRumble = new RUMBLE_EFFECT();
    auto now = std::chrono::steady_clock::now();
    auto endTime = now + std::chrono::duration_cast<std::chrono::steady_clock::duration>(
        std::chrono::duration<float>(fSeconds));
    pRumble->m_TimeLeft = endTime.time_since_epoch().count();
    pRumble->m_RumbleData.wLeftMotorSpeed = leftMotorSpeed;
    pRumble->m_RumbleData.wRightMotorSpeed = rightMotorSpeed;
    pRumble->m_Pad = uiPad;
    m_RumbleList.AddToTail(pRumble);
}

void CForceFeedback::Tick(void)
{
    // Process effects...
    auto now = std::chrono::steady_clock::now();
    uint64_t nowTicks = now.time_since_epoch().count();

    LinkedList::_LL_NODE *pRumbleNode = m_RumbleList.m_Head;
    while (pRumbleNode)
    {
        RUMBLE_EFFECT *pRumble = pRumbleNode->GetDataAs<RUMBLE_EFFECT>();
        if (pRumble->m_TimeLeft <= nowTicks)
        {
            // Stop rumble via SDL3
            // SDL_RumbleGamepad(gamepad, 0, 0, 0);
            // ... cleanup same as before ...
        }
        else
        {
            // Apply rumble via SDL3
            // SDL_RumbleGamepad(gamepad, leftMotor, rightMotor, duration);
            pRumbleNode = pRumbleNode->m_Next;
        }
    }
}
```

**Step 6: Commit**

```bash
git add Input/
git commit -m "feat: replace XInput with SDL3, QueryPerformanceCounter with std::chrono"
```

---

### Task 8: Storage Module — std::filesystem + Standard I/O

**Files:**
- Modify: `Storage/STO_SaveGame.cpp`
- Modify: `Storage/STO_DLC.cpp`

**Step 1: Rewrite STO_SaveGame.cpp with std::filesystem**

Add includes:
```cpp
#include <filesystem>
#include <fstream>
#include <ctime>
namespace fs = std::filesystem;
```

Replace key functions:

```cpp
CSaveGame::CSaveGame()
{
    m_pSaveData = nullptr;
    m_uiSaveSize = 0;
    m_bIsSafeDisabled = false;
    memset(m_szSaveUniqueName, 0, sizeof(m_szSaveUniqueName));
    memset(m_szSaveTitle, 0, sizeof(m_szSaveTitle));
    m_pSaveDetails = nullptr;
    m_bHasSaveDetails = false;

    auto curDir = fs::current_path();
    snprintf(m_szSaveUniqueName, sizeof(m_szSaveUniqueName), "%s", curDir.string().c_str());

    fs::path gameDir = curDir / "Windows64" / "GameHDD";
    fs::create_directories(gameDir);
}

C4JStorage::ESaveGameState CSaveGame::GetSavesInfo(...)
{
    // ... setup ...
    auto curDir = fs::current_path();
    fs::path searchDir = curDir / "Windows64" / "GameHDD";

    int resultCount = 0;
    if (fs::exists(searchDir))
    {
        for (const auto &entry : fs::directory_iterator(searchDir))
        {
            if (entry.is_directory())
                resultCount++;
        }
    }
    // ... same logic but using fs::directory_iterator instead of FindFirstFile ...
}

C4JStorage::ESaveGameState CSaveGame::LoadSaveData(...)
{
    // ... setup ...
    auto curDir = fs::current_path();
    fs::path dirPath = curDir / "Windows64" / "GameHDD" / m_szSaveUniqueName;
    fs::create_directories(dirPath);
    fs::path filePath = dirPath / "saveData.ms";

    std::ifstream file(filePath, std::ios::binary);
    bool success = false;
    if (file.is_open())
    {
        file.read(static_cast<char*>(m_pSaveData), m_uiSaveSize);
        success = (file.gcount() == static_cast<std::streamsize>(m_uiSaveSize));
    }
    // ...
}

C4JStorage::ESaveGameState CSaveGame::SaveSaveData(...)
{
    auto curDir = fs::current_path();
    fs::path dirPath = curDir / "Windows64" / "GameHDD" / m_szSaveUniqueName;
    fs::create_directories(dirPath);
    fs::path filePath = dirPath / "saveData.ms";

    std::ofstream file(filePath, std::ios::binary);
    file.write(static_cast<const char*>(m_pSaveData), m_uiSaveSize);
    // ...
}

void CSaveGame::CreateSaveUniqueName(void)
{
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    struct tm tm_buf;
#ifdef _WIN32
    gmtime_s(&tm_buf, &time);
#else
    gmtime_r(&time, &tm_buf);
#endif
    snprintf(m_szSaveUniqueName, sizeof(m_szSaveUniqueName),
             "%4d%02d%02d%02d%02d%02d",
             tm_buf.tm_year + 1900, tm_buf.tm_mon + 1, tm_buf.tm_mday,
             tm_buf.tm_hour, tm_buf.tm_min, tm_buf.tm_sec);
}
```

Also replace `strcpy_s` → `snprintf`, `sprintf` → `snprintf` throughout.

**Step 2: Rewrite STO_DLC.cpp with std::filesystem**

Replace `GetFileAttributesA` with `fs::exists` + `fs::is_directory`:
```cpp
bool validDir = fs::exists("Windows64Media/DLC") && fs::is_directory("Windows64Media/DLC");
```

Replace `FindFirstFileA`/`FindNextFileA` with `fs::directory_iterator`.

**Step 3: Commit**

```bash
git add Storage/
git commit -m "feat: replace Win32 file I/O with std::filesystem and standard streams"
```

---

### Task 9: Profile Module & Remaining Cleanup

**Files:**
- Possibly modify: `Profile/*.cpp` (mostly type compatibility, should work via Platform.h)
- Modify: `include/4JLibs/4J_Input.h` — ensure LPVOID/LPCWSTR available via Platform.h
- Modify: `include/4JLibs/4J_Storage.h` — same

**Step 1: Verify profile module compiles**

The profile module uses Windows types (DWORD, LPVOID, LPCWSTR, WCHAR) but these are now defined in Platform.h for Linux. Check if any additional Windows APIs are used.

**Step 2: Fix any remaining compilation issues**

Address any remaining uses of `_ASSERT` (MSVC-specific) — replace with `assert`.

**Step 3: Commit**

```bash
git add Profile/ include/
git commit -m "fix: ensure Profile module and public headers compile on Linux"
```

---

### Task 10: Full Build Verification

**Step 1: Configure and build on Linux**

```bash
cd /home/taylor/projects/4JLibs
cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build 2>&1 | head -100
```

Expected: All 4 libraries compile and link.

**Step 2: Fix any compilation errors**

Iterate on any remaining errors. Common issues:
- Missing `#include <mutex>` in files that use std::mutex
- Missing `#include <filesystem>` in storage files
- `swprintf` signature differences between MSVC and GCC
- `wcslen` may need `<cwchar>`

**Step 3: Verify Windows build is not broken**

If Windows build environment available, run:
```bash
cmake -B build-win -G "Visual Studio 17 2022" -A x64
cmake --build build-win --config Debug
```

**Step 4: Final commit**

```bash
git add -A
git commit -m "feat: complete Linux platform support for 4JLibs"
```
