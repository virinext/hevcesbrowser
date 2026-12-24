# docs/

> **These documents are written primarily for AI agents, not for people.**
>
> They are working notes that help an AI assistant (and, to a lesser degree, a
> new contributor) get up to speed quickly. They intentionally contain
> implementation-level detail, code references, and unresolved observations.
> They are **not** user documentation, not a tutorial, and not a specification.
> A human reader will get more value from `README.md`, the source code, and the
> HEVC/H.265 standard itself. Please do not treat anything here as authoritative
> without checking the code.
>
> Keep them concise and current. When code and docs disagree, the code wins -
> fix the doc.

## Contents

- [`architecture.md`](architecture.md) - how the parser core is structured and
  how a bitstream flows through it.
- [`build.md`](build.md) - building with CMake and the legacy qmake flow, on
  Linux and Windows, plus common pitfalls.
- [`known-issues.md`](known-issues.md) - observations and potential risks found
  while reading the code. **Not** a verified bug list.

These files are referenced from [`../AGENTS.md`](../AGENTS.md).
