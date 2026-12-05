# FileDBHelper — 빌드 가이드

> 버전: v2.4 | DuckDB v1.2.1 | 최종 수정: 2026-05-12

---

## 사전 요구사항

| 항목 | Windows | macOS | Linux |
|------|---------|-------|-------|
| 컴파일러 | MSVC 2019+ (VS 2019/2022) | Clang 12+ (Xcode 13+) | GCC 9+ / Clang 12+ |
| CMake | 3.16 이상 | 3.16 이상 | 3.16 이상 |
| DuckDB | v1.2.1 (동봉) | v1.2.1 (동봉) | v1.2.1 (동봉) |
| 암호화 | BCrypt (OS 내장) | CommonCrypto (OS 내장) | **OpenSSL (별도 설치)** |
| Python | 3.x (DEF 자동생성, 선택) | 불필요 | 불필요 |

> DuckDB v1.2.1 prebuilt 바이너리가 `external/` 폴더에 이미 동봉되어 있습니다.  
> **인터넷 연결 없이 완전 오프라인 빌드가 가능합니다 (Linux OpenSSL 제외).**

---

## 1. 빌드 스크립트 (권장)

### Windows — `Build.bat`

> **반드시 `x64 Native Tools Command Prompt for VS 2022`에서 실행하세요.**  
> 일반 cmd나 PowerShell에서는 cmake가 PATH에 없을 수 있습니다.

```bat
Build.bat
```

### macOS / Linux — `Build.sh`

```bash
chmod +x Build.sh
./Build.sh
```

### 공통 메뉴 구조

| 선택 | 동작 | 자동 검증 |
|------|------|:---------:|
| `[1]` Debug | 빌드 → 검증 → `bin/C++/Debug` 복사 | ✅ |
| `[2]` Release | 빌드 → 검증 → `bin/C++/Release` 복사 | ✅ |
| `[3]` Debug (C#) | 빌드 → 검증 → `bin/C#/Debug` 복사 | ✅ |
| `[4]` Release (C#) | 빌드 → 검증 → `bin/C#/Release` 복사 | ✅ |
| `[5]` Clean Build | 전체 재빌드 + 검증 | ✅ |
| `[6]` Build All | Debug + Release 빌드 + 검증 | ✅ |
| `[7]` Build All C# | Debug + Release C# 빌드 + 검증 | ✅ |
| `[8]` Reconfigure | CMake 재구성 | - |
| `[9]` Run Tests Debug | 검증만 실행 | ✅ |
| `[10]` Run Tests Release | 검증만 실행 | ✅ |
| `[11]` Exit | 종료 | - |

빌드 선택 시 자동으로 다음 순서로 진행됩니다:
```
cmake 빌드 → ctest 자동 실행 → Verification/*.log 저장 → bin/ 복사
```

---

## 2. 검증 로그

빌드 후 테스트 결과는 다음 위치에 저장됩니다:

| 플랫폼 | Debug 로그 | Release 로그 |
|--------|------------|--------------|
| Windows | `build\windows\Verification\Debug.log` | `build\windows\Verification\Release.log` |
| macOS arm64 | `build/macos_arm64/debug/Verification/Debug.log` | `build/macos_arm64/release/Verification/Release.log` |
| Linux | `build/linux/debug/Verification/Debug.log` | `build/linux/release/Verification/Release.log` |

로그 예시:
```
1:   Results: 271 passed, 0 failed
1/1 Test #1: FileDBHelperFunctionalTest ...... Passed 0.75 sec
100% tests passed, 0 tests failed out of 1
```

---

## 3. CMake 직접 빌드

### Windows (x64 Native Tools Command Prompt)

```bat
cmake -S . -B build\windows -G "Visual Studio 17 2022" -A x64
cmake --build build\windows --config Release --target RunTestsRelease
```

### macOS arm64

```bash
cmake -S . -B build/macos_arm64/release \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build build/macos_arm64/release --target RunTestsRelease
```

### macOS x64

```bash
cmake -S . -B build/macos_x64/release \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_ARCHITECTURES=x86_64
cmake --build build/macos_x64/release --target RunTestsRelease
```

### Linux

```bash
# OpenSSL 먼저 설치 (Ubuntu 기준)
sudo apt-get install -y libssl-dev

cmake -S . -B build/linux/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/linux/release --target RunTestsRelease
```

---

## 4. 빌드 출력물

### Windows Debug
```
bin\windows\debug\
├── FileDBHelperD.dll     ← 주요 라이브러리 (Debug 심볼 포함)
├── FileDBHelperD.lib     ← Import library
├── FileDBHelperD.pdb     ← 디버그 심볼
├── FileDBHelperTestD.exe ← 테스트 바이너리 (자동 빌드)
├── duckdb.dll             ← DuckDB 런타임 (자동 복사)
└── include\               ← 퍼블릭 헤더 (자동 복사)
    ├── api\FileDBHelper_API.h
    └── common\FDBEnums.h / FDBTypes.h / ...
```

### Windows Release
```
bin\windows\release\
├── FileDBHelper.dll
├── FileDBHelper.lib
├── FileDBHelperTest.exe  ← 테스트 바이너리 (자동 빌드)
├── duckdb.dll
└── include\
```

### macOS arm64 / x64 Release
```
bin/macos_arm64/release/
├── libFileDBHelper.dylib
├── libduckdb.dylib        ← DuckDB 런타임 (자동 복사)
└── include/
```

### Linux x64 Release
```
bin/linux/release/
├── libFileDBHelper.so
├── libduckdb.so           ← DuckDB 런타임 (자동 복사)
└── include/
```

---

## 5. 암호화 사양 (v2.3)

| 알고리즘 | 구현 | 메모리 | 제한 |
|---------|------|:------:|:----:|
| AES-256-GCM (Windows) | BCrypt `CHAIN_CALLS_FLAG` | O(64KB) | < 4GB |
| AES-256-GCM (macOS) | CommonCrypto 스트리밍 | O(64KB) | 무제한 |
| AES-256-GCM (Linux) | OpenSSL EVP 스트리밍 | O(64KB) | 무제한 |
| ChaCha20-Poly1305 (전 플랫폼) | RFC 8439 portable | O(64KB) | 무제한 |

- 키 도출: PBKDF2-HMAC-SHA256, **100,000회 반복**
- 솔트/Nonce: 각 16/12바이트 CSPRNG (매번 재생성)
- 최소 패스프레이즈: **8자** (미만 시 `FDB_CreateWriter`에서 에러 반환)

---

## 6. DEF 파일 재생성 (Windows 전용)

API 함수 추가/변경 시에만 필요합니다. CMake 빌드 시 Python이 있으면 자동 실행됩니다.

```bat
python symbols\ExtractExports.py .
```

생성 파일:
- `symbols\FileDBHelper.def`  — Release 링크용
- `symbols\FileDBHelperD.def` — Debug 링크용
- `symbols\All_Exports.txt`    — 전체 함수 목록

---

## 7. 외부 프로젝트에서 사용

### C / C++
```cmake
target_include_directories(MyApp PRIVATE path/to/FileDBHelper/include)
target_link_libraries(MyApp PRIVATE
    path/to/FileDBHelper/bin/windows/release/FileDBHelper.lib
)
# FileDBHelper.dll + duckdb.dll 을 실행 경로에 복사
```

### C# (P/Invoke)
```csharp
[DllImport("FileDBHelper.dll", CallingConvention = CallingConvention.Cdecl)]
static extern IntPtr FDB_OpenReader(
    [MarshalAs(UnmanagedType.LPStr)] string path,
    IntPtr options,
    ref FDBErrorInfo error);
```

### Python (ctypes)
```python
import ctypes
lib = ctypes.CDLL("./FileDBHelper.dll")  # 또는 .so / .dylib
lib.FDB_InitializeLibrary()
```

---

## 8. 문제 해결

| 증상 | 원인 | 해결 |
|------|------|------|
| `duckdb.h not found` | external/ 미설정 | `BuildDependencies.md` 참고 |
| `duckdb.dll not found` 런타임 | DLL 미복사 | `bin\` 폴더에 duckdb.dll 확인 |
| `LNK2019` 링크 오류 | DEF 파일 불일치 | `python symbols\ExtractExports.py .` 후 재빌드 |
| CRT 충돌 | DuckDB는 `/MD` | CMake 기본 설정 사용 (자동 `/MD`) |
| `OpenSSL not found` (Linux) | libssl-dev 미설치 | `sudo apt-get install libssl-dev` |
| `cmake` not found (Windows) | 일반 cmd에서 실행 | **x64 Native Tools Command Prompt** 사용 |
| AES-GCM 태그 불일치 | 잘못된 키 또는 손상된 파일 | 키 확인, 파일 무결성 검사 |
| TIMESTAMP_MS 값 이상 | 이전 FileDBHelper DLL 혼용 | FileDBHelper.dll로 완전 교체 |
| Reader가 TotalRows=-1 반환 | 스트리밍 모드 정상 동작 | `FDB_GetFileMetadata()` 먼저 호출 |
| DECIMAL 읽기 오류 | precision>18 int64 초과 | `FDB_TYPE_VARCHAR`로 읽은 후 파싱 |
