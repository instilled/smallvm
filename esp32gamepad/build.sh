#!/bin/sh
# Build in the official ESP-IDF 5.5 Docker image. Output: build/microblocks_esp32gamepad.bin etc.
set -e
cd "$(dirname "$0")"
[ -d deps/arduino ] || ./fetch-deps.sh
docker run --rm -v "$(cd .. && pwd)":/project -w /project/esp32gamepad espressif/idf:v5.5.6 idf.py "${@:-build}"
