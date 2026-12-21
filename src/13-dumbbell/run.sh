#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
test -x build/simulation || sh src/components/build.sh
build/simulation dumbbell > output/dumbbell.csv
cat output/dumbbell.csv
