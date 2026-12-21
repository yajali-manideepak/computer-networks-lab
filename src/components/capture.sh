#!/bin/sh
set -eu
root=${NS3_HOME:-"$PWD/.deps/ns3"}
mkdir -p build output
c++ -std=c++20 -O1 -I"$root/include" src/components/capture.cc \
    -L"$root/lib64" -Wl,-rpath,"$root/lib64" \
    -lns3.44-point-to-point -lns3.44-internet -lns3.44-network -lns3.44-core -o build/capture
build/capture > output/capture.txt
build/capture block >> output/capture.txt
cat output/capture.txt
