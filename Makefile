# make mac | make (inside the docker image devkitpro/devkita64)
TARGET:=keion-room
SRC:=src/main.cpp src/gfx.cpp src/girls.cpp src/life.cpp src/chibi.cpp src/media.cpp src/prof.cpp src/touch.cpp src/ui.cpp src/things.cpp src/strings.cpp src/jpg.cpp src/lang.cpp src/plat_sys.cpp src/plat_switch.cpp
include $(DEVKITPRO)/libnx/switch_rules
ARCH:=-march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE
PORT:=$(DEVKITPRO)/portlibs/switch
CXXFLAGS:=-O2 -g -Wno-all -Werror=return-type -ffunction-sections $(ARCH) -D__SWITCH__ -I$(DEVKITPRO)/libnx/include -I$(PORT)/include -std=gnu++20 -fno-rtti -fno-exceptions
LDFLAGS:=-specs=$(DEVKITPRO)/libnx/switch.specs -g $(ARCH) -L$(DEVKITPRO)/libnx/lib -L$(PORT)/lib -Wl,--gc-sections -Wl,--wrap=nouveau_device_new
LIBS:=$(PULSAR) -lavformat -lavcodec -lswscale -lswresample -lavutil -ldav1d -lbz2 -lz -lEGL -lGLESv2 -lglapi -ldrm_nouveau -lnx -lm
APP_TITLE:=After School Room
APP_AUTHOR:=keion-room
APP_VERSION:=1.1
all: $(TARGET).nro shell
$(TARGET).nro: build/$(TARGET).elf build/$(TARGET).nacp icon.jpg $(shell find romfs -type f)
	elf2nro build/$(TARGET).elf $@ --icon=icon.jpg --nacp=build/$(TARGET).nacp --romfsdir=romfs
build/$(TARGET).nacp:
	nacptool --create "$(APP_TITLE)" "$(APP_AUTHOR)" "$(APP_VERSION)" $@
build/$(TARGET).elf: $(SRC:src/%.cpp=build/%.o) build/tune.o
	$(CXX) $(LDFLAGS) $^ $(LIBS) -o $@
build/%.o: src/%.cpp $(wildcard src/*.h src/*.inc)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -c $< -o $@
build/tune.o: src/tune.c
	$(CC) -O2 -w $(ARCH) -D__SWITCH__ -I$(DEVKITPRO)/libnx/include -c $< -o $@
# HOME menu: NSO + npdm + resource image
shell: shell/main shell/main.npdm shell/room.romfs
build/shell_plat.o: src/plat_switch.cpp $(wildcard src/*.h)
	$(CXX) $(CXXFLAGS) -DKEION_SHELL -c $< -o $@
build/keion-shell.elf: $(filter-out build/plat_switch.o,$(SRC:src/%.cpp=build/%.o)) build/shell_plat.o build/tune.o
	$(CXX) $(LDFLAGS) $^ $(LIBS) -o $@
shell/main: build/keion-shell.elf
	@mkdir -p shell
	elf2nso $< $@
shell/main.npdm: shell.json
	@mkdir -p shell
	npdmtool $< $@ >/dev/null
shell/room.romfs: $(shell find romfs -type f)
	@mkdir -p shell
	build_romfs romfs $@
.PHONY: shell
