cmake_minimum_required(VERSION 3.24)

if(POLICY CMP0141)
    cmake_policy(SET CMP0141 NEW)
endif()

project(4JLibs LANGUAGES C CXX)

if(WIN32)
    set(FOURJ_PLATFORM "Windows")
elseif(UNIX)
    set(FOURJ_PLATFORM "Linux")
else()
    message(FATAL_ERROR "Unsupported platform.")
endif()

message(STATUS "Building 4JLibs for ${FOURJ_PLATFORM}")

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Use a 64-bit generator/toolchain (x64).")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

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

install(TARGETS
    4JLibs.${FOURJ_PLATFORM}.Input
    4JLibs.${FOURJ_PLATFORM}.Profile
    4JLibs.${FOURJ_PLATFORM}.Render
    4JLibs.${FOURJ_PLATFORM}.Storage
    ARCHIVE DESTINATION lib/$<CONFIG>
)
