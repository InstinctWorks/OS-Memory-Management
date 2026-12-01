#!/bin/bash
# test_synthetic.sh -- independent regression test for mmu
#
# The original assignment fixtures (correct128.csv / correct256.csv) are not
# included in this repository (see README.md). This script does NOT use
# them and does NOT derive its expected values by running mmu.c and copying
# the result -- that would just be checking the program against itself.
# Instead the expected values below were worked out by hand from the
# algorithm description (address decoding, LRU replacement) and from the
# raw bytes in BACKING_STORE.bin, independent of mmu's own output.
#
# Address trace (decoded as page = (addr >> 8) & 0xFF, offset = addr & 0xFF):
#   7   (page 0, offset 7)
#   259 (page 1, offset 3)
#   7   (page 0, offset 7)   -- revisit
#   515 (page 2, offset 3)
#   259 (page 1, offset 3)   -- revisit
#
# Run with numFrames=2, so the 3rd distinct page forces an LRU eviction:
#   #1 page 0 -> free frame 0                                       (fault)
#   #2 page 1 -> free frame 1                                       (fault)
#   #3 page 0 -> TLB/page-table hit, frame 0 (frame 0's usage clock
#                is refreshed to the most recent time)
#   #4 page 2 -> no free frame left; frame 1 (page 1) is the least
#                recently used -> evict page 1, reuse frame 1       (fault)
#   #5 page 1 -> no longer resident (evicted at #4); frame 0 (page 0)
#                is now the least recently used -> evict page 0,
#                reuse frame 0                                      (fault)
#
# So the frame used per access is: 0, 1, 0, 1, 0
# and physical address (frame*256 + offset) is: 7, 259, 7, 259, 3
#
# The byte VALUE read is simply the backing-store byte at the logical
# (page*256 + offset) address: mmu always loads the correct page's data into
# whichever frame it lands in, so the value does not depend on which frame
# was chosen -- it was read independently below with `od` straight from
# BACKING_STORE.bin (offsets 7, 259, 7, 515, 259), confirming values of
# 1, 64, 1, -128 (unsigned 128 as a signed char), 64.
#
# This exercises: address decoding, TLB hits, page faults, LRU page
# replacement, TLB invalidation on eviction, and backing-store reads --
# independently of the missing original fixtures.

set -eu
cd "$(dirname "$0")"

make clean >/dev/null
make mmu

ADDR_FILE="addresses_synthetic.txt"
OUT_FILE="output2.csv"

printf '7\n259\n7\n515\n259\n' > "${ADDR_FILE}"
trap 'rm -f "${ADDR_FILE}" "${OUT_FILE}"' EXIT

./mmu 2 BACKING_STORE.bin "${ADDR_FILE}"

EXPECTED_LINES=(
	"7,7,1"
	"259,259,64"
	"7,7,1"
	"515,259,-128"
	"259,3,64"
)

FAILED=0
LINE_NO=0
while IFS= read -r actual_line; do
	LINE_NO=$((LINE_NO + 1))
	if [ "${LINE_NO}" -gt "${#EXPECTED_LINES[@]}" ]; then
		break
	fi
	expected_line="${EXPECTED_LINES[$((LINE_NO - 1))]}"
	if [ "${actual_line}" != "${expected_line}" ]; then
		echo "Line ${LINE_NO}: expected '${expected_line}' but got '${actual_line}'"
		FAILED=1
	fi
done < "${OUT_FILE}"

if [ "${LINE_NO}" -lt "${#EXPECTED_LINES[@]}" ]; then
	echo "Expected ${#EXPECTED_LINES[@]} data lines, got ${LINE_NO}"
	FAILED=1
fi

if [ "${FAILED}" -eq 0 ]; then
	echo "Synthetic regression test: PASS (address decoding, TLB hits, LRU replacement, and backing-store reads all verified independently)"
else
	echo "Synthetic regression test: FAIL"
fi

exit "${FAILED}"
