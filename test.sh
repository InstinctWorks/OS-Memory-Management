#!/bin/bash -eu
# test.sh -- runs the original two-phase assignment grading check.
#
# NOTE: correct128.csv and correct256.csv (the original assignment's
# expected-output fixtures) are not included in this repository, so the
# comparisons below cannot run to completion here. Each phase now reports
# that explicitly and the script exits non-zero, instead of silently
# treating a missing fixture as a pass. See test_synthetic.sh for an
# independent regression check that does not depend on those fixtures.

echo "Compiling and building the MMU"
make clean
make mmu

STATUS=0

run_phase() {
	local frames="$1"
	local label="$2"
	local points="$3"
	local output="output${frames}.csv"
	local expected="correct${frames}.csv"

	echo ""
	echo "--------------- ${label} ---------------------"
	echo "Running ${label}"
	./mmu "${frames}" BACKING_STORE.bin addresses.txt

	echo "Grading ${label} ..."

	if [ ! -f "${expected}" ]; then
		echo "SKIPPED: reference fixture ${expected} is not present in this repository."
		echo "         Cannot grade against the original assignment's expected output."
		STATUS=1
		return
	fi

	if diff -wB "${output}" "${expected}"; then
		echo "Good Job -- ${points} points"
	else
		echo "Something is wrong."
		STATUS=1
	fi
}

run_phase 256 "Phase 1" 8
run_phase 128 "Phase 2" 12

echo ""
exit "${STATUS}"
