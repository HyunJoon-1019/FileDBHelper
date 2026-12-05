# FileDBHelper — API 가이드

> 버전: v2.4 | DuckDB v1.2.1 | 최종 수정: 2026-05-12

FileDBHelper은 DuckDB를 백엔드로 사용하는 고성능 Parquet 라이브러리입니다.  
완전한 **C ABI** 를 제공하여 C, C++, C#(P/Invoke), Python(ctypes) 등 모든 언어에서 사용할 수 있습니다.

---

## 목차

1. [라이브러리 초기화](#1-라이브러리-초기화)
2. [로깅](#2-로깅)
3. [쓰기 (Writer)](#3-쓰기-writer)
4. [읽기 (Reader) — 스트리밍](#4-읽기-reader--스트리밍)
5. [컬럼 선택 (Projection)](#5-컬럼-선택-projection)
6. [암호화](#6-암호화)
7. [지원 타입](#7-지원-타입)
8. [에러 처리](#8-에러-처리)
9. [파일 유틸리티](#9-파일-유틸리티)
10. [전체 API 목록](#10-전체-api-목록-19개)
11. [FileDBHelper vs Apache Arrow](#11-filedbhelper-vs-apache-arrow)

---

## 1. 라이브러리 초기화

```c
// Windows DLL: DllMain에서 자동 호출되므로 일반적으로 불필요
FDB_InitializeLibrary();
FDB_IsLibraryInitialized();  // FDB_TRUE / FDB_FALSE
FDB_GetLibraryVersion();     // "1.0.0"
FDB_CleanupLibrary();        // 프로세스 종료 시 호출
```

---

## 2. 로깅

### 로그 콜백 (v2.4+)

모든 빌드(Debug/Release)와 모든 플랫폼에서 내부 진단 메시지를 수신할 수 있습니다.

```c
// 로그 레벨
typedef enum {
    FDB_LOG_DEBUG   = 0,
    FDB_LOG_INFO    = 1,
    FDB_LOG_WARNING = 2,
    FDB_LOG_ERROR   = 3
} FDBLogLevel;

// 콜백 시그니처
typedef void (FDB_CALL *FDBLogCallback)(
    FDBLogLevel level,
    const char*  message,
    void*        userData
);
```

### 사용법

```c
void MyLogHandler(FDBLogLevel level, const char* msg, void* ctx)
{
    const char* lvl[] = {"DEBUG", "INFO", "WARN", "ERROR"};
    fprintf(stderr, "[FileDBHelper][%s] %s\n", lvl[level], msg);
}

// 콜백 등록
FDB_SetLogCallback(MyLogHandler, NULL);

// ... 이후 API 호출 시 내부 진단 메시지가 MyLogHandler로 전달됨 ...

// 콜백 해제
FDB_SetLogCallback(NULL, NULL);
```

> **동작 방식**:
> - Debug + Windows: OutputDebugString + 콜백 동시 발동
> - Release 또는 non-Windows: 콜백만 발동
> - 콜백 미등록 시: 아무 출력 없음 (기존과 동일)

---

## 3. 쓰기 (Writer)

### 기본 사용법

```c
// 1. 스키마 정의
FDBColumnDef cols[3];
memset(cols, 0, sizeof(cols));

strcpy(cols[0].name, "id");    cols[0].type = FDB_TYPE_INT64;   cols[0].nullable = FDB_FALSE;
strcpy(cols[1].name, "name");  cols[1].type = FDB_TYPE_VARCHAR;  cols[1].nullable = FDB_TRUE;
strcpy(cols[2].name, "score"); cols[2].type = FDB_TYPE_FLOAT64;  cols[2].nullable = FDB_TRUE;

// 2. Writer 생성 (기본 옵션: SNAPPY 압축, 암호화 없음)
FDBErrorInfo err = {0};
FDBWriterHandle writer = FDB_CreateWriter("output.parquet", cols, 3, NULL, &err);
if (!writer) { printf("Error: %s\n", err.errorMessage); }

// 3. 행 쓰기
FDBCellValue cells[3];
memset(cells, 0, sizeof(cells));

cells[0].type = FDB_TYPE_INT64;   cells[0].value.int64Value = 1;
cells[1].type = FDB_TYPE_VARCHAR;  cells[1].value.stringValue.data   = "Alice";
                                    cells[1].value.stringValue.length  = -1; // null-terminated
cells[2].type = FDB_TYPE_FLOAT64;  cells[2].value.float64Value = 98.5;

FDB_WriteRow(writer, cells, 3, &err);

// 4. 닫기 (flush -> COPY TO -> 암호화)
if (!FDB_CloseWriter(writer, &err))
    printf("Close error: %s\n", err.errorMessage);
```

### 배치 쓰기

```c
// cells[row * columnCount + col] 레이아웃
FDBCellValue batch[100 * 3];  // 100행 x 3열
// batch 채우기 ...
FDB_WriteBatch(writer, batch, 100, 3, &err);
```

> **내부 동작**: 10,000행마다 DuckDB appender를 자동 flush하여 메모리 사용량을 제어합니다.

### 쓰기 옵션

```c
FDBWriteOptions opts = {0};
opts.compression        = FDB_COMPRESS_ZSTD;   // NONE, SNAPPY, GZIP, LZ4, ZSTD
opts.rowGroupSize       = 65536;                 // 행 그룹 크기 (0 = 기본값)
opts.writeStatistics    = FDB_TRUE;             // Parquet 통계 정보 기록
opts.enableDictEncoding = FDB_TRUE;             // 사전 인코딩

FDBWriterHandle writer = FDB_CreateWriter("out.parquet", cols, n, &opts, &err);
```

### NULL 값 쓰기

```c
FDBCellValue cell = {0};
cell.type   = FDB_TYPE_INT32;
cell.isNull = FDB_TRUE;   // 이 셀은 SQL NULL로 기록됨
```

---

## 4. 읽기 (Reader) -- 스트리밍

**v2.0부터 Reader는 DuckDB 스트리밍 API를 사용합니다.**  
`duckdb_pending_prepared_streaming` + `duckdb_stream_fetch_chunk` 방식으로  
DuckDB가 **청크 하나씩만** 메모리에 보유하므로 대용량 파일에서도 안전합니다.

### 기본 사용법

```c
// 1. Reader 열기 (스트리밍 시작)
FDBErrorInfo err = {0};
FDBReaderHandle reader = FDB_OpenReader("output.parquet", NULL, &err);
if (!reader) { printf("Error: %s\n", err.errorMessage); }

// 2. 스키마 조회
FDBColumnDef cols[FDB_MAX_COLUMNS];
int colCount = 0;
FDB_GetSchema(reader, cols, FDB_MAX_COLUMNS, &colCount, &err);

// 3. 메타데이터 조회 (행 수, 행 그룹 수 등)
FDBFileMetadata meta = {0};
FDB_GetFileMetadata(reader, &meta, &err);
printf("rows=%lld, rowGroups=%d\n", meta.rowCount, meta.rowGroupCount);

// 4. 스트리밍 행 단위 읽기
FDBCellValue cells[FDB_MAX_COLUMNS];
int outCount = 0;
while (FDB_ReadNextRow(reader, cells, colCount, &outCount, &err) == FDB_TRUE) {
    if (!cells[0].isNull) {
        printf("id=%lld\n", cells[0].value.int64Value);
    }
}
// EOF: FDB_FALSE + err.errorCode == FDB_OK
// 오류: FDB_FALSE + err.errorCode != FDB_OK

// 5. 닫기
FDB_CloseReader(reader);
```

### 배치 읽기

```c
FDBCellValue batch[100 * FDB_MAX_COLUMNS]; // 100행
int rowsRead = 0;
while (FDB_TRUE) {
    if (!FDB_ReadBatch(reader, batch, 100, &rowsRead, &err)) break;
    if (rowsRead == 0) break;  // EOF
    // batch[row * colCount + col] 로 접근
}
```

> **메타데이터 주의**: 스트리밍 모드에서 `FDB_TotalRows()`는 `-1`을 반환할 수 있습니다.  
> 진행률 표시가 필요하면 `FDB_GetFileMetadata()` 를 **읽기 전** 호출하세요.

---

## 5. 컬럼 선택 (Projection)

두 가지 방식을 지원합니다. **인덱스 방식이 이름 방식보다 우선합니다.**

### 방식 A -- 인덱스 기반

```c
FDBReadOptions opts = {0};
opts.selectedColumns[0] = 0;  // 첫 번째 컬럼
opts.selectedColumns[1] = 2;  // 세 번째 컬럼
opts.selectedColumns[2] = -1; // 종료 sentinel
opts.selectedColumnCount = 2;

FDBReaderHandle reader = FDB_OpenReader("file.parquet", &opts, &err);
```

### 방식 B -- 이름 기반 (신규)

```c
FDBReadOptions opts = {0};
const char* names[] = { "user_id", "email", "created_at" };
FDB_SelectColumnsByName(&opts, names, 3);

FDBReaderHandle reader = FDB_OpenReader("file.parquet", &opts, &err);
// Reader는 user_id, email, created_at 컬럼만 스트리밍함
```

> `FDB_SelectColumnsByName()` 함수는 `opts.selectedColumnCount = 0` 으로 초기화하므로  
> 이름 방식과 인덱스 방식을 혼용할 필요가 없습니다.

---

## 6. 암호화

**지원 알고리즘:**
- `FDB_ENCRYPT_AES256_GCM` -- AES-256-GCM (Windows: BCrypt / macOS: CommonCrypto / Linux: OpenSSL)
- `FDB_ENCRYPT_CHACHA20` -- ChaCha20-Poly1305 (모든 플랫폼 지원)

**키 파생:** PBKDF2-HMAC-SHA256 (100,000 iterations) -> 32-byte 키

### 암호화 쓰기

```c
FDBWriteOptions wOpts = {0};
wOpts.encryptionType = FDB_ENCRYPT_AES256_GCM;  // 또는 FDB_ENCRYPT_CHACHA20
strncpy(wOpts.encryptionKey, "my-secret-passphrase", FDB_MAX_KEY_LEN - 1);

FDBWriterHandle w = FDB_CreateWriter("secure.parquet", cols, n, &wOpts, &err);
// ... 쓰기 ...
FDB_CloseWriter(w, &err);  // 이 시점에 암호화 수행
```

### 복호화 읽기

```c
FDBReadOptions rOpts = {0};
strncpy(rOpts.encryptionKey, "my-secret-passphrase", FDB_MAX_KEY_LEN - 1);

FDBReaderHandle r = FDB_OpenReader("secure.parquet", &rOpts, &err);
// 키가 틀리면 err.errorCode == FDB_ERR_DECRYPT_FAILED
```

### 암호화 파일 포맷

```
오프셋  크기  내용
──────────────────────────────────────────
0       4     Magic: 'W', 'V', 'P', 'Q'
4       1     Version: 0x01
5       1     EncType: 1=AES256GCM / 2=ChaCha20Poly1305
6       16    Salt (랜덤, PBKDF2 key derivation 입력)
22      12    Nonce (랜덤, AEAD IV)
34      N     암호화된 Parquet 데이터
34+N    16    AEAD 인증 태그 (GCM Tag / Poly1305 Tag)
```

---

## 7. 지원 타입

| FDB 타입 | DuckDB SQL 타입 | 값 접근 필드 | 비고 |
|---|---|---|---|
| `FDB_TYPE_BOOLEAN` | BOOLEAN | `value.boolValue` | |
| `FDB_TYPE_INT8` | TINYINT | `value.int8Value` | |
| `FDB_TYPE_INT16` | SMALLINT | `value.int16Value` | |
| `FDB_TYPE_INT32` | INTEGER | `value.int32Value` | |
| `FDB_TYPE_INT64` | BIGINT | `value.int64Value` | |
| `FDB_TYPE_UINT8` | UTINYINT | `value.uint8Value` | v2.1+ |
| `FDB_TYPE_UINT16` | USMALLINT | `value.uint16Value` | v2.1+ |
| `FDB_TYPE_UINT32` | UINTEGER | `value.uint32Value` | v2.1+ |
| `FDB_TYPE_UINT64` | UBIGINT | `value.uint64Value` | v2.1+ |
| `FDB_TYPE_FLOAT32` | FLOAT | `value.float32Value` | |
| `FDB_TYPE_FLOAT64` | DOUBLE | `value.float64Value` | |
| `FDB_TYPE_DECIMAL` | DECIMAL(p,s) | `value.decimalRawValue` | scaled int64; **오버플로우 시 에러 반환** |
| `FDB_TYPE_VARCHAR` | VARCHAR | `value.stringValue.{data, length}` | UTF-8 |
| `FDB_TYPE_DATE` | DATE | `value.dateValue` | days since 1970-01-01 |
| `FDB_TYPE_TIME_MS` | TIME | `value.timeMs` | ms since midnight |
| `FDB_TYPE_TIMESTAMP_MS` | TIMESTAMP_MS | `value.timestampMs` | epoch milliseconds |
| `FDB_TYPE_TIMESTAMP_US` | TIMESTAMP | `value.timestampUs` | epoch microseconds |
| `FDB_TYPE_TIMESTAMP_NS` | TIMESTAMP_NS | `value.timestampNs` | epoch nanoseconds |
| `FDB_TYPE_BINARY` | BLOB | `value.binaryValue.{data, length}` | raw bytes |

### DECIMAL 주의사항

```c
// DECIMAL(p, s) 값 = decimalRawValue / pow(10, s)
// 예: DECIMAL(10, 2), decimalRawValue = 12345 -> 실제 값 = 123.45
FDBCellValue cell = {0};
cell.type = FDB_TYPE_DECIMAL;
cell.value.decimalRawValue = 12345;  // 123.45 (scale=2)

// 읽기 시 DECIMAL(38, x) 등 precision이 높아 int64 범위 초과 시:
//   -> FDB_FALSE 반환 + err.errorMessage에 오류 설명
//   -> silent clamp 없음
```

### TIMESTAMP_NS 예시

```c
// 쓰기
cells[0].type = FDB_TYPE_TIMESTAMP_NS;
cells[0].value.timestampNs = 1713677266000000000LL;  // 2024-04-21 nanoseconds

// 읽기
int64_t ns = cells[0].value.timestampNs;
```

---

## 8. 에러 처리

모든 API 함수는 `FDBErrorInfo*` 를 통해 에러를 반환합니다.

```c
FDBErrorInfo err = {0};
FDBReaderHandle reader = FDB_OpenReader("file.parquet", NULL, &err);
if (!reader) {
    printf("Error [%d]: %s\n", err.errorCode, err.errorMessage);
}
```

### 에러 코드

| 코드 | 의미 |
|---|---|
| `FDB_OK` | 성공 |
| `FDB_ERR_INVALID_HANDLE` | null 또는 유효하지 않은 핸들 |
| `FDB_ERR_INVALID_ARGUMENT` | 잘못된 인수 |
| `FDB_ERR_INVALID_SCHEMA` | 스키마 오류 |
| `FDB_ERR_COLUMN_COUNT` | 컬럼 수 불일치 |
| `FDB_ERR_TYPE_MISMATCH` | 타입 불일치 |
| `FDB_ERR_WRITE_FAILED` | 쓰기 실패 |
| `FDB_ERR_WRITER_CLOSED` | Writer가 닫힌 상태 |
| `FDB_ERR_READ_FAILED` | 읽기 실패 |
| `FDB_ERR_READER_CLOSED` | Reader가 닫힌 상태 |
| `FDB_ERR_END_OF_FILE` | EOF (정상 종료) |
| `FDB_ERR_FILE_NOT_FOUND` | 파일 없음 |
| `FDB_ERR_FILE_IO` | 파일 I/O 오류 |
| `FDB_ERR_FILE_ALREADY_EXISTS` | 파일 이미 존재 |
| `FDB_ERR_PERMISSION_DENIED` | 권한 없음 |
| `FDB_ERR_OUT_OF_MEMORY` | 메모리 부족 |
| `FDB_ERR_NOT_INITIALIZED` | 라이브러리 미초기화 |
| `FDB_ERR_ENCRYPT_FAILED` | 암호화 실패 |
| `FDB_ERR_DECRYPT_FAILED` | 복호화 실패 (키 오류 포함) |
| `FDB_ERR_UNKNOWN` | 알 수 없는 오류 |

### 예외 안전성 (v2.4+)

API 계층의 모든 함수는 `noexcept` 보장합니다:
- `catch(const std::exception& e)` -- 구체적 에러 메시지 전달
- `catch(...)` -- 알 수 없는 예외도 안전하게 처리

핸들 수명 관리에 `std::unique_ptr`를 사용하여, 예외 발생 시에도 메모리 누수가 없습니다.

---

## 9. 파일 유틸리티

```c
// 파일 존재 확인
FDBBool exists = FDB_FileExists("path.parquet");  // FDB_TRUE / FDB_FALSE

// 파일 삭제
FDBErrorInfo err = {0};
FDB_DeleteFile("path.parquet", &err);

// 디렉토리 내 Parquet 파일 목록
FDBFileEntry entries[64];
int count = 0;
FDB_ListFiles("./data", FDB_FALSE, entries, 64, &count, &err);
for (int i = 0; i < count; i++) {
    printf("%s -- %lld bytes\n", entries[i].filePath, entries[i].fileSizeBytes);
}
```

---

## 10. 전체 API 목록 (19개)

| 함수 | 설명 | 추가 버전 |
|---|---|---|
| `FDB_InitializeLibrary` | 라이브러리 초기화 | v1.0 |
| `FDB_CleanupLibrary` | 라이브러리 정리 | v1.0 |
| `FDB_IsLibraryInitialized` | 초기화 여부 확인 | v1.0 |
| `FDB_GetLibraryVersion` | 버전 문자열 반환 | v1.0 |
| `FDB_SetLogCallback` | 로그 콜백 등록/해제 | **v2.4** |
| `FDB_CreateWriter` | Parquet Writer 생성 | v1.0 |
| `FDB_WriteRow` | 단일 행 쓰기 | v1.0 |
| `FDB_WriteBatch` | 다중 행 일괄 쓰기 | v1.0 |
| `FDB_CloseWriter` | Writer 닫기 및 파일 확정 | v1.0 |
| `FDB_OpenReader` | Parquet Reader 열기 (스트리밍) | v1.0 |
| `FDB_GetSchema` | 스키마(컬럼 정의) 조회 | v1.0 |
| `FDB_GetFileMetadata` | 파일 메타데이터 조회 | v1.0 |
| `FDB_ReadNextRow` | 다음 행 읽기 | v1.0 |
| `FDB_ReadBatch` | 여러 행 일괄 읽기 | v2.2 |
| `FDB_CloseReader` | Reader 닫기 | v1.0 |
| `FDB_SelectColumnsByName` | 이름 기반 컬럼 선택 설정 | v2.0 |
| `FDB_FileExists` | 파일 존재 확인 | v1.0 |
| `FDB_DeleteFile` | 파일 삭제 | v1.0 |
| `FDB_ListFiles` | 파일 목록 조회 | v1.0 |

---

## 11. FileDBHelper vs FileDBHelper

| 항목 | FileDBHelper (Arrow) | FileDBHelper (DuckDB) |
|---|---|---|
| 백엔드 | Apache Arrow + Parquet | DuckDB |
| 의존 DLL | arrow.dll, parquet.dll 등 | **duckdb.dll 단일 파일** |
| Reader 방식 | 전체 로드 | **스트리밍 청크 (메모리 효율)** |
| TIMESTAMP_NS | 미지원 | v2.0 지원 |
| Unsigned Int | 미지원 | v2.1 지원 (UINT8/16/32/64) |
| 컬럼 이름 선택 | 미지원 | v2.0 `FDB_SelectColumnsByName` |
| Linux 암호화 | 미지원 | OpenSSL EVP |
| DECIMAL 오버플로우 | silent clamp | 에러 반환 |
| 임시 파일 안전성 | 경합 가능 | PID+TID+counter |
| 로깅 콜백 | 없음 | **v2.4** `FDB_SetLogCallback` |
| 예외 안전성 | raw new/delete | **v2.4** unique_ptr 보장 |
| SQL 쿼리 지원 | 없음 | 네이티브 (DuckDB 직접) |
