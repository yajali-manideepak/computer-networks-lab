#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
test -x build/simulation || sh src/components/build.sh
build/simulation mobile > output/mobile.csv
cat output/mobile.csv
