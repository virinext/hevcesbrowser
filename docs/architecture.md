# Parser architecture

> AI-oriented working notes. See [`README.md`](README.md) in this folder. This
> is not user documentation and not a HEVC specification.

## Layers

```
utils/hevc_es_browser_gui/   Qt5 + Qwt GUI      (consumer)
utils/hevc_es_browser_console/ Boost CLI        (consumer)
---------------------------------------------------------------
hevcparser/                  core library        (public API)
  include/HevcParser.h       abstract interface + consumer pattern
  include/Hevc.h             data model (all structs)
  include/HevcUtils.h        small helpers
  src/HevcParserImpl.*       the actual parser implementation
  src/BitstreamReader.*      bit-level reader with emulation prevention
  src/HevcUtils.cpp          log2(), calcNumPocTotalCurr()
```

The core is a standalone C++11 library with no runtime dependencies (Boost is
only needed by the tests and the CLI). Both UIs drive it through the same
interface and receive results via a callback.

## Public API (consumer pattern)

Defined in [`../hevcparser/include/HevcParser.h`](../hevcparser/include/HevcParser.h):

- `HEVC::Parser` - abstract parser. Created via `Parser::create()` and destroyed
  via `Parser::release()` (no direct `new`/`delete`).
- `Parser::process(pdata, size, offset)` - feeds a buffer, returns the number of
  bytes consumed (see "Incremental feeding" below).
- `Parser::Consumer` - implement `onNALUnit(shared_ptr<NALUnit>, const Info*)`
  and `onWarning(...)`. Register with `addConsumer()` / `releaseConsumer()`.
- `Parser::Info` - carries `m_position` (byte offset of the NAL unit in the
  stream). Warnings carry a `WarningType` (`OUT_OF_RANGE`,
  `REFERENCE_STRUCT_NOT_PRESENT`, `PROFILE_CONFORMANCE`).

Consumers receive `std::shared_ptr<NALUnit>`; the concrete type is recovered by
`getType()` + `std::static_pointer_cast` (see the tests for the pattern).

## Data model

All structures live in [`../hevcparser/include/Hevc.h`](../hevcparser/include/Hevc.h):

- `NALHeader` + `NALUnitType` enum (VPS=32, SPS=33, PPS=34, slices, SEI, AUD...).
- Parameter sets: `VPS`, `SPS`, `PPS`.
- `Slice` (with `SliceType` B/P/I) plus nested `ShortTermRefPicSet`,
  `RefPicListModification`, `PredWeightTable`.
- SEI: `SEI` holds a vector of `SeiMessage`, each with a `shared_ptr<SeiPayload>`.
  Concrete payloads (`MasteringDisplayInfo`, `PicTiming`, `ContentLightLevelInfo`,
  ...) derive from `SeiPayload`.
- Every parameter-set/SEI struct has `toDefault()` and usually `operator==`.

## Parsing flow

Entry point [`../hevcparser/src/HevcParserImpl.cpp`](../hevcparser/src/HevcParserImpl.cpp):

1. `process()` scans for a start code (`00 00 01` or `00 00 00 01`). On each hit
   it calls `processNALUnit()` and advances. Bytes that are not part of a NAL
   unit are skipped.
2. `processNALUnitHeader()` reads `forbidden_zero_bit`, 6-bit `type`,
   `nuh_layer_id` (6), `nuh_temporal_id_plus1` (3).
3. A `switch (header.type)` dispatches to `processVPS/SPS/PPS/Slice/AUD/SEI`.
   Unknown types become a bare `NALUnit` (header only).
4. Parameter sets are cached by id: `m_vpsMap`, `m_spsMap`, `m_ppsMap`. The last
   slice is kept in `m_lastSlice`.
5. After building the unit, the parser notifies every registered consumer via
   `onNALUnit()`.

Slices are split into `processSliceHeader()` then `processSliceData()`. The
header resolves its `PPS` then `SPS` from the maps; if a referenced parameter
set is missing it emits a `REFERENCE_STRUCT_NOT_PRESENT` warning, sets
`m_processFailed = true`, and returns early. **This means a slice can be
delivered with only a partially populated header** - consumers must check
`m_processFailed`.

SEI parsing: `processSEI()` walks `sei_message` payloads and dispatches by
`PayloadType` to `process<X>()` handlers, each filling a concrete `SeiPayload`.

## BitstreamReader

[`../hevcparser/src/BitstreamReader.h`](../hevcparser/src/BitstreamReader.h):

- Reads bits MSB-first, one byte at a time.
- Removes emulation-prevention bytes (`00 00 03` -> `00 00`) transparently while
  reading/skipping. This is why byte positions in the reader do not map 1:1 to
  file offsets.
- API: `getBit()`, `getBits(n)`, `skipBits(n)`, `showBits(n)` (peek, no advance),
  `getGolombU()`, `getGolombS()` (exp-Golomb), `available()`,
  `availableInNalU()`.
- Throws `std::runtime_error` on underflow ("not enough data").

## Incremental feeding

`process()` returns the count of bytes it has fully consumed. `BitstreamReader`
looks ahead across a NAL boundary, so a NAL unit whose trailing bytes are not yet
present is not consumed; the caller should feed the next chunk with the returned
count as `offset`. The GUI/CLI currently read the whole file at once, but the API
is designed for streaming.

## Where to add a feature

- New SEI payload: add a struct in `Hevc.h` (derive from `SeiPayload`), add a
  `processX()` in `HevcParserImpl`, wire it in `processSEI()`, and surface it in
  `utils/hevc_es_browser_gui/SyntaxViewer.cpp` and the CLI writers.
- New SPS/PPS/VPS field: extend the struct + `toDefault()` + the corresponding
  `processX()`, then extend the tests.
