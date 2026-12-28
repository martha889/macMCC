#!/bin/bash
# The cost of drawing on the processor (after tests/run.sh has built the test program).
cd "$(dirname "$0")/.."; for i in 1 2 3; do BENCH=1 W64_LEARN_DIR=$PWD/build/t/learn W64_ROOT=$PWD/build/t/app/data build/t/app/bin 2>/dev/null | grep bench; done
