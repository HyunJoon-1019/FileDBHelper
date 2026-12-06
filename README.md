# FileDBHelper

[![Headers](https://github.com/HyunJoon-1019/FileDBHelper/actions/workflows/headers.yml/badge.svg)](https://github.com/HyunJoon-1019/FileDBHelper/actions/workflows/headers.yml)
[![Docs](https://github.com/HyunJoon-1019/FileDBHelper/actions/workflows/docs.yml/badge.svg)](https://github.com/HyunJoon-1019/FileDBHelper/actions/workflows/docs.yml)

> **포트폴리오 공개 저장소** — 공개 API 헤더, 문서, 테스트, 샘플만 포함합니다.
> 구현부(`src/`)는 공개하지 않으므로 이 저장소만으로는 빌드되지 않습니다.
> 코드 리뷰나 상세 내용이 필요하시면 연락 주세요.

DuckDB 기반 고성능 Parquet 라이브러리 — C ABI / Windows · macOS · Linux

---

## 개요

FileDBHelper은 **DuckDB**를 백엔드로 사용하는 Parquet 읽기/쓰기 라이브러리입니다.  
단일 C ABI를 통해 C, C++, C#(P/Invoke), Python(ctypes) 등 모든 언어에서 사용할 수 있습니다.

```c
// 쓰기
FDBWriterHandle w = FDB_CreateWriter("data.parquet", cols, n, &opts, &err);
FDB_WriteBatch(w, cells, rowCount, colCount, &err);
FDB_CloseWriter(w, &err);

// 읽기 (스트리밍 — 대용량 파일 안전)
FDBReaderHandle r = FDB_OpenReader("data.parquet", NULL, &err);
while (FDB_ReadNextRow(r, cells, colCount, &n, &err)) { /* ... */ }
FDB_CloseReader(r);
```

---

## 주요 특징

| 기능 | 설명 |
|---|---|
| **스트리밍 Reader** | `duckdb_pending_prepared_streaming` 기반 청크 단위 읽기 — 대용량 파일도 일정 메모리 |
| **단일 의존성** | `duckdb.dll / libduckdb.so / libduckdb.dylib` 하나만 필요 |
| **완전한 C ABI** | `extern "C"` + `noexcept` — C/C#/Python 호환 |
| **AEAD 암호화** | AES-256-GCM · ChaCha20-Poly1305 · PBKDF2-HMAC-SHA256 (3플랫폼 지원) |
| **컬럼 Projection** | 인덱스 또는 이름으로 원하는 컬럼만 선택 |
| **TIMESTAMP_NS** | 나노초 타임스탬프 전체 지원 |
| **DECIMAL 안전성** | int64 오버플로우 시 에러 반환 (silent clamp 없음) |
| **Auto-flush** | 10,000행마다 appender flush — Writer 메모리 상한 제어 |
| **임시 파일 안전** | PID+TID+counter 기반 temp 경로 — 동시 Writer 충돌 없음 |

---

## 플랫폼 지원

| 플랫폼 | 컴파일러 | 암호화 |
|---|---|---|
| Windows x64 | MSVC 2019 / 2022 | BCrypt (OS 내장) |
| macOS arm64 / x64 | Clang (Xcode 13+) | CommonCrypto (OS 내장) |
| Linux x64 | GCC 9+ / Clang 12+ | OpenSSL 1.1.x / 3.x |

---

## 빠른 시작

### 1. DuckDB 배치

```powershell
# Windows
$ver = "v1.2.1"
Invoke-WebRequest "https://github.com/duckdb/duckdb/releases/download/$ver/libduckdb-windows-amd64.zip" -OutFile duckdb.zip
Expand-Archive duckdb.zip -DestinationPath duckdb-win
# external\cpp_libs\duckdb\ 에 duckdb.h / duckdb.lib / duckdb.dll 배치
```

> 상세 설치 방법: [docs/BuildDependencies.md](docs/BuildDependencies.md)

### 2. 빌드

```bat
:: Windows
Build.bat

:: macOS / Linux
./Build.sh
```

> 빌드 옵션 상세: [docs/BuildGuide.md](docs/BuildGuide.md)

### 3. 산출물

```
bin\windows\release\
├── FileDBHelper.dll    ← 배포할 DLL
├── FileDBHelper.lib    ← 링크용 import library
├── duckdb.dll           ← DuckDB 런타임 (함께 배포)
└── include\             ← 퍼블릭 헤더
```

---

## 문서

| 문서 | 내용 |
|---|---|
| [docs/API_Guide.md](docs/API_Guide.md) | 전체 API 사용법, 예제 코드 |
| [docs/TypeReference.md](docs/TypeReference.md) | 타입 매핑 테이블, DECIMAL/TIMESTAMP 상세 |
| [docs/BuildDependencies.md](docs/BuildDependencies.md) | DuckDB / OpenSSL 설치 방법 |
| [docs/BuildGuide.md](docs/BuildGuide.md) | CMake 빌드, 문제 해결 |

---

## 프로젝트 구조

```
FileDBHelper/
├── CMakeLists.txt
├── Build.bat / Build.sh
├── docs/                        ← 문서
├── include/
│   ├── api/
│   │   └── FileDBHelper_API.h  ← 공개 C API (유일한 사용자 헤더)
│   └── common/
│       ├── FDBDefines.h        ← 플랫폼 매크로, 기본 타입
│       ├── FDBEnums.h          ← 타입 / 압축 / 암호화 / 에러 열거형
│       └── FDBStructs.h        ← FDBCellValue, FDBReadOptions 등 구조체
├── src/cpp/
│   ├── api/
│   │   └── FileDBHelperAPI.cpp ← C ABI 경계 (예외 차단)
│   ├── core/
│   │   ├── FileDBHelperWriter  ← DuckDB appender 기반 Parquet 쓰기
│   │   └── FileDBHelperReader  ← 스트리밍 청크 기반 Parquet 읽기
│   ├── common/
│   │   └── FDBTypeConverter    ← DuckDB ↔ FDB 타입 매핑
│   └── utils/
│       ├── FDBCrypto           ← AES-256-GCM / ChaCha20-Poly1305 암호화
│       └── FDBFileUtils        ← 파일 존재/삭제/목록
├── symbols/
│   ├── ExtractExports.py        ← DEF 파일 자동 생성 스크립트
│   ├── FileDBHelper.def        ← Release linker DEF
│   └── FileDBHelperD.def       ← Debug linker DEF
├── test/
│   └── FileDBHelperTest.cpp    ← 기능 테스트
└── external/
    └── cpp_libs/duckdb/         ← DuckDB 바이너리 (별도 배치 필요)
```

