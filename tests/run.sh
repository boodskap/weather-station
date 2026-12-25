#!/bin/sh
# Checks that need no hardware. Needs g++.
# The radio messages and the payload formatter are tested in the receiver's repository.
set -e
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
for name in rain_math wind_math sensor_math; do
  g++ -std=c++11 -Wall -Wextra "tests/test_$name.cpp" -o "$out/$name"
  "$out/$name"
done
# The sketch itself, with stand-ins for the board and for sensor_node.h
cp firmware/weather_station/*.ino firmware/weather_station/*.h "$out"
cp tests/fake_node/*.h tests/test_sketch.cpp "$out"
g++ -std=c++11 -O1 -Wall -Wextra -I"$out" "$out/test_sketch.cpp" -o "$out/sketch"
"$out/sketch"
