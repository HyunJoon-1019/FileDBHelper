# FileDBHelper -- 타입 참조

> 버전: v2.4 | 최종 수정: 2026-05-12

DuckDB 타입 <-> FDB 타입 <-> FDBCellValue 필드 전체 매핑표입니다.

---

## 기본 타입 매핑

| FDB 타입 | 값(enum) | DuckDB SQL | DuckDB C 타입 | `FDBCellValue` 필드 | 단위 / 범위 |
|---|---|---|---|---|---|
| `FDB_TYPE_BOOLEAN` | 1 | BOOLEAN | `bool` | `value.boolValue` | FDB_TRUE / FDB_FALSE |
| `FDB_TYPE_INT8` | 2 | TINYINT | `int8_t` | `value.int8Value` | -128 ~ 127 |
| `FDB_TYPE_INT16` | 3 | SMALLINT | `int16_t` | `value.int16Value` | |
| `FDB_TYPE_INT32` | 4 | INTEGER | `int32_t` | `value.int32Value` | |
| `FDB_TYPE_INT64` | 5 | BIGINT | `int64_t` | `value.int64Value` | |
| `FDB_TYPE_FLOAT32` | 6 | FLOAT | `float` | `value.float32Value` | IEEE 754 |
| `FDB_TYPE_FLOAT64` | 7 | DOUBLE | `double` | `value.float64Value` | IEEE 754 |
| `FDB_TYPE_DECIMAL` | 8 | DECIMAL(p,s) | `duckdb_decimal` | `value.decimalRawValue` | scaled int64 |
| `FDB_TYPE_VARCHAR` | 9 | VARCHAR | `duckdb_string_t` | `value.stringValue` | UTF-8 |
| `FDB_TYPE_DATE` | 10 | DATE | `int32_t` | `value.dateValue` | days since 1970-01-01 |
| `FDB_TYPE_TIME_MS` | 11 | TIME | `int64_t (us)` | `value.timeMs` | ms since midnight |
| `FDB_TYPE_TIMESTAMP_MS` | 12 | TIMESTAMP_MS | `int64_t` | `value.timestampMs` | epoch ms |
| `FDB_TYPE_TIMESTAMP_US` | 13 | TIMESTAMP | `int64_t` | `value.timestampUs` | epoch us |
| `FDB_TYPE_BINARY` | 14 | BLOB | `duckdb_string_t` | `value.binaryValue` | raw bytes |
| `FDB_TYPE_TIMESTAMP_NS` | 15 | TIMESTAMP_NS | `int64_t` | `value.timestampNs` | epoch ns |
| `FDB_TYPE_UINT8` | 16 | UTINYINT | `uint8_t` | `value.uint8Value` | 0 ~ 255 |
| `FDB_TYPE_UINT16` | 17 | USMALLINT | `uint16_t` | `value.uint16Value` | 0 ~ 65535 |
| `FDB_TYPE_UINT32` | 18 | UINTEGER | `uint32_t` | `value.uint32Value` | 0 ~ 4294967295 |
| `FDB_TYPE_UINT64` | 19 | UBIGINT | `uint64_t` | `value.uint64Value` | 0 ~ 18446744073709551615 |

> **ABI 안정성**: enum 값은 고정입니다. BINARY=14, TIMESTAMP_NS=15 순서가 뒤바뀌어 있는 것은 의도적이며,  
> 기존 컴파일된 바이너리와의 호환성을 위해 변경할 수 없습니다.

---

## DECIMAL 상세

```
FDBColumnDef.precision  = 전체 유효 자릿수  (예: 10)
FDBColumnDef.scale      = 소수점 이하 자릿수 (예: 2)

실제 값 = decimalRawValue / pow(10, scale)
예:  precision=10, scale=2, decimalRawValue=123456  ->  1234.56
```

### DECIMAL 오버플로우 처리 (v2.0+)

```c
// int64_t 표현 범위(-9223372036854775808 ~ 9223372036854775807)를 초과하는
// DECIMAL(38, x) 등의 값 읽기 시:
//   -> FDB_ReadNextRow() FDB_FALSE 반환
//   -> err.errorMessage = "DECIMAL value in column 'xxx' exceeds int64_t range ..."
//   -> silent clamp 없음 (이전 버전과 차이)
```

---

## TIMESTAMP 상세

| 타입 | 단위 | 에포크 기준 | DuckDB 내부 저장 | 비고 |
|---|---|---|---|---|
| `TIMESTAMP_MS` | 밀리초 | 1970-01-01 UTC | int64 (ms) | 직접 ms 저장 |
| `TIMESTAMP_US` | 마이크로초 | 1970-01-01 UTC | int64 (us) | DuckDB 기본 TIMESTAMP |
| `TIMESTAMP_NS` | 나노초 | 1970-01-01 UTC | int64 (ns) | v2.0+ 신규 지원 |

```c
// 현재 시각을 TIMESTAMP_NS로 쓰기 (C11 timespec_get 예시)
struct timespec ts;
timespec_get(&ts, TIME_UTC);
int64_t ns = (int64_t)ts.tv_sec * 1000000000LL + ts.tv_nsec;

cell.type = FDB_TYPE_TIMESTAMP_NS;
cell.value.timestampNs = ns;
```

---

## VARCHAR / BINARY 포인터 유효성

Reader에서 반환되는 문자열/바이너리 포인터는 **다음 ReadNextRow/ReadBatch 호출까지만** 유효합니다.

```c
FDBCellValue cells[16];
int count;
FDB_ReadNextRow(reader, cells, 16, &count, &err);

const char* name = cells[1].value.stringValue.data;
int   nameLen   = cells[1].value.stringValue.length;

// OK: 여기서 사용
printf("name=%.*s\n", nameLen, name);

// OK: 필요하면 복사
char buf[256];
memcpy(buf, name, nameLen);
buf[nameLen] = '\0';

// NG: 다음 ReadNextRow 이후에는 name 포인터 무효
FDB_ReadNextRow(reader, cells, 16, &count, &err);
// name은 더 이상 유효하지 않음
```

---

## 압축 코덱

| 코덱 | 값 | 특징 |
|---|---|---|
| `FDB_COMPRESS_NONE` | 0 | 무압축, 가장 빠른 쓰기 |
| `FDB_COMPRESS_SNAPPY` | 1 | **기본값**, 빠른 압축/해제 |
| `FDB_COMPRESS_GZIP` | 2 | 높은 압축률, 느린 속도 |
| `FDB_COMPRESS_LZ4` | 3 | Snappy보다 빠름 |
| `FDB_COMPRESS_ZSTD` | 4 | 최고 압축률, 조절 가능 |

---

## 암호화 타입

| 타입 | 값 | 알고리즘 | 플랫폼 |
|---|---|---|---|
| `FDB_ENCRYPT_NONE` | 0 | 없음 | 전체 |
| `FDB_ENCRYPT_AES256_GCM` | 1 | AES-256-GCM (AEAD) | Win(BCrypt) / macOS(CommonCrypto) / Linux(OpenSSL) |
| `FDB_ENCRYPT_CHACHA20` | 2 | ChaCha20-Poly1305 (RFC 8439) | **전체 플랫폼** (portable) |

> 크로스 플랫폼 호환을 위해서는 `FDB_ENCRYPT_CHACHA20` 권장.

---

## 로그 레벨 (v2.4+)

| 레벨 | 값 | 용도 |
|---|---|---|
| `FDB_LOG_DEBUG` | 0 | 내부 흐름 추적 (핸들 생성/해제 등) |
| `FDB_LOG_INFO` | 1 | 일반 정보 |
| `FDB_LOG_WARNING` | 2 | 비정상이지만 복구 가능한 상황 |
| `FDB_LOG_ERROR` | 3 | 예외 포착, 실패 |
