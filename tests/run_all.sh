#!/usr/bin/env bash
set -e
fail=0
for t in tests/*_tests.cpp; do
  exe="${t%.cpp}.exe"
  g++ -std=c++17 -Wall -Wextra -Iinclude -Itests "$t" src/*.cpp -o "$exe" -lcrypto
  if "./$exe"; then echo "PASS $t"; else echo "FAIL $t"; fail=1; fi
done
exit $fail
