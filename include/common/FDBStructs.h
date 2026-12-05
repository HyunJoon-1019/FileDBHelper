/**
 * @file FDBStructs.h
 * @brief C structs for FileDBHelper API
 *
 * All structs use fixed-size arrays to be safe across C ABI boundaries.
 */

#pragma once

#ifndef FDBSTRUCTS_H
#define FDBSTRUCTS_H

#include "FDBDefines.h"
#include "FDBEnums.h"

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// Column Definition  (schema unit)
// ============================================================================
typedef struct {
    FDBChar        name[FDB_MAX_NAME_LEN];    // Column name (UTF-8)
    FDBColumnType  type;                        // Data type
    FDBBool        nullable;                    // Whether NULL is allowed
    FDBInt32       precision;                   // DECIMAL: total digits
    FDBInt32       scale;                       // DECIMAL: fractional digits
} FDBColumnDef;

// ============================================================================
// Write Options
// ============================================================================
typedef struct {
    FDBCompression    compression;                     // Compression codec (default: SNAPPY)
    FDBInt64          rowGroupSize;                    // Rows per row group (0 = use default 65536)
    FDBInt32          dataPageSize;                    // Data page size in bytes (0 = use default)
    FDBBool           writeStatistics;                 // Write Parquet column statistics (default: TRUE)
    FDBBool           enableDictEncoding;              // Enable dictionary encoding (default: TRUE)
    FDBEncryptionType encryptionType;                  // Encryption algorithm (default: NONE)
    FDBChar           encryptionKey[FDB_MAX_KEY_LEN]; // Encryption key (empty = no encryption)
} FDBWriteOptions;

// ============================================================================
// Read Options
// ============================================================================
typedef struct {
    FDBInt64   batchSize;                                              // Rows per internal batch (0 = default)

    // Column selection by index (takes priority over name selection if both set)
    FDBInt32   selectedColumns[FDB_MAX_COLUMNS];                     // Column indices to read (-1 = end sentinel)
    FDBInt32   selectedColumnCount;                                    // 0 = read all columns

    // Column selection by name (used when selectedColumnCount == 0)
    FDBChar    selectedColumnNames[FDB_MAX_COLUMNS][FDB_MAX_NAME_LEN]; // Column names to read
    FDBInt32   selectedColumnNameCount;                                // 0 = read all columns

    FDBChar    encryptionKey[FDB_MAX_KEY_LEN];                       // Decryption key (empty = plain file)
} FDBReadOptions;

// ============================================================================
// Error Info
// ============================================================================
typedef struct {
    FDBResult  errorCode;
    FDBChar    errorMessage[FDB_MAX_ERROR_LEN];
} FDBErrorInfo;

// ============================================================================
// Cell Value  (single column value in a row)
//
// Usage:
//   - Set `type` to match the column's FDBColumnType.
//   - Set `isNull = FDB_TRUE` for NULL values (all other fields ignored).
//   - Fill the matching union field for the type.
//   - For VARCHAR/BINARY: `data` pointer must remain valid until WriteRow returns.
//   - `scale`: number of fractional decimal digits for FLOAT32/FLOAT64/DECIMAL.
//              e.g. "3543.3800" → scale=4, so Format("%.*f", scale, float64Value) → "3543.3800"
//              Caller sets this when writing; reader populates from schema metadata.
// ============================================================================
typedef struct {
    FDBColumnType  type;
    FDBBool        isNull;
    FDBInt32       scale;          // Fractional digit count (FLOAT32/FLOAT64/DECIMAL)
    union {
        FDBBool    boolValue;

        FDBInt8    int8Value;
        FDBInt16   int16Value;
        FDBInt32   int32Value;
        FDBInt64   int64Value;

        FDBUInt8   uint8Value;
        FDBUInt16  uint16Value;
        FDBUInt32  uint32Value;
        FDBUInt64  uint64Value;

        FDBFloat32 float32Value;
        FDBFloat64 float64Value;

        // DECIMAL: scaled integer (actual value = decimalRawValue / 10^scale)
        FDBInt64   decimalRawValue;

        // VARCHAR / CHAR / TEXT
        struct {
            const FDBChar* data;   // UTF-8 string pointer (caller owns)
            FDBInt32       length; // byte count (-1 = use strlen)
        } stringValue;

        // BINARY / BLOB
        struct {
            const FDBUInt8* data;  // raw bytes pointer (caller owns)
            FDBInt32        length;// byte count
        } binaryValue;

        FDBInt32   dateValue;      // DATE: days since 1970-01-01
        FDBInt32   timeMs;         // TIME: milliseconds since midnight
        FDBInt64   timestampMs;    // TIMESTAMP_MS: epoch milliseconds (UTC)
        FDBInt64   timestampUs;    // TIMESTAMP_US: epoch microseconds (UTC)
        FDBInt64   timestampNs;    // TIMESTAMP_NS: epoch nanoseconds  (UTC)
    } value;
} FDBCellValue;

// ============================================================================
// File Metadata  (returned after opening a reader)
// ============================================================================
typedef struct {
    FDBInt64   rowCount;           // Total row count
    FDBInt32   columnCount;        // Number of columns
    FDBInt32   rowGroupCount;      // Number of row groups
    FDBInt64   fileSizeBytes;      // File size in bytes
    FDBChar    createdBy[FDB_MAX_NAME_LEN]; // Software that created the file
} FDBFileMetadata;

// ============================================================================
// File Entry  (used in FDB_ListFiles results)
// ============================================================================
typedef struct {
    FDBChar    filePath[FDB_MAX_PATH_LEN];
    FDBInt64   fileSizeBytes;
    FDBInt64   lastModifiedMs;     // Epoch milliseconds
} FDBFileEntry;

#ifdef __cplusplus
}
#endif

#endif // FDBSTRUCTS_H
