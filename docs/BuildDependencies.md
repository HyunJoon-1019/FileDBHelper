# FileDBHelper — 빌드 의존성

> 버전: v2.4 | DuckDB v1.2.1

FileDBHelper는 **DuckDB prebuilt 바이너리**가 `external/` 폴더에 동봉되어 있어  
**인터넷 연결 없이 완전 오프라인 빌드가 가능합니다 (Linux의 OpenSSL 제외).**

---

## 의존성 요약

| 플랫폼 | DuckDB | 암호화 | 추가 설치 필요 |
|--------|:------:|:------:|:--------------:|
| Windows x64 | ✅ 동봉 (`external/cpp_libs/`) | BCrypt (OS 내장) | **없음** |
| macOS arm64 | ✅ 동봉 (`external/cpp_libs_macos_arm64/`) | CommonCrypto (OS 내장) | **없음** |
| macOS x64 | ✅ 동봉 (`external/cpp_libs_macos_x64/`) | CommonCrypto (OS 내장) | **없음** |
| Linux x64 | ✅ 동봉 (`external/cpp_libs_linux/`) | **OpenSSL** | `libssl-dev` 설치 필요 |

> macOS와 Linux의 DuckDB는 universal/amd64 prebuilt로 별도 빌드 없이 바로 사용 가능합니다.

---

## 동봉된 DuckDB 버전: v1.2.1

```
external/
├── cpp_libs/duckdb/              ← Windows x64
│   ├── include/duckdb.h
│   └── bin/
│       ├── Debug/duckdb.dll + duckdb.lib
│       └── Release/duckdb.dll + duckdb.lib
│
├── cpp_libs_macos_arm64/duckdb/  ← macOS Apple Silicon
│   ├── include/duckdb.h + duckdb.hpp
│   └── bin/libduckdb.dylib       (Universal Binary)
│
├── cpp_libs_macos_x64/duckdb/   ← macOS Intel
│   ├── include/duckdb.h + duckdb.hpp
│   └── bin/libduckdb.dylib       (Universal Binary)
│
└── cpp_libs_linux/duckdb/        ← Linux x64
    ├── include/duckdb.h + duckdb.hpp
    └── bin/libduckdb.so
```

---

## 오프라인 빌드 가능 여부

| 플랫폼 | 완전 오프라인 | 이유 |
|--------|:------------:|------|
| **Windows** | ✅ 가능 | DuckDB 동봉 + BCrypt OS 내장 |
| **macOS arm64** | ✅ 가능 | DuckDB 동봉 + CommonCrypto OS 내장 |
| **macOS x64** | ✅ 가능 | DuckDB 동봉 + CommonCrypto OS 내장 |
| **Linux** | ⚠️ OpenSSL 필요 | DuckDB 동봉, OpenSSL은 미동봉 |

### Linux OpenSSL 오프라인 설치 방법

인터넷이 안 되는 폐쇄망 환경에서는 패키지를 미리 받아 전달하거나 소스 빌드합니다:

```bash
# 온라인 머신에서 deb 패키지 다운로드 후 전달
apt-get download libssl-dev

# 오프라인 머신에서 설치
dpkg -i libssl-dev_*.deb
```

또는 OpenSSL을 소스에서 빌드 후 `OPENSSL_ROOT_DIR`로 지정:
```bash
cmake -S . -B build/linux/release \
    -DCMAKE_BUILD_TYPE=Release \
    -DOPENSSL_ROOT_DIR=/path/to/openssl
```

---

## DuckDB 업데이트 방법 (온라인 환경)

현재 동봉 버전을 최신으로 교체하려면:

### Windows
```powershell
$ver = "v1.2.1"  # 원하는 버전으로 변경
$url = "https://github.com/duckdb/duckdb/releases/download/$ver/libduckdb-windows-amd64.zip"
Invoke-WebRequest -Uri $url -OutFile "duckdb-win.zip"
Expand-Archive -Path "duckdb-win.zip" -DestinationPath "duckdb-win"

$dst = "external\cpp_libs\duckdb"
Copy-Item "duckdb-win\duckdb.h"   "$dst\include\"
Copy-Item "duckdb-win\duckdb.lib" "$dst\bin\Release\"
Copy-Item "duckdb-win\duckdb.dll" "$dst\bin\Release\"
Copy-Item "duckdb-win\duckdb.lib" "$dst\bin\Debug\"
Copy-Item "duckdb-win\duckdb.dll" "$dst\bin\Debug\"
Remove-Item -Recurse duckdb-win, duckdb-win.zip
```

### macOS (Universal — arm64 + x64 동시 지원)
```bash
VER="v1.2.1"
curl -L "https://github.com/duckdb/duckdb/releases/download/${VER}/libduckdb-osx-universal.zip" \
     -o duckdb-osx.zip
unzip duckdb-osx.zip -d duckdb-osx

for dir in external/cpp_libs_macos_arm64/duckdb external/cpp_libs_macos_x64/duckdb; do
    cp duckdb-osx/duckdb.h        $dir/include/
    cp duckdb-osx/duckdb.hpp      $dir/include/
    cp duckdb-osx/libduckdb.dylib $dir/bin/
done
rm -rf duckdb-osx duckdb-osx.zip
```

### Linux
```bash
VER="v1.2.1"
curl -L "https://github.com/duckdb/duckdb/releases/download/${VER}/libduckdb-linux-amd64.zip" \
     -o duckdb-linux.zip
unzip duckdb-linux.zip -d duckdb-linux

cp duckdb-linux/duckdb.h     external/cpp_libs_linux/duckdb/include/
cp duckdb-linux/duckdb.hpp   external/cpp_libs_linux/duckdb/include/
cp duckdb-linux/libduckdb.so external/cpp_libs_linux/duckdb/bin/
rm -rf duckdb-linux duckdb-linux.zip
```

---

## Build.bat 실행 환경 (Windows)

> **반드시 `x64 Native Tools Command Prompt for VS 2022`에서 실행해야 합니다.**

이 환경에서는 cmake, cl.exe, link.exe 등이 PATH에 자동으로 설정됩니다.  
일반 cmd나 PowerShell에서 실행하면 cmake를 찾지 못해 오류가 발생합니다.

시작 메뉴 → `x64 Native Tools Command Prompt for VS 2022` 검색 후 실행:
```bat
cd /d C:\path\to\FileDBHelper
Build.bat
```
