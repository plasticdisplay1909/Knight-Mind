# Knight Mind — System Design

Version 1.1 · Owner: Chief Software Architect · Supersedes ARCHITECTURE.md v1.0
Changes after baseline only via Architecture Change Request (§11).

---

## 1. Design Decisions

| Decision | Choice | Rationale |
|---|---|---|
| Language | C11, no compiler extensions in public headers | Portability, `_Static_assert`, fixed-width types |
| Board representation | **Bitboards** + 64-entry mailbox mirror | Set-wise attack/mobility ops; O(1) "piece on square" |
| Sliding attacks | **Magic bitboards**, generated at startup | Constant-time lookup, no huge static tables |
| Square mapping | Little-endian rank-file, `A1=0 … H8=63` | Natural for shifts and `ctz` |
| Move encoding | 16 bits: `from(6) \| to(6) \| flags(4)` | Fits TT entries and move lists |
| Search | Negamax + alpha-beta, PVS, iterative deepening, quiescence, TT | Essential core; extensions are additive |
| Hashing | 64-bit Zobrist, incremental in make/unmake | TT keys, repetition detection |
| Move application | `make_move` / `unmake_move` with undo stack inside `Position` | No copying, no heap |
| Threads | 1 search thread + 1 I/O thread (stop/quit) | Simplicity; Lazy-SMP optional |
| Dynamic memory | Startup only (TT, tables); **none during search** | Speed, determinism |

---

## 2. Layered Architecture

```mermaid
flowchart TB
    subgraph L5[Application]
        MAIN[main.c]
        UCI[uci]
    end
    subgraph L4[Engine]
        SEARCH[search<br/>incl. tt, ordering, timeman]
        EVAL[evaluation]
    end
    subgraph L3[Rules]
        MOVEGEN[movegen<br/>incl. perft]
        PROTO[protocol<br/>fen / san / pgn]
    end
    subgraph L2[State]
        POS[position<br/>state, make/unmake, zobrist]
        ATK[attacks<br/>leaper tables, magics]
    end
    subgraph L1[Foundation]
        BOARD[board<br/>types, bitboard ops,<br/>error, log, rng, timer]
    end

    MAIN --> UCI
    UCI --> SEARCH
    UCI --> PROTO
    SEARCH --> EVAL
    SEARCH --> MOVEGEN
    EVAL --> POS
    EVAL --> ATK
    MOVEGEN --> POS
    MOVEGEN --> ATK
    PROTO --> MOVEGEN
    PROTO --> POS
    POS --> ATK
    POS --> BOARD
    ATK --> BOARD
```

**Rule:** a module may include headers only from its own layer or lower. Upward includes fail `make deps-check`.

---

## 3. Module Responsibilities

| Module | Directory | Responsibility |
|---|---|---|
| **board** | `src/board/` | Foundation primitives only: bitboard helpers (popcount, ctz, shifts, masks), error codes, logging, RNG, timer. No chess state. |
| **attacks** | `src/attacks/` | Pawn/knight/king tables, magic bitboards for bishop/rook/queen, between/line masks. Pure lookups after `atk_init()`. |
| **position** | `src/position/` | `Position` lifecycle, piece add/remove, `pos_make_move`, `pos_unmake_move`, null move, Zobrist keys, attacked-by queries, check/pin helpers, repetition and 50-move detection, `pos_is_ok` consistency checker. |
| **movegen** | `src/movegen/` | Pseudo-legal and legal generation, capture-only generation (quiescence), legality test for a single move, perft/divide. |
| **evaluation** | `src/evaluation/` | `eval_position`: material, PSQT, pawn structure, mobility, king safety, tapered phase. Read-only on `Position`. |
| **search** | `src/search/` | Iterative deepening, negamax/PVS, quiescence, TT (`tt.c`), move ordering (`ordering.c`), pruning/reductions, time management (`timeman.c`), search control (stop flag). No I/O. |
| **protocol** | `src/protocol/` | Text formats: FEN parse/print, long-algebraic (UCI) move parse/print, SAN, PGN read/write. No engine logic. |
| **uci** | `src/uci/` | UCI command loop, option table, `go` parameter parsing, `info`/`bestmove` output, I/O thread. |
| **main** | `src/main.c` | Calls init functions in order, runs `uci_loop` or CLI modes (`perft`, `bench`). |

Initialisation order (enforced in `main.c`): `atk_init` → `zobrist_init` → `eval_init` → `tt_init` → `uci_loop`.

---

## 4. Module Dependency Matrix

Rows depend on columns (`X` = allowed).

| ↓ depends on → | board | attacks | position | movegen | evaluation | search | protocol | uci |
|---|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|
| **board** | – | | | | | | | |
| **attacks** | X | – | | | | | | |
| **position** | X | X | – | | | | | |
| **movegen** | X | X | X | – | | | | |
| **evaluation** | X | X | X | | – | | | |
| **search** | X | X | X | X | X | – | | |
| **protocol** | X | | X | X | | | – | |
| **uci** | X | | X | X | | X | X | – |

Constraints:
- `evaluation` never includes `movegen` (mobility from `attacks` directly).
- `search/tt` stores only `Move`, `Score`, `Key`, depth, bound; it never includes `position.h`.
- `search` performs no I/O; it reports via `SearchCallbacks`.
- `protocol` never includes `search`.

---

## 5. Repository Layout & Ownership

```
knight-mind/
├── .github/{workflows,ISSUE_TEMPLATE,pull_request_template.md}
├── include/knightmind/          PUBLIC headers (the contract), included as <knightmind/x.h>
│   ├── types.h                  Core enums, Move, MoveList, Position, Undo
│   ├── bitboard.h  error.h  log.h  rng.h  timer.h        (board)
│   ├── attacks.h                                          (attacks)
│   ├── position.h  zobrist.h                              (position)
│   ├── movegen.h  perft.h                                 (movegen)
│   ├── eval.h                                             (evaluation)
│   ├── search.h  tt.h  timeman.h                          (search)
│   ├── fen.h  san.h  pgn.h  movetext.h                    (protocol)
│   └── uci.h                                              (uci)
├── src/{board,attacks,position,movegen,evaluation,search,protocol,uci}/  main.c
├── tests/{unit,integration,perft}/      unit framework: tests/unit/unity/
├── benchmarks/   scripts/   docs/{architecture,research,reports,team}/
└── Makefile  README.md  CONTRIBUTING.md  CHANGELOG.md  LICENSE  .gitignore
```

| Module(s) | Owner |
|---|---|
| board, position (incl. Zobrist) | Member 1 — Core |
| attacks, movegen, perft | Member 2 — Move generation |
| evaluation | Member 3 — Evaluation |
| search (negamax, quiescence, ordering) | Member 4 — Search |
| tt, timeman, benchmarks, profiling | Member 5 — Performance |
| protocol, uci, test infrastructure, CI | Member 6 — Interface & QA |
| `include/knightmind/`, Makefile, docs/architecture, reviews | Chief Architect |

---

## 6. Core Data Model

Authoritative source: `include/knightmind/types.h`.

- `Square` 0–63, `Bitboard`/`Key` = `uint64_t`, `Score` = `int32_t` (centipawns, side-to-move relative)
- `Move` = `uint16_t`: bits 0–5 `to`, 6–11 `from`, 12–15 flags (bit 2 capture, bit 3 promotion)
- `Piece` = `color<<3 | type`; `PIECE_NONE = 0`
- `Position`: `by_type[]`, `by_color[]`, `occupied`, mailbox `board[]`, `king_sq[]`, side, castling mask, ep square, clocks, `key`, undo history
- `MoveList`: fixed `Move[256]` + `scores[256]` + `count`, always stack-allocated
- Search types (`SearchLimits`, `SearchInfo`, `SearchResult`, `SearchCallbacks`) live in `search.h`

---

## 7. Naming & Coding Standards

**Includes:** `#include <knightmind/position.h>` (angle brackets, always module-qualified). A `.c` file includes its own header **first**.

**Symbol prefixes**

| Module | Prefix | Example |
|---|---|---|
| board | `bb_`, `km_`, `log_`, `rng_`, `timer_` | `bb_popcount`, `km_status_str` |
| attacks | `atk_` | `atk_rook(sq, occ)` |
| position | `pos_`, `zobrist_` | `pos_make_move` |
| movegen | `mg_`, `perft_` | `mg_generate_legal` |
| evaluation | `eval_` | `eval_position` |
| search | `search_`, `tt_`, `tm_` | `search_run`, `tt_probe` |
| protocol | `fen_`, `san_`, `pgn_`, `movetext_` | `fen_parse` |
| uci | `uci_` | `uci_loop` |

**Style:** types `PascalCase`; functions/variables `lower_snake`; macros/enum constants `UPPER_SNAKE`; guards `KM_<NAME>_H`; files `lower_snake`.

**Rules**
1. `-std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion`; zero warnings on gcc and clang (CI uses `WERROR=1`).
2. ≤ 60 lines per function, ≤ 100 columns, 4-space indent; `clang-format` config is authoritative.
3. Global mutable state only for read-only-after-init tables and the single TT.
4. Every public function documented in its header: purpose, parameters, ownership, errors, thread-safety.
5. `const` wherever possible; read-only functions take `const Position *`.
6. No `malloc`/VLAs/unbounded recursion in hot paths.
7. No magic numbers; named constants in the owning header.
8. Private helpers are `static`.

---

## 8. Memory Conventions

| Category | Rule |
|---|---|
| Stack objects | `Position`, `MoveList`, per-ply search stack live on stack/static storage; passed by pointer |
| Init-time heap | Only in `*_init` / `tt_resize`; each has a paired `*_free`; the allocating module owns the memory |
| Alignment | Large tables via `km_aligned_alloc(64, n)` |
| Out of memory | Wrappers return `NULL`; callers return `KM_ERR_NOMEM`; never silently abort |
| Verification | CI runs tests under ASan+UBSan; Valgrind leak check before each milestone |

---

## 9. Error Handling

- Fallible functions return `KmStatus` (`KM_OK = 0`, negative on error) and deliver results via out-parameters.
- Pure queries return `bool`/values and cannot fail.
- Hot-path functions (`pos_make_move`, `mg_generate_*`, `eval_position`) assume valid input; preconditions use `KM_ASSERT` (active in debug/asan builds only).
- All external input (FEN, UCI, PGN) is fully validated; malformed input yields a status code, never a crash.
- Logging goes to `stderr` only; `stdout` is reserved for UCI output.

```c
KmStatus st = fen_parse(&pos, fen);
if (st != KM_OK) { log_warn("bad FEN: %s", km_status_str(st)); return st; }
```

---

## 10. Build, Integration, Git

**Build:** `make` (release), `make debug`, `make asan`, `make test`, `make perft`, `make bench`, `make format`, `make deps-check`, `make clean`. Outputs under `build/<config>/`.

**Tests:** `tests/unit/test_<module>.c`, `tests/integration/test_*.c`, `tests/perft/test_perft.c`; Unity lives in `tests/unit/unity/`. Each test file is its own executable linked against all library objects.

**Merge procedure (into `develop`)**
1. `make test` and `make asan` pass on the feature branch.
2. `make perft` unchanged for any `position`/`movegen`/`attacks` change.
3. `make bench` node count pasted in PR for any `search`/`evaluation` change.
4. Architect approval for anything under `include/knightmind/`.
5. Squash-merge; CI reruns on `develop`.

**Stub policy:** unfinished dependencies are stubbed in `tests/` against the real header; headers are never copied or modified locally.

**Branches:** `main` (tagged milestones only) · `develop` (always green) · `feature/<module>-<topic>` · `fix/<module>-<issue>` · `docs/<topic>` · `release/<tag>`.

**Commits:** `module: imperative summary` (≤ 72 chars), one logical change each.

**Pull requests:** template checklist (tests, sanitizer run, perft/bench output, header docs); ≥ 1 peer approval plus Architect for interface or cross-module changes; no self-merge; branch protection on `main` and `develop`; review target 24 h.

**Architect review checklist:** layer rule · no duplicated utility · ownership documented · error paths covered · no hot-path allocation · prefix/naming · no new global state · minimal header includes.

---

## 11. Interface Change Control

1. Headers in `include/knightmind/` are frozen per milestone. Additive changes go in a PR labelled `interface` with Architect approval.
2. Breaking changes need an Architecture Change Request (reason, affected modules, migration plan) and land only at milestone boundaries unless blocking.
3. Conflicts between modules are resolved by the Architect within 24 h and logged in `docs/architecture/decisions.md` (one ADR per decision).

---

## 12. Testing Requirements

| Level | Scope | Owner |
|---|---|---|
| Unit | each module's public API | module owner |
| Perft | startpos, Kiwipete, positions 3–6 at agreed depths | Member 2 |
| Zobrist | incremental key == recomputed key over random playouts | Member 1 |
| Make/unmake | full `Position` snapshot equality after random playout and unwind | Member 1 |
| Search sanity | mate-in-N suite, fixed-depth node-count regression | Member 4 |
| Protocol | scripted UCI/FEN/PGN round-trips | Member 6 |
| Strength | SPRT vs. previous commit (cutechess-cli/fastchess) | Member 5 |

A failing perft blocks all merges until fixed.

---

## 13. Extensibility Points

- `eval.h`: evaluation hidden behind `eval_position`; swap or tune without touching search.
- `search.h`: heuristics toggled via `SearchParams` and UCI options.
- `tt.h`: replacement scheme and entry layout private to `tt.c`.
- `SearchCallbacks`: new front ends (CLI, GUI bridge) attach without changing `search`.
- Future modules (opening book, tablebase probing, NNUE) attach through `eval.h`/`search.h` and get their own directory plus header under `include/knightmind/`.