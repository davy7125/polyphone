#!/bin/bash
# Write sfe4-tests.tar.xz: banks and MIDI files of a release of spessasynth_sfe, and their measures (measure.ts bundled with
# the sources of the same version). Only necessary for changing the version of the tests.
# Usage: make_archive.sh <sources of spessasynth_sfe> <content of sfe4-spec-test.zip>
# The dependencies of the sources are installed before: npm ci --ignore-scripts

set -e
if [ $# -ne 2 ]; then
    echo "Usage: $0 <sources of spessasynth_sfe> <content of sfe4-spec-test.zip>"
    exit 1
fi
testsDir="$(cd "$(dirname "$0")" && pwd)"
sources="$(cd "$1" && pwd)"
release="$(cd "$2" && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

cp "$release"/*.sf4 "$release"/*.mid "$release/TESTS.md" "$work"
cp "$sources/LICENSE" "$work/LICENSE-spessasynth_sfe.txt"
cp "$sources/node_modules/spessasynth_core/LICENSE" "$work/LICENSE-spessasynth_core.txt"
cp "$testsDir/measure.ts" "$sources/src/polyphone_measure.ts"
cp "$testsDir/no_flac.ts" "$sources/src/polyphone_no_flac.ts"
(cd "$sources" && npx --no-install esbuild src/polyphone_measure.ts --bundle --platform=node --format=esm \
    --target=node20 --alias:libflacjs=./src/polyphone_no_flac.ts --alias:libflacjs/lib/encoder=./src/polyphone_no_flac.ts \
    --alias:libflacjs/lib/utils/flac-utils=./src/polyphone_no_flac.ts --minify --legal-comments=eof --outfile="$work/measure.mjs")

# The measures rely on the times of the notes: the sources must give the MIDI files of the release
different=$(node "$work/measure.mjs" midi "$work")
if [ "$different" != "[]" ]; then
    echo "These MIDI files are not the ones of the sources: $different"
    exit 1
fi

(cd "$work" && tar --sort=name --owner=0 --group=0 --numeric-owner --mtime=@0 --mode=u=rw,go=r -cf - *) | xz -9e > "$testsDir/sfe4-tests.tar.xz"
ls -l "$testsDir/sfe4-tests.tar.xz"
