#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
root=${NS3_HOME:-"$PWD/.deps/ns3"}
mkdir -p build output
c++ -std=c++20 -O1 -I"$root/include" src/03-nics/transfer.cc \
    -L"$root/lib64" -Wl,-rpath,"$root/lib64" \
    -lns3.44-wifi -lns3.44-mobility -lns3.44-propagation -lns3.44-applications \
    -lns3.44-csma -lns3.44-internet -lns3.44-network -lns3.44-core -o build/transfer
build/transfer > output/03-nics.txt
cat output/03-nics.txt
