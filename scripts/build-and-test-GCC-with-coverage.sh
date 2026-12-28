#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
###############################################################################
#
# TCPPUMP <https://github.com/amartin755/tcppump>
# Copyright (C) 2012-2026 Andreas Martin (netnag@mailbox.org)
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, version 3.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program. If not, see <http://www.gnu.org/licenses/>.
#
###############################################################################

set -e

SCRIPTPATH="$(cd -- "$(dirname "$0")" >/dev/null 2>&1 && pwd -P)"
PROJROOT="$(realpath "$SCRIPTPATH/..")"
BUILDDIRNAME="${1:-build-gcov}"

if [[ "$BUILDDIRNAME" = /* ]]; then
    BUILDDIR="$BUILDDIRNAME"
else
    BUILDDIR="$PROJROOT/$BUILDDIRNAME"
fi

if ! command -v gcovr >/dev/null 2>&1; then
    echo "Error: gcovr is not installed or not in PATH." >&2
    exit 1
fi

# Configure, build and test in a separate coverage build directory.
###############################################################################
rm -rf -- "$BUILDDIR"
cmake -S "$PROJROOT" -B "$BUILDDIR" \
    -DCMAKE_BUILD_TYPE=Debug \
    -DWITH_UNITTESTS=OFF \
    -DWITH_GCOV=ON \
    -DWITH_ASAN=OFF \
    -DWITH_UBSAN=OFF
cmake --build "$BUILDDIR" --parallel --target tcppump


# Run all CTest cases.
###############################################################################
CTEST_STATUS=0
(
    cd "$BUILDDIR"
    ctest --output-on-failure -E "online|unit"
) || CTEST_STATUS=$?


# Create an HTML coverage report and print a summary.
###############################################################################
REPORT="$BUILDDIR/gcovr-report.html"
gcovr \
    --exclude-throw-branches \
    --root "$PROJROOT" \
    --object-directory "$BUILDDIR" \
    --exclude "$PROJROOT/libcmdline/" \
    --exclude "$PROJROOT/src/test/" \
    --html-details "$REPORT" \
    --html-title "tcppump Coverage" \
    --print-summary \
    "$BUILDDIR"

echo "Coverage report: $REPORT"
exit "$CTEST_STATUS"
