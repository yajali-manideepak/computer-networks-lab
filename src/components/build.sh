#!/bin/sh
set -eu
nsroot=${NS3_HOME:-"$PWD/.deps/ns3"}
mkdir -p build output
c++ -std=c++20 -O1 -I"$nsroot/include" src/components/simulation.cc \
    -L"$nsroot/lib64" -Wl,-rpath,"$nsroot/lib64" \
    -lns3.44-wifi -lns3.44-mobility -lns3.44-propagation -lns3.44-applications \
    -lns3.44-point-to-point -lns3.44-flow-monitor -lns3.44-internet \
    -lns3.44-network -lns3.44-core -o build/simulation
