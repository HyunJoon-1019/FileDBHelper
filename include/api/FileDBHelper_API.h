/**
 * @file FileDBHelper_API.h
 * @brief FileDBHelper Public C API
 *
 * C ABI compatible interface. Callable from C, C++, P/Invoke (.NET), ctypes (Python), etc.
 *
 * Lifecycle:
 *   1. Call FDB_InitializeLibrary() once per process.
 *   2. Create writer/reader handles as needed.
 *   3. Always close handles with the matching Close function.
 *   4. Call FDB_CleanupLibrary() before process exit.
 *
 * Thread safety:
 *   - Library init/cleanup: NOT thread-safe (call from main thread only).
 *   - Writer handles: NOT thread-safe (use one handle per thread).
 *   - Reader handles: NOT thread-safe (use one handle per thread).
 *   - File utility functions: Thread-safe.
 */

#pragma once

#ifndef FILEDBHELPER_API_H
#define FILEDBHELPER_API_H

#include "../common/FDBDefines.h"
#include "../common/FDBEnums.h"
#include "../common/FDBStructs.h"

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// Library Lifecycle
// ============================================================================

/**
 * @brief Initialize the FileDBHelper library. Call once per process before any other function.
 * @return FDB_TRUE on success, FDB_FALSE on failure.
 */
FDB_EXPORT FDBBool FDB_CALL FDB_InitializeLibrary() FDB_NOTHROW;

/**
 * @brief Clean up the FileDBHelper library. Call once per process before exit.
 */
FDB_EXPORT void FDB_CALL FDB_CleanupLibrary() FDB_NOTHROW;

/**
 * @brief Returns FDB_TRUE if the library has been successfully initialized.
 */
FDB_EXPORT FDBBool FDB_CALL FDB_IsLibraryInitialized() FDB_NOTHROW;

/**
 * @brief Returns the library version string (e.g. "1.0.0").
 */
FDB_EXPORT const FDBChar* FDB_CALL FDB_GetLibraryVersion() FDB_NOTHROW;

/**
 * @brief Log severity levels for the log callback.
 */
typedef enum {
    FDB_LOG_DEBUG   = 0,
    FDB_LOG_INFO    = 1,
    FDB_LOG_WARNING = 2,
    FDB_LOG_ERROR   = 3
} FDBLogLevel;

/**
 * @brief Log callback function signature.
 *
 * @param level     Severity level.
 * @param message   Null-terminated UTF-8 log message.
 * @param userData  User-supplied context pointer (passed from FDB_SetLogCallback).
 */
typedef void (FDB_CALL *FDBLogCallback)(FDBLogLevel level, const char* message, void* userData);

/**
 * @brief Set a callback to receive internal log messages.
 *
 * Pass NULL to disable logging. The callback is invoked synchronously from the
 * calling thread. The message pointer is only valid for the duration of the call.
 *
 * @param callback  Log callback function, or NULL to disable.
 * @param userData  Opaque pointer forwarded to the callback.
 */
FDB_EXPORT void FDB_CALL FDB_SetLogCallback(
    FDBLogCallback callback,
    void*           userData
) FDB_NOTHROW;

// ============================================================================
// Parquet Writer
// ============================================================================

/**
 * @brief Create a Parquet writer and open the output file.
 *
 * Creates (or overwrites) the file at `filePath`.
 * The returned handle must be released with FDB_CloseWriter().
 *
 * @param filePath      Output file path (UTF-8). Absolute or relative.
 * @param columns       Array of column definitions that form the schema.
 * @param columnCount   Number of columns (1 ~ FDB_MAX_COLUMNS).
 * @param options       Write options. Pass NULL to use defaults.
 * @param errorInfo     [out] Error details on failure. Pass NULL to ignore.
 * @return              Valid handle on success, FDB_NULL_HANDLE on failure.
 */
FDB_EXPORT FDBWriterHandle FDB_CALL FDB_CreateWriter(
    const FDBChar*         filePath,
    const FDBColumnDef*    columns,
    FDBInt32               columnCount,
    const FDBWriteOptions* options,
    FDBErrorInfo*          errorInfo
) FDB_NOTHROW;

/**
 * @brief Write a single row.
 *
 * `cellCount` must equal the column count used in FDB_CreateWriter().
 * Cells are specified in column order.
 *
 * @param writer        Writer handle.
 * @param cells         Array of cell values (one per column).
 * @param cellCount     Number of cells (must match schema column count).
 * @param errorInfo     [out] Error details on failure. Pass NULL to ignore.
 * @return              FDB_TRUE on success.
 */
FDB_EXPORT FDBBool FDB_CALL FDB_WriteRow(
    FDBWriterHandle        writer,
    const FDBCellValue*    cells,
    FDBInt32               cellCount,
    FDBErrorInfo*          errorInfo
) FDB_NOTHROW;

/**
 * @brief Write multiple rows in one call (convenience batch write).
 *
 * `cells` is a row-major 2D array: cells[rowIndex * columnCount + columnIndex].
 * Internally calls FDB_WriteRow() in a loop — provides the same throughput
 * as individual WriteRow calls, but with a simpler call interface for batches.
 * Auto-flush still occurs per the internal 10,000-row threshold.
 *
 * @param writer        Writer handle.
 * @param cells         Row-major array of cell values.
 * @param rowCount      Number of rows to write.
 * @param columnCount   Number of columns per row (must match schema).
 * @param errorInfo     [out] Error details on failure. Pass NULL to ignore.
 * @return              FDB_TRUE on success.
 */
FDB_EXPORT FDBBool FDB_CALL FDB_WriteBatch(
    FDBWriterHandle        writer,
    const FDBCellValue*    cells,
    FDBInt32               rowCount,
    FDBInt32               columnCount,
    FDBErrorInfo*          errorInfo
) FDB_NOTHROW;

/**
 * @brief Close the writer, flush all buffered data, and write the Parquet footer.
 *
 * The handle is always released (even on error). Do not use it after this call.
 *
 * @param writer        Writer handle.
 * @param errorInfo     [out] Error details on failure. Pass NULL to ignore.
 * @return              FDB_TRUE on success.
 */
FDB_EXPORT FDBBool FDB_CALL FDB_CloseWriter(
    FDBWriterHandle    writer,
    FDBErrorInfo*      errorInfo
) FDB_NOTHROW;

// ============================================================================
// Parquet Reader
// ============================================================================

/**
 * @brief Open a Parquet file for reading.
 *
 * The returned handle must be released with FDB_CloseReader().
 *
 * @param filePath      Input file path (UTF-8).
 * @param options       Read options. Pass NULL to read all columns.
 * @param errorInfo     [out] Error details on failure. Pass NULL to ignore.
 * @return              Valid handle on success, FDB_NULL_HANDLE on failure.
 */
FDB_EXPORT FDBReaderHandle FDB_CALL FDB_OpenReader(
    const FDBChar*         filePath,
    const FDBReadOptions*  options,
    FDBErrorInfo*          errorInfo
) FDB_NOTHROW;

/**
 * @brief Retrieve the schema (column definitions) of the opened file.
 *
 * @param reader            Reader handle.
 * @param columns           [out] Caller-allocated array to receive column definitions.
 * @param maxColumns        Capacity of the `columns` array.
 * @param outColumnCount    [out] Actual number of columns in the file.
 * @param errorInfo         [out] Error details on failure. Pass NULL to ignore.
 * @return                  FDB_TRUE on success.
 */
FDB_EXPORT FDBBool FDB_CALL FDB_GetSchema(
    FDBReaderHandle    reader,
    FDBColumnDef*      columns,
    FDBInt32           maxColumns,
    FDBInt32*          outColumnCount,
    FDBErrorInfo*      errorInfo
) FDB_NOTHROW;

/**
 * @brief Retrieve file-level metadata (row count, row group count, file size, etc.).
 *
 * @param reader        Reader handle.
 * @param metadata      [out] Metadata structure to fill.
 * @param errorInfo     [out] Error details on failure. Pass NULL to ignore.
 * @return              FDB_TRUE on success.
 */
FDB_EXPORT FDBBool FDB_CALL FDB_GetFileMetadata(
    FDBReaderHandle    reader,
    FDBFileMetadata*   metadata,
    FDBErrorInfo*      errorInfo
) FDB_NOTHROW;

/**
 * @brief Read the next row (cursor-based sequential read).
 *
 * Advances the internal cursor by one row and fills `cells`.
 * Returns FDB_FALSE with errorCode == FDB_OK when all rows have been read (EOF).
 * Returns FDB_FALSE with errorCode != FDB_OK on a read error.
 *
 * @param reader        Reader handle.
 * @param cells         [out] Caller-allocated array (must hold at least `columnCount` entries).
 * @param maxCells      Capacity of the `cells` array.
 * @param outCellCount  [out] Actual number of cells filled.
 * @param errorInfo     [out] Error details on failure. Pass NULL to ignore.
 * @return              FDB_TRUE: row read. FDB_FALSE: EOF or error.
 */
FDB_EXPORT FDBBool FDB_CALL FDB_ReadNextRow(
    FDBReaderHandle    reader,
    FDBCellValue*      cells,
    FDBInt32           maxCells,
    FDBInt32*          outCellCount,
    FDBErrorInfo*      errorInfo
) FDB_NOTHROW;

/**
 * @brief Read up to `maxRows` rows in one call (batch read).
 *
 * `cells` is a row-major 2D array: cells[rowIndex * columnCount + columnIndex].
 * When `outRowCount` is 0 and return is FDB_TRUE, EOF has been reached.
 *
 * @param reader        Reader handle.
 * @param cells         [out] Caller-allocated row-major array (maxRows * columnCount).
 * @param maxRows       Maximum number of rows to read.
 * @param outRowCount   [out] Actual number of rows read (0 = EOF).
 * @param errorInfo     [out] Error details on failure. Pass NULL to ignore.
 * @return              FDB_TRUE on success (including EOF), FDB_FALSE on error.
 */
FDB_EXPORT FDBBool FDB_CALL FDB_ReadBatch(
    FDBReaderHandle    reader,
    FDBCellValue*      cells,
    FDBInt32           maxRows,
    FDBInt32*          outRowCount,
    FDBErrorInfo*      errorInfo
) FDB_NOTHROW;

/**
 * @brief Close the reader and release all associated resources.
 *
 * @param reader    Reader handle. Ignored if FDB_NULL_HANDLE.
 */
FDB_EXPORT void FDB_CALL FDB_CloseReader(
    FDBReaderHandle reader
) FDB_NOTHROW;

// ============================================================================
// Read Options Helpers
// ============================================================================

/**
 * @brief Configure FDBReadOptions to select columns by name.
 *
 * Convenience helper that fills the selectedColumnNames / selectedColumnNameCount
 * fields of FDBReadOptions. Takes priority when selectedColumnCount == 0.
 *
 * @param options       Options struct to modify.
 * @param columnNames   Array of UTF-8 column name strings.
 * @param count         Number of column names (must be <= FDB_MAX_COLUMNS).
 * @return              FDB_TRUE on success, FDB_FALSE if count is out of range.
 */
FDB_EXPORT FDBBool FDB_CALL FDB_SelectColumnsByName(
    FDBReadOptions*    options,
    const FDBChar**    columnNames,
    FDBInt32           count
) FDB_NOTHROW;

// ============================================================================
// File Management Utilities
// ============================================================================

/**
 * @brief Check whether a Parquet file exists at the given path.
 *
 * @param filePath  File path (UTF-8).
 * @return          FDB_TRUE if the file exists and is a regular file.
 */
FDB_EXPORT FDBBool FDB_CALL FDB_FileExists(
    const FDBChar* filePath
) FDB_NOTHROW;

/**
 * @brief Delete a file.
 *
 * @param filePath  File path (UTF-8).
 * @param errorInfo [out] Error details on failure. Pass NULL to ignore.
 * @return          FDB_TRUE on success.
 */
FDB_EXPORT FDBBool FDB_CALL FDB_DeleteFile(
    const FDBChar* filePath,
    FDBErrorInfo*  errorInfo
) FDB_NOTHROW;

/**
 * @brief List .parquet files in a directory.
 *
 * @param dirPath       Directory path (UTF-8).
 * @param recursive     FDB_TRUE to include subdirectories.
 * @param entries       [out] Caller-allocated array for results.
 * @param maxEntries    Capacity of the `entries` array.
 * @param outCount      [out] Actual number of entries returned.
 * @param errorInfo     [out] Error details on failure. Pass NULL to ignore.
 * @return              FDB_TRUE on success.
 */
FDB_EXPORT FDBBool FDB_CALL FDB_ListFiles(
    const FDBChar* dirPath,
    FDBBool        recursive,
    FDBFileEntry*  entries,
    FDBInt32       maxEntries,
    FDBInt32*      outCount,
    FDBErrorInfo*  errorInfo
) FDB_NOTHROW;

#ifdef __cplusplus
}
#endif

#endif // FILEDBHELPER_API_H
