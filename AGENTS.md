# AGENTS.md

Guidance for AI agents and contributors working in this repository. Keep it
short: this file is loaded into every session, so prefer pointers to `docs/`
over long explanations here.

## Detailed docs

More detail lives in `docs/` (these are AI-oriented working notes, not user
documentation - read the code as the source of truth):

- `docs/architecture.md` - parser core structure and the bitstream flow.
- `docs/build.md` - CMake and legacy qmake builds, platform notes, pitfalls.
- `docs/known-issues.md` - unverified observations and potential risks.

## What this project is

HEVCESBrowser is a tool for analyzing HEVC/H.265 elementary bitstreams. It
displays syntax elements of an unmuxed HEVC elementary stream (`.h265`,
`.hevc`, `.265`). It does **not** demux containers; users are expected to
demux first (e.g. `ffmpeg -i input -vcodec copy -an video.h265`).

Original codebase is from 2014-2015 and is used by third parties on Windows
and Linux. Changes must be conservative and backward compatible.

## Repository layout

- `hevcparser/` - the parser core: a C++11 library with no runtime
  dependencies. This is the public API consumed by both UIs and external users.
  - `include/HevcParser.h` - public interface (`HEVC::Parser`, `Parser::Consumer`).
  - `include/Hevc.h` - data model (NAL/VPS/SPS/PPS/Slice/SEI structs).
  - `src/` - implementation (`HevcParserImpl.*`, `BitstreamReader.*`, `HevcUtils.*`).
  - `tests/` - Boost.Test suites and the `samples/` media used by them.
- `utils/hevc_es_browser_console/` - CLI app (Boost.Program_options).
- `utils/hevc_es_browser_gui/` - Qt5 + Qwt + QHexView GUI.
- `utils/common/` - shared helpers (`ConvToString`).
- `external/QHexView/` - git submodule (GUI only).
- `cmake/` - CMake modules (`FindQwt.cmake`, `HevcVersion.cmake`).
- `.github/workflows/ci.yml` - GitHub Actions CI.

## Build

Two build systems coexist and must both keep working:

- **CMake** (primary, actively maintained) - builds core, CLI, GUI, tests.
- **qmake** (legacy, `utils/hevc_es_browser_gui/*.pro`) - kept for old users.
  Do not modify the `.pro` file or `verinfo/verinfo.sh`.

Core + tests (the fastest path, no Qt/Qwt needed):

```sh
cmake -S . -B build-ci -DCMAKE_BUILD_TYPE=Release \
  -DWITH_TESTS=ON -DWITH_CONSOLE=OFF -DWITH_GUI=OFF
cmake --build build-ci --config Release --parallel
ctest --test-dir build-ci -C Release --output-on-failure
```

CMake options: `WITH_TESTS` (ON), `WITH_CONSOLE` (ON), `WITH_GUI` (OFF),
`USE_STATIC_BOOST` (OFF). GUI additionally needs Qt5 Widgets and Qwt.

Notes:
- `libhevcparser` is intentionally emitted into `<source>/build/` because the
  legacy `.pro` links `-lhevcparser` from there. Do not move it.
- `version_info.h` is generated at configure time by `cmake/HevcVersion.cmake`
  (replaces the old `verinfo.sh` pipeline). It is git-ignored; never commit it.
- Requires CMake >= 3.16. `ctest --test-dir` requires CMake >= 3.20.

## Tests

- Framework: Boost.Test. Entry point `hevcparser/tests/main.cpp`; suites in
  `tests/Parsing.cpp` and `tests/Params.cpp`.
- Tests read media files from `hevcparser/tests/samples/` (resolved via
  `__FILE__`). These samples are **committed to the repo**; do not rely on the
  `get_samples.sh` Dropbox script for CI.
- A test fails (does not skip) if its sample file is missing - keep the samples
  present.
- On Windows, Boost.Test is linked dynamically (vcpkg `x64-windows`), so
  `BOOST_TEST_DYN_LINK` is defined whenever `Boost_USE_STATIC_LIBS` is off.

## CI

`.github/workflows/ci.yml` builds core + tests on `ubuntu-latest` and
`windows-latest` for every push to `master` and every pull request. Linux uses
`libboost-test-dev`; Windows uses vcpkg (`boost-test:x64-windows`). CI does not
build the GUI or CLI yet.

## Conventions and constraints

- **Do not break the public API** in `hevcparser/include/` (`HevcParser.h`,
  `Hevc.h`). The core is consumed by GUI, CLI, and external users; API changes
  must be additive/backward compatible.
- **`BitstreamReader` is a hot path.** Changes to bitstream/emulation-prevention
  logic are risky; always run the full test suite against the real samples.
- Keep changes consistent with the surrounding style (C++11, tabs in CMake
  files, existing naming).
- Do not commit build artifacts, IDE files, generated `version_info.h`, or
  stray binaries. `build/`, `project/`, `project_linux/` and local IDE output
  stay out of git.
- Prefer meaningful commit messages; update `History.txt` / `README.md` for
  user-visible changes.

## Working agreements

- When touching the build, verify both CMake and the untouched qmake flow still
  make sense.
- Ask before removing or rewriting files that may be user work.
- Prefer small, focused changes with a clear rationale.

## Development guidelines

- Before changing code, inspect the relevant implementation,
  public headers, and existing tests. Follow established patterns
  rather than introducing unnecessary abstractions or refactoring.
- Preserve the public API and existing parsing behavior unless
  the task explicitly requires a change.
- When fixing a parser bug, add a regression test using a real
  HEVC bitstream sample whenever practical.
- Treat BitstreamReader and bitstream parsing logic as
  correctness-critical code. Avoid unrelated changes to
  bit reading, NAL unit handling, and emulation prevention.
- Preserve the legacy library output location
  (`<source>/build/`) required by qmake.
- Do not modify committed test samples without an explicit
  reason. Do not rely on external downloads for test data.
- For changes affecting parsing or the public API, run the
  complete test suite. For platform-dependent changes, verify
  both Linux and Windows builds.
- Avoid unrelated refactoring, dependency upgrades, and
  changes to legacy build files.