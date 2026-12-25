#!/bin/bash
# build_test_car_map.sh [WAD] - compiles maps/test_car.bsp (REBIRTH car test) with SDHLT.
# The .map is written by make_test_car_map.py; the bsp goes to data/testmaps/.
set -e
T=$(cd "$(dirname "$0")" && pwd)
WAD=${1:-/home/claude/winx/valve/halflife.wad}
SD=${SDHLT:-/home/claude/tools/sdhlt/tools}
W=$(mktemp -d)
python3 "$T/make_test_car_map.py" "$W/test_car.map" "$WAD"
cd "$W"
"$SD/sdHLCSG" test_car >/dev/null
"$SD/sdHLBSP" test_car >/dev/null
"$SD/sdHLVIS" -fast test_car >/dev/null
"$SD/sdHLRAD" -bounce 2 test_car >/dev/null
mkdir -p "$T/../data/testmaps"
cp test_car.bsp test_car.map "$T/../data/testmaps/"
grep -i -E "error|leak" test_car.log | head || true
rm -rf "$W"
echo "built data/testmaps/test_car.bsp"
