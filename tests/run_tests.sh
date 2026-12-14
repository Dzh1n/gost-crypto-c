#!/bin/bash
# Сборка и автопроверка

set -e
cd "$(dirname "$0")/.."
rm -rf bin
make all
./bin/test_gost
echo
./bin/kdf_bench 1000 | tail -n 9
