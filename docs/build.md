# Building

> AI-oriented working notes. See [`README.md`](README.md) in this folder. Not
> user documentation. When in doubt, read the actual CMake files.

Two build systems coexist. **Both must keep working.**

- **CMake** - primary and actively maintained. Builds core, CLI, GUI, tests.
- **qmake** - legacy, only for the GUI (`utils/hevc_es_browser_gui/*.pro`).
  Kept for existing users. Do not modify the `.pro` file or
  `verinfo/verinfo.sh`.

## Prerequisites

| Component            | Needed for          | Notes                                   |
| -------------------- | ------------------- | --------------------------------------- |
| CMake >= 3.16        | everything          | `ctest --test-dir` needs >= 3.20        |
| C++11 compiler       | everything          | GCC, Clang, or MSVC                     |
| Boost (unit_test)    | tests               | `libboost-test-dev` / vcpkg `boost-test`|
| Boost (program_opts) | CLI                 | only when `WITH_CONSOLE=ON`             |
| Qt5 Widgets, Qwt     | GUI                 | only when `WITH_GUI=ON`                 |
| Git                  | version header      | optional; falls back to commit `0`      |

## CMake

Options (see top-level [`../CMakeLists.txt`](../CMakeLists.txt)):

- `WITH_TESTS` (default ON)
- `WITH_CONSOLE` (default ON)
- `WITH_GUI` (default OFF)
- `USE_STATIC_BOOST` (default OFF)

Core + tests only (fastest, no Qt/Qwt):

```sh
cmake -S . -B build-ci -DCMAKE_BUILD_TYPE=Release \
  -DWITH_TESTS=ON -DWITH_CONSOLE=OFF -DWITH_GUI=OFF
cmake --build build-ci --config Release --parallel
ctest --test-dir build-ci -C Release --output-on-failure
```

Everything (needs Qt5 + Qwt):

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DWITH_TESTS=ON -DWITH_CONSOLE=ON -DWITH_GUI=ON
cmake --build build --config Release --parallel
```

### Output locations (do not "fix" these)

- `libhevcparser` (static) is emitted into `<source>/build/`, **not** the binary
  dir. Reason: the legacy `.pro` does `QMAKE_LIBDIR += ../../build` and
  `LIBS += -lhevcparser`. Moving it breaks the qmake GUI build.
- Executables go to `CMAKE_BINARY_DIR` (the `-B` directory).
- On multi-config generators (MSVC) everything is under a `Release/` /
  `Debug/` subfolder; use `--config` and `ctest -C`.

### Version header

`utils/hevc_es_browser_gui/version_info.h` is generated at configure time by
[`../cmake/HevcVersion.cmake`](../cmake/HevcVersion.cmake). It replaces the old
bash `verinfo/verinfo.sh` pipeline:

- major/minor from `utils/hevc_es_browser_gui/version` (two lines);
- commit count from `git rev-list --count HEAD` (0 if git unavailable);
- date as `%d%m%y`;
- result: `VERSION_STR "major.minor.commit.ddmmyy"`.

The header is written next to the sources so the quoted include in
`MainWindow.cpp` resolves for both CMake and qmake, and it is git-ignored.
Never commit it.

## qmake (legacy GUI only)

```sh
cd utils/hevc_es_browser_gui
qmake hevc_es_browser_gui.pro
make gitinfo   # runs verinfo/verinfo.sh to produce version_info.h
make
```

This expects `libhevcparser` to already exist in `<source>/build/` (produce it
with the CMake build first). `make gitinfo` uses bash + sed + date, so it is
awkward on Windows without a bash shell.

## Platform notes

- **Windows / MSVC**: the GUI target sets `/permissive-` (QHexView uses `OR` as
  an identifier) and `/ENTRY:mainCRTStartup`; `legacy_stdio_definitions` is
  linked on Win32. Boost.Test is linked dynamically under the vcpkg
  `x64-windows` triplet, which is why `BOOST_TEST_DYN_LINK` is defined whenever
  `Boost_USE_STATIC_LIBS` is OFF (see `hevcparser/CMakeLists.txt`).
- **Linux**: `-fPIC` is added to `CMAKE_CXX_FLAGS`.
- **MinGW**: `-D__NO_INLINE__` is added as a glm workaround.

## Common pitfalls

- `find_package(Qwt)` fails: install Qwt and make sure `qwt.h` and the library
  are discoverable. [`../cmake/FindQwt.cmake`](../cmake/FindQwt.cmake) searches
  common Unix paths and `QWT_DIR`/`QWTDIR`/`QWT_ROOT`/`QWTROOT` env vars; it does
  not search vcpkg/Windows layouts.
- `find_package(Boost ... unit_test_framework)` fails on Windows: install it via
  vcpkg and pass `-DCMAKE_TOOLCHAIN_FILE=.../vcpkg.cmake`.
- Tests fail with an allocation error / crash: a sample file is missing (see
  [`known-issues.md`](known-issues.md)).
