/**
 * @file FDBEnums.h
 * @brief Enumerations for FileDBHelper
 *
 * Column data types, compression codecs, and result codes.
 */

#pragma once

#ifndef FDBENUMS_H
#define FDBENUMS_H

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// Column Data Types
// SQL standard types first; custom types can be added from FDB_TYPE_CUSTOM_BASE
//
// NOTE: Numeric values are part of the stable ABI and MUST NOT be changed.
//       New types must be appended; gaps are acceptable to preserve compatibility.
//       Values 14 and 15 appear out of declaration order intentionally:
//         BINARY=14 was added after TIMESTAMP_NS=15 in a patch release.
//         Changing either value would break existing serialized Parquet files
//         and any compiled binaries that rely on these constants.
// ============================================================================
typedef enum {
    FDB_TYPE_UNKNOWN       = 0,

    // Boolean
    FDB_TYPE_BOOLEAN       = 1,

    // Integer (signed)
    FDB_TYPE_INT8          = 2,    // TINYINT
    FDB_TYPE_INT16         = 3,    // SMALLINT
    FDB_TYPE_INT32         = 4,    // INTEGER / INT
    FDB_TYPE_INT64         = 5,    // BIGINT

    // Floating point
    FDB_TYPE_FLOAT32       = 6,    // REAL / FLOAT
    FDB_TYPE_FLOAT64       = 7,    // DOUBLE PRECISION

    // Fixed-precision numeric
    FDB_TYPE_DECIMAL       = 8,    // DECIMAL(precision, scale)

    // String
    FDB_TYPE_VARCHAR       = 9,    // VARCHAR / CHAR / TEXT (UTF-8)

    // Date & Time
    FDB_TYPE_DATE          = 10,   // DATE (days since Unix epoch 1970-01-01)
    FDB_TYPE_TIME_MS       = 11,   // TIME (milliseconds since midnight)
    FDB_TYPE_TIMESTAMP_MS  = 12,   // TIMESTAMP (epoch milliseconds, UTC)
    FDB_TYPE_TIMESTAMP_US  = 13,   // TIMESTAMP (epoch microseconds, UTC)
    FDB_TYPE_TIMESTAMP_NS  = 15,   // TIMESTAMP (epoch nanoseconds, UTC) — value=15 (stable ABI; see note above)

    // Binary
    FDB_TYPE_BINARY        = 14,   // BINARY / BLOB / VARBINARY (raw bytes) — value=14 (stable ABI; see note above)

    // Unsigned integers (Parquet and DuckDB native support)
    FDB_TYPE_UINT8         = 16,   // UTINYINT  (0 ~ 255)
    FDB_TYPE_UINT16        = 17,   // USMALLINT (0 ~ 65535)
    FDB_TYPE_UINT32        = 18,   // UINTEGER  (0 ~ 4294967295)
    FDB_TYPE_UINT64        = 19,   // UBIGINT   (0 ~ 18446744073709551615)

    // Custom type extension base (reserved for future use)
    FDB_TYPE_CUSTOM_BASE   = 1000

} FDBColumnType;

// ============================================================================
// Compression Codecs
// ============================================================================
typedef enum {
    FDB_COMPRESS_NONE      = 0,
    FDB_COMPRESS_SNAPPY    = 1,
    FDB_COMPRESS_GZIP      = 2,
    FDB_COMPRESS_LZ4       = 3,
    FDB_COMPRESS_ZSTD      = 4
} FDBCompression;

// ============================================================================
// Encryption Types
// ============================================================================
typedef enum {
    FDB_ENCRYPT_NONE       = 0,
    FDB_ENCRYPT_AES256_GCM = 1,   // AES-256-GCM  (Windows: BCrypt / macOS: CommonCrypto / Linux: OpenSSL)
    FDB_ENCRYPT_CHACHA20   = 2    // ChaCha20-Poly1305 (all platforms; portable RFC 8439 on Linux/macOS)
} FDBEncryptionType;

// ============================================================================
// Result / Error Codes
// ============================================================================
typedef enum {
    FDB_OK                     = 0,

    // Handle errors
    FDB_ERR_INVALID_HANDLE     = 1,
    FDB_ERR_INVALID_ARGUMENT   = 2,

    // Schema errors
    FDB_ERR_INVALID_SCHEMA     = 3,
    FDB_ERR_COLUMN_COUNT       = 4,
    FDB_ERR_TYPE_MISMATCH      = 5,

    // Write errors
    FDB_ERR_WRITE_FAILED       = 6,
    FDB_ERR_WRITER_CLOSED      = 7,

    // Read errors
    FDB_ERR_READ_FAILED        = 8,
    FDB_ERR_READER_CLOSED      = 9,
    FDB_ERR_END_OF_FILE        = 10,

    // File I/O errors
    FDB_ERR_FILE_NOT_FOUND     = 11,
    FDB_ERR_FILE_IO            = 12,
    FDB_ERR_FILE_ALREADY_EXISTS = 13,
    FDB_ERR_PERMISSION_DENIED  = 14,

    // Memory errors
    FDB_ERR_OUT_OF_MEMORY      = 20,

    // Library errors
    FDB_ERR_NOT_INITIALIZED    = 30,

    // Encryption / decryption errors
    FDB_ERR_ENCRYPT_FAILED     = 40,
    FDB_ERR_DECRYPT_FAILED     = 41,

    FDB_ERR_UNKNOWN            = 99

} FDBResult;

#ifdef __cplusplus
}
#endif

#endif // FDBENUMS_H
