#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
test -x build/simulation || sh src/components/build.sh
build/simulation static > output/static.csv
cat output/static.csv
