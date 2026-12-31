#!/bin/sh
# Builds keion-room.nro (needs Docker)
cd "$(dirname "$0")" || exit 1; P=tools/venv/bin/python; [ -x $P ] || P=${PY:-python3}; $P tools/pack.py || exit 1   # romfs/room.pak: rebuilt only when pictures have changed
mkdir -p build; touch build/.t && docker run --rm -v "$PWD":/w -w /w devkitpro/devkita64 bash -c '[ -f lib/pulsar/lib/libpulsar.a ] || make -C lib/pulsar; make -j4 all PULSAR=lib/pulsar/lib/libpulsar.a CXXFLAGS="-O2 -g -Wno-all -Werror=return-type -ffunction-sections -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE -D__SWITCH__ -I/opt/devkitpro/libnx/include -I/opt/devkitpro/portlibs/switch/include -Ilib/pulsar/include -std=gnu++20 -fno-rtti -fno-exceptions"' 2>&1 | grep -E 'error|undefined|Error|built|\.nro'
[ keion-room.nro -nt build/.t ] || { echo "BUILD FAILED"; exit 1; }
