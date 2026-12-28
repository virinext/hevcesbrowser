# Known issues and observations

> AI-oriented working notes. See [`README.md`](README.md) in this folder.
>
> **Important:** the items below are **observations from reading the code, not
> verified bugs.** They were noted to help future work, but none has been
> reproduced with a test or a real stream. Do not treat them as confirmed
> defects, do not "fix" them on a whim, and do not assume the list is complete.
> If you investigate one, reproduce it first and then either confirm or dismiss
> it here.

## Parser core

- **`BitstreamReader::skipBits()` mishandles emulation prevention — VERIFIED.**
  [`../hevcparser/src/BitstreamReader.cpp`](../hevcparser/src/BitstreamReader.cpp).
  Unlike `getBit()`, the fractional-bit carry (`m_posBase++` in the `else`
  branch) does not check for the `00 00 03` pattern, and the function performs
  an unconditional EP check at entry even when positioned mid-byte. On real
  streams where an emulation prevention byte falls at that boundary this
  desynchronizes parsing (reproduced 2026-12-28: CLI hung/garbled on
  `tests/samples/WPP_AND_TILE_10Bit422Test_HIGH_TP_444_10BIT_RExt_Apple_2_1_slice.bit`
  while PTL reserved bits were skipped with `skipBits()`; switching the PTL
  code to `getBits()` fixed it). Remaining caller: SEI payload skip in
  `HevcParserImpl.cpp` (`bs.skipBits(payloadSize * 8)`) — potentially affected
  on streams with EP bytes inside SEI payloads. Fix `skipBits()` itself (mirror
  `getBit()` semantics) only together with a targeted test.

- **`BitstreamReader::getBit()` byte advance** -
  [`../hevcparser/src/BitstreamReader.cpp`](../hevcparser/src/BitstreamReader.cpp).
  The carry into the next byte relies on `if (m_posInBase > CHAR_BIT)` after
  decrementing `m_posInBase`. With `std::size_t`, decrementing below 0 wraps to
  `SIZE_MAX`, so the condition only triggers "by accident". The logic appears to
  work, but it is fragile. This is a hot path - do not touch it without full
  test coverage.

- **`availableInNalU()` unit mismatch** -
  [`../hevcparser/src/BitstreamReader.cpp`](../hevcparser/src/BitstreamReader.cpp).
  One return path yields `m_size` (bytes) while other paths compute a bit count.
  The caller may interpret the result inconsistently.

- **`getGolombU()` swallows overflow** -
  [`../hevcparser/src/BitstreamReader.cpp`](../hevcparser/src/BitstreamReader.cpp).
  When `numZeroBits >= 32` it returns `0` instead of raising (the `throw` is
  commented out). This can silently mask corrupt bitstreams.

- **Swallowed allocation errors** -
  [`../hevcparser/src/HevcParserImpl.cpp`](../hevcparser/src/HevcParserImpl.cpp).
  `process()` has `catch (std::bad_alloc &err) { }` with an empty body.

- **Duplicated slice-type macros** -
  [`../hevcparser/src/HevcParserImpl.cpp`](../hevcparser/src/HevcParserImpl.cpp)
  defines `SLICE_B/P/I` locally, duplicating `Slice::SliceType`.

- **Partially parsed slices** - a slice whose referenced PPS/SPS is missing is
  still delivered to consumers with `m_processFailed = true` and an incomplete
  header. Consumers must check that flag.

## Tests

- **Tests fail (do not skip) when a sample is missing.** `Parsing.cpp` opens
  `getSourceDir() + "/samples/<file>"`; if the file is absent the `ifstream` is
  empty, `tellg()` returns `-1`, and `new char[huge]` throws. Samples are now
  committed under `hevcparser/tests/samples/`, so this is only a risk if files
  are removed or the path changes.

- **Legacy `get_samples.sh` is Dropbox-based and flaky** -
  [`../hevcparser/tests/samples/get_samples.sh`](../hevcparser/tests/samples/get_samples.sh).
  It is no longer used by CI (samples are committed) but still exists. Do not
  reintroduce it into the build/CI path.

## Build / repo hygiene

- **Two build systems.** CMake and qmake both exist; keeping them consistent is
  ongoing work. The `.pro` file is intentionally left untouched.

- **Untracked artifacts in the working tree.** Local build dirs
  (`project/`, `project_linux/`, `build/`) and Windows DLLs under
  `install_files/win/` may appear untracked. Do not `git add .`; stage files
  explicitly.

- **GUI dependencies** were trimmed (unused Boost components, OpenSSL, Qt5
  Network/concurrent removed). If GUI code later needs them, add them back
  deliberately rather than restoring the old blanket `find_package` calls.

## Not yet covered by CI

- CI currently builds **core + tests only** (Linux + Windows). The CLI and GUI
  are not built in CI, and Qwt/Qt availability is not exercised there.
