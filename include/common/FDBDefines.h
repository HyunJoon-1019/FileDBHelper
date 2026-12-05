/**
 * @file FDBDefines.h
 * @brief Core definitions for FileDBHelper
 *
 * Platform detection, export macros, and basic type definitions.
 */

#pragma once

#ifndef FDBDEFINES_H
#define FDBDEFINES_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// Platform Detection
// ============================================================================
#ifdef _WIN32
    #ifndef FDB_WINDOWS
        #define FDB_WINDOWS
    #endif
    #ifdef FDB_EXPORTS
        #define FDB_EXPORT __declspec(dllexport)
    #else
        #define FDB_EXPORT __declspec(dllimport)
    #endif
    #define FDB_CALL __stdcall
    #define FDB_PATH_SEPARATOR "\\"
#elif defined(__APPLE__)
    #define FDB_MACOS
    #ifdef FDB_EXPORTS
        #define FDB_EXPORT __attribute__((visibility("default")))
    #else
        #define FDB_EXPORT
    #endif
    #define FDB_CALL
    #define FDB_PATH_SEPARATOR "/"
#else
    #define FDB_LINUX
    #ifdef FDB_EXPORTS
        #define FDB_EXPORT __attribute__((visibility("default")))
    #else
        #define FDB_EXPORT
    #endif
    #define FDB_CALL
    #define FDB_PATH_SEPARATOR "/"
#endif

// ============================================================================
// API Macro
// ============================================================================
#define FDB_API    FDB_EXPORT FDB_CALL

#ifdef __cplusplus
    #define FDB_NOTHROW    noexcept
#else
    #define FDB_NOTHROW
#endif

// ============================================================================
// Basic Type Definitions
// ============================================================================
typedef int             FDBBool;
typedef int8_t          FDBInt8;
typedef int16_t         FDBInt16;
typedef int32_t         FDBInt32;
typedef int64_t         FDBInt64;
typedef uint8_t         FDBUInt8;
typedef uint16_t        FDBUInt16;
typedef uint32_t        FDBUInt32;
typedef uint64_t        FDBUInt64;
typedef float           FDBFloat32;
typedef double          FDBFloat64;
typedef size_t          FDBSize;
typedef char            FDBChar;

// Opaque handles (internal C++ objects hidden from C callers)
typedef void*           FDBWriterHandle;
typedef void*           FDBReaderHandle;

// ============================================================================
// Constants
// ============================================================================
#define FDB_TRUE           1
#define FDB_FALSE          0
#define FDB_NULL_HANDLE    ((void*)0)

#define FDB_MAX_COLUMNS        512
#define FDB_MAX_PATH_LEN       2048
#define FDB_MAX_NAME_LEN       256
#define FDB_MAX_ERROR_LEN      1024
#define FDB_MAX_KEY_LEN        256

// ============================================================================
// Cross-platform Safe String Macros
// ============================================================================
#ifdef FDB_WINDOWS
    #define FDB_STRCPY(dst, src, size)             strcpy_s(dst, size, src)
    #define FDB_STRNCPY(dst, src, count)           strncpy_s(dst, count, src, _TRUNCATE)
    #define FDB_SNPRINTF(buf, size, fmt, ...)      _snprintf_s(buf, size, _TRUNCATE, fmt, ##__VA_ARGS__)
    #define FDB_STRICMP(a, b)                      _stricmp(a, b)
#else
    #define FDB_STRCPY(dst, src, size)             do { strncpy(dst, src, (size)-1); (dst)[(size)-1] = '\0'; } while(0)
    #define FDB_STRNCPY(dst, src, count)           do { strncpy(dst, src, (count)-1); (dst)[(count)-1] = '\0'; } while(0)
    #define FDB_SNPRINTF(buf, size, fmt, ...)      snprintf(buf, size, fmt, ##__VA_ARGS__)
    #define FDB_STRICMP(a, b)                      strcasecmp(a, b)
#endif

#ifdef __cplusplus
}
#endif

#endif // FDBDEFINES_H
