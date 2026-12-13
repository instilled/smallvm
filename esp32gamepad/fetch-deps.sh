#!/bin/sh
# Fetch the pinned dependencies of the esp32gamepad ESP-IDF project into ./deps (not in git).
#   arduino-esp32 3.3.13 (Arduino as an ESP-IDF component, ESP-IDF 5.5)
#   Bluepad32 5.0.0-beta1 components and BTstack, as pinned by the official template
#   OneWire (Arduino library used by the VM), wrapped as a component in components/onewire
set -e
cd "$(dirname "$0")"
mkdir -p deps components
fetch() { # fetch <dir> <url> <ref>
	[ -d "deps/$1/.git" ] && return 0
	git init -q "deps/$1" && git -C "deps/$1" remote add origin "$2"
	git -C "deps/$1" fetch -q --depth 1 origin "$3" && git -C "deps/$1" checkout -q FETCH_HEAD
}
fetch arduino   https://github.com/espressif/arduino-esp32.git 3.3.13
fetch template  https://github.com/ricardoquesada/esp-idf-arduino-bluepad32-template.git c13bf01b9ac68031948f58e57d7ad87805f94afa
fetch btstack   https://github.com/bluekitchen/btstack.git 51e11ce3692abfe31b4ee3d66cffdeb1ae1626f2
fetch OneWire   https://github.com/PaulStoffregen/OneWire.git v2.3.8
# components/ entries are symlinks into deps/
ln -sfn ../deps/arduino components/arduino
ln -sfn ../deps/template/components/bluepad32 components/bluepad32
ln -sfn ../deps/template/components/bluepad32_arduino components/bluepad32_arduino
ln -sfn ../deps/template/components/cmd_nvs components/cmd_nvs
ln -sfn ../deps/template/components/cmd_system components/cmd_system
echo "deps ready"
