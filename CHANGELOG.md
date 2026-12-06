# Changelog

All notable changes to the engine are recorded here. Releases use annotated git
tags named `engine-v<major>.<minor>.<patch>` and follow semantic versioning for
the engine's public surface (UCI commands, move/FEN notation, and the C API used
by platform wrappers).

## engine-v1.1.1

### Fixed

- En passant removed the wrong pawn when another enemy pawn also touched the
  en-passant square. The capture scanned the six neighbours of that square and
  took the first enemy pawn. It now removes the pawn that double-pushed, one
  step past the en-passant square in that pawn's forward direction.

### Added

- `make test` builds and runs `tests/test_en_passant.c`, a regression test for
  both colours.

## engine-v1.1.0

Relicense the engine from MIT to GNU GPL version 3 only (`GPL-3.0-only`).

## engine-v1.0.0

First tagged engine release.

- Core Gliński hexagonal chess engine: 91-cell board, 128-bit bitboards, per-ray
  attack tables, Zobrist hashing, iterative-deepening alpha-beta search, and a
  100,000-entry transposition table.
- UCI protocol support for hex squares (`a1`-`l11`) and file-major FEN.
- Consumed as a pinned git submodule by the `cursed-chess` platform, which adds
  the HTTP service and WebAssembly wrapper around this core.
