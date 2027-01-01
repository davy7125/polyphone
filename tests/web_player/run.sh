#!/bin/bash
# Play every case of tests/web_player/cases with the native driver and with the worklet and its WebAssembly module in
# node, then compare the renderings (tests/render/compare.py): -100 dBFS for the sf2 files, -90 dBFS for the sf3 files,
# whose samples decoded by libvorbis differ by one least significant bit at times between wasm and native (README.md).
# Usage: run.sh <web player build directory> <native driver> <soundfont directory> <output directory>

if [ $# -ne 4 ]; then
    echo "Usage: $0 <web player build directory> <native driver> <soundfont directory> <output directory>"
    exit 1
fi
buildDir=$1
nativeDriver=$2
soundfontDir=$3
outputDir=$4
testsDir="$(cd "$(dirname "$0")" && pwd)"
worklet="$buildDir/polyphone_player_worklet.js"
wasm="$buildDir/polyphone_player.wasm"
mkdir -p "$outputDir/native" "$outputDir/node" "$outputDir/native_sf3" "$outputDir/node_sf3" || exit 1

# The soundfonts of the rendering tests are generated if they are missing
for name in polyphone-test polyphone-test-dmod; do
    if [ ! -f "$soundfontDir/$name.sf2" ]; then
        python3 "$testsDir/../render/make_test_soundfont.py" "$soundfontDir/$name.sf2" $([ $name = polyphone-test-dmod ] && echo dmod) || exit 1
    fi
done

if [ ! -f "$soundfontDir/polyphone-test.sfe" ]; then
    python3 "$testsDir/../sfe/make_render_soundfont.py" "$soundfontDir/polyphone-test.sfe" || exit 1
fi

# The native driver reads the files as the worklet does: same data per block
bytes=$(sed -n 's/^const LOAD_BYTES_PER_BLOCK = \([0-9]*\);/\1/p' "$worklet")
compressedBytes=$(sed -n 's/^const LOAD_COMPRESSED_BYTES_PER_BLOCK = \([0-9]*\);/\1/p' "$worklet")
if [ -z "$bytes" ] || [ -z "$compressedBytes" ]; then
    echo "The budgets of the worklet are not found in $worklet"
    exit 1
fi

failures=0
for case in "$testsDir"/cases/*.txt; do
    name=$(basename "$case" .txt)
    soundfont=$(sed -n 's/^# soundfont: *//p' "$case" | head -n 1)
    if [ ! -f "$soundfontDir/$soundfont" ]; then
        echo "SKIPPED $name: $soundfontDir/$soundfont not found"
        failures=$((failures + 1))
        continue
    fi
    suffix=""
    case "$soundfont" in
        *.sf3|*.SF3) suffix="_sf3" ;;
    esac
    rm -f "$outputDir/native$suffix/$name.wav" "$outputDir/node$suffix/$name.wav"
    start=$(date +%s%N)
    if ! "$nativeDriver" "$case" "$soundfontDir" "$outputDir/native$suffix/$name.wav" "$bytes" "$compressedBytes"; then
        echo "FAILED  $name (native driver)"
        failures=$((failures + 1))
        continue
    fi
    middle=$(date +%s%N)
    if ! node "$testsDir/node_driver.mjs" "$worklet" "$wasm" "$case" "$soundfontDir" "$outputDir/node$suffix/$name.wav"; then
        echo "FAILED  $name (node driver)"
        failures=$((failures + 1))
        continue
    fi
    printf "OK      %-32s native %d ms, node %d ms\n" "$name" $(((middle - start) / 1000000)) \
        $((($(date +%s%N) - middle) / 1000000))
done

echo "sf2 files (-100 dBFS):"
python3 "$testsDir/../render/compare.py" "$outputDir/native" "$outputDir/node" --cases "$testsDir/cases" || failures=$((failures + 1))
if ls "$outputDir/native_sf3"/*.wav > /dev/null 2>&1; then
    echo "sf3 files (-90 dBFS):"
    python3 "$testsDir/../render/compare.py" "$outputDir/native_sf3" "$outputDir/node_sf3" --threshold -90 \
        --cases "$testsDir/cases" || failures=$((failures + 1))
fi
exit $((failures > 0))
