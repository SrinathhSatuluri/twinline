#!/usr/bin/env bash
# Merge the coverage profiles written by `ctest --preset coverage` and
# report line and branch coverage for TwinLine's own sources.
#
# Usage: scripts/coverage_report.sh [build-dir]   (default: build/coverage)
# Writes <build-dir>/coverage/report.txt and an HTML report in
# <build-dir>/coverage/html.
set -euo pipefail

BUILD="${1:-build/coverage}"
PROFDATA="${LLVM_PROFDATA:-llvm-profdata}"
COV="${LLVM_COV:-llvm-cov}"

shopt -s nullglob
profiles=("${BUILD}"/coverage/*.profraw)
if (( ${#profiles[@]} == 0 )); then
    echo "no .profraw files in ${BUILD}/coverage: run 'ctest --preset coverage' first" >&2
    exit 1
fi
"${PROFDATA}" merge -sparse "${profiles[@]}" -o "${BUILD}/coverage/merged.profdata"

objects=()
for binary in "${BUILD}"/src/*.t "${BUILD}"/apps/twl_moldrecv "${BUILD}"/fuzz/*.fuzz; do
    objects+=(-object "${binary}")
done

ignore='(_deps|\.t\.cpp|/fuzz/)'
"${COV}" report -instr-profile="${BUILD}/coverage/merged.profdata" \
    -ignore-filename-regex="${ignore}" -show-branch-summary "${objects[@]}" \
    | tee "${BUILD}/coverage/report.txt"
"${COV}" show -instr-profile="${BUILD}/coverage/merged.profdata" \
    -ignore-filename-regex="${ignore}" -format=html \
    -output-dir="${BUILD}/coverage/html" "${objects[@]}" >/dev/null
echo "HTML report: ${BUILD}/coverage/html/index.html"
