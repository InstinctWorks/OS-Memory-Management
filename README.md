# Virtual Memory Management Simulator

A virtual memory manager written in C that translates 16-bit logical addresses into physical addresses using a page table, a Translation Lookaside Buffer (TLB), demand paging from a simulated backing store, and LRU page replacement.

Built as a university Operating Systems course project.

## Status

Functional single-file simulator (`mmu.c`), compiled and run as part of this review. The original assignment's grading fixtures (`correct128.csv` / `correct256.csv`) are not present in this repository, so the original grading comparison in `test.sh` cannot run to completion here (it now reports that explicitly instead of silently passing — see [Testing](#testing)). An independent, hand-derived regression test (`test_synthetic.sh`) is included and does not depend on those fixtures.

## How it works

Each logical address is treated as a 16-bit value, split into:

- **Page number** — bits 15–8 (`(address >> 8) & 0xFF`), 256 possible pages
- **Offset** — bits 7–0 (`address & 0xFF`), 256 bytes per page

Address translation, in order:

1. **TLB lookup** — a small (16-entry) cache of page→frame mappings. A hit skips the page table entirely.
2. **Page table lookup** — on a TLB miss, the page table (`-1` if the page isn't resident) is checked.
3. **Page fault handling** — on a page-table miss:
   - If a physical frame is still free, the page is loaded into it.
   - Otherwise, the **least recently used (LRU)** frame is evicted (tracked with a per-frame logical clock updated on every access) and the new page loaded in its place. Any TLB entries pointing at the evicted page are invalidated.
   - The page's 256-byte contents are read from `BACKING_STORE.bin` at offset `page * 256`.
4. **TLB update** — on a TLB miss, the new page→frame mapping is inserted using **FIFO** replacement (a round-robin index over the 16 slots).

The resulting physical address (`frame * 256 + offset`) and the signed byte value stored there are written to a CSV, one line per input address, followed by the run's page-fault rate and TLB-hit rate.

## Prerequisites

- A C compiler (`gcc` recommended; any C11-compatible compiler works)
- `make`
- A Unix shell (`bash`) to run `test.sh` / `test_synthetic.sh` — e.g. Linux, macOS, or WSL/Git Bash on Windows

## Building

```bash
make
```

This produces an `mmu` executable. `make clean` removes it along with generated CSV output.

## Running

```bash
./mmu <numFrames> <backingStoreFile> <addressFile>
```

- `numFrames` — number of physical frames to simulate (1–256)
- `backingStoreFile` — path to the backing store (`BACKING_STORE.bin`, a 65,536-byte file: 256 pages × 256 bytes)
- `addressFile` — a text file with one logical address (decimal) per line

Example:

```bash
./mmu 256 BACKING_STORE.bin addresses.txt
```

This writes `output256.csv` (the number of frames is embedded in the output filename) in the current directory.

### Output format

Each input address produces one CSV line:

```
<logical address>,<physical address>,<signed byte value>
```

followed by two summary lines:

```
Page Faults Rate,<percentage>%,
TLB Hits Rate,<percentage>%,
```

## Testing

Two scripts are provided:

- **`test.sh`** — builds the simulator and runs it for both 256 and 128 frames against `addresses.txt`, then diffs the output against `correct256.csv` / `correct128.csv`. **Those two fixture files are not included in this repository**, so each phase will report `SKIPPED` and the script exits non-zero rather than fabricating a pass. If you have the original assignment fixtures, drop them in the repository root to run the original grading comparison.
- **`test_synthetic.sh`** — an independent regression test that does not rely on the missing fixtures. It runs a small, hand-traced sequence of addresses against a 2-frame simulation, with expected physical addresses and byte values worked out by hand from the algorithm and read directly from `BACKING_STORE.bin` (not from the program's own output). It covers TLB hits, page faults, LRU eviction, TLB invalidation on eviction, and backing-store reads. See the comments at the top of the script for the full derivation.

```bash
./test.sh              # original grading comparison (SKIPPED without the fixtures)
./test_synthetic.sh    # independent regression check
```

Both scripts exit non-zero on any failure, skipped comparison, or execution error.

## Project structure

- `mmu.c` – the simulator
- `Makefile` – build (`make`) and cleanup (`make clean`)
- `BACKING_STORE.bin` – simulated backing store (256 pages × 256 bytes)
- `addresses.txt` – sample logical address input (1,000 addresses)
- `test.sh` – original two-phase grading script (needs the missing fixtures to fully pass)
- `test_synthetic.sh` – independent regression test, no external fixtures required
- `.gitignore` / `.gitattributes` – ignore build/output artifacts; keep shell scripts LF-terminated

## Known limitations

- `correct128.csv` and `correct256.csv`, the original assignment's expected-output fixtures, are not in this repository, so the original grading comparison cannot be verified end-to-end here.
- The simulator assumes a fixed 256-byte page size and a 256-page (16-bit) address space; these are compile-time constants (`PAGE_SIZE`, `NUM_PAGES` in `mmu.c`), not configurable at runtime.
- No bounds checking on malformed address files beyond `fscanf` returning a non-numeric read (such a line simply ends processing).

## Technologies

C (C11), Make, bash.
