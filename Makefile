# Seven Kingdoms: Ancient Adversaries 2.15.7 — RetroFW 2.3 (RS-97 Plus)
#
#   source ~/retrofw-dev/env.sh
#   make          # device binary
#   make opk      # squashfs package

APP       := 7kaa
VERSION   := 2.15.7-retrofw

UP        := upstream
INC_DIR   := include
SRC_DIR   := src
IMG_DIR   := $(UP)/src/imgfun/generic

GAME_CPP  := $(filter-out $(UP)/src/OVGA.cpp,$(wildcard $(UP)/src/*.cpp))
OUR_CPP   := $(SRC_DIR)/OVGA.cpp $(SRC_DIR)/sdl_audio.cpp $(SRC_DIR)/bootlog.cpp
IMG_CPP   := $(wildcard $(IMG_DIR)/*.cpp)
ENET_CPP  := $(UP)/src/enet/multiplayer.cpp

ALL_CPP   := $(GAME_CPP) $(OUR_CPP) $(IMG_CPP) $(ENET_CPP)

OBJS      := $(patsubst $(UP)/src/%.cpp,build/game/%.o,$(GAME_CPP)) \
             $(patsubst $(SRC_DIR)/%.cpp,build/our/%.o,$(OUR_CPP)) \
             $(patsubst $(IMG_DIR)/%.cpp,build/imgfun/%.o,$(IMG_CPP)) \
             build/enet/multiplayer.o

CROSS     ?= mipsel-linux-
CXX       = $(CROSS)g++
STRIP     = $(CROSS)strip

SDL_CFLAGS ?= $(shell sdl-config --cflags 2>/dev/null)
SDL_LIBS   ?= $(shell sdl-config --libs 2>/dev/null)

DEFS := -DRETROFW=1 -DUSE_POSIX=1 -DUSE_SDL=1 \
        -DDISABLE_MULTI_PLAYER=1 -DNO_MEM_CLASS=1 \
        -DPACKAGE_DATA_WITH_EXE=1

INC  := -I$(INC_DIR) -I$(UP)/include

WARN := -Wall -Wno-unused-parameter -Wno-unused-variable \
        -Wno-unused-function -Wno-sign-compare \
        -Wno-missing-field-initializers -Wno-write-strings \
        -Wno-deprecated-declarations -Wno-class-memaccess \
        -Wno-unused-but-set-variable -Wno-format-truncation \
        -Wno-parentheses -Wno-delete-non-virtual-dtor \
        -Wno-uninitialized -Wno-unused-but-set-parameter

CXXFLAGS_TARGET := -std=c++11 -O2 -mips32 -fsigned-char \
                   -fno-strict-aliasing \
                   -include $(INC_DIR)/config.h \
                   -include $(INC_DIR)/sdl12_compat.h \
                   $(DEFS) $(INC) $(SDL_CFLAGS) $(WARN)

LDFLAGS_TARGET  := -Wl,--as-needed $(SDL_LIBS) -lSDL_mixer -lpthread -lm \
                   -static-libstdc++ -static-libgcc

.PHONY: all opk clean dirs check-toolchain

all: check-toolchain dirs build/$(APP)

check-toolchain:
	@command -v $(CXX) >/dev/null 2>&1 || { \
	  echo "ERROR: $(CXX) not found — source ~/retrofw-dev/env.sh"; exit 1; }

dirs:
	@mkdir -p build/game build/our build/imgfun build/enet

build/game/%.o: $(UP)/src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS_TARGET) -c $< -o $@

build/our/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS_TARGET) -c $< -o $@

build/imgfun/%.o: $(IMG_DIR)/%.cpp
	$(CXX) $(CXXFLAGS_TARGET) -c $< -o $@

build/enet/multiplayer.o: $(ENET_CPP)
	$(CXX) $(CXXFLAGS_TARGET) -c $< -o $@

build/$(APP): $(OBJS)
	$(CXX) $(OBJS) -o $@ $(LDFLAGS_TARGET)
	$(STRIP) $@
	@echo "Built $@  ($$(wc -c < $@) bytes)"

opk: build/$(APP)
	@rm -rf build/opk-root
	@mkdir -p build/opk-root
	cp build/$(APP) build/opk-root/
	cp opk/7kaa.sh build/opk-root/
	chmod +x build/opk-root/7kaa.sh
	cp opk/default.retrofw.desktop build/opk-root/
	-cp opk/icon.png build/opk-root/icon.png
	-cp opk/README.txt build/opk-root/README.txt
	# Game data next to the binary (PACKAGE_DATA_WITH_EXE)
	cp -a $(UP)/data/IMAGE build/opk-root/
	cp -a $(UP)/data/RESOURCE build/opk-root/
	cp -a $(UP)/data/SPRITE build/opk-root/
	cp -a $(UP)/data/SOUND build/opk-root/
	cp -a $(UP)/data/TUTORIAL build/opk-root/
	cp -a $(UP)/data/SCENARIO build/opk-root/
	cp -a $(UP)/data/SCENARI2 build/opk-root/
	cp -a $(UP)/data/ENCYC build/opk-root/
	cp -a $(UP)/data/ENCYC2 build/opk-root/
	# Nation music lives outside the source tarball (GOG / linux data dump)
	-cp -a data/MUSIC build/opk-root/ 2>/dev/null || true
	-cp -a /tmp/7kaa-bin/7kaa-2.15.7-linux-x86-64/MUSIC build/opk-root/ 2>/dev/null || true
	mksquashfs build/opk-root build/$(APP).opk -all-root -noappend -no-exports -no-xattrs
	@echo "OPK ready: build/$(APP).opk"
	@cp -f build/$(APP).opk $(HOME)/Desktop/$(APP).opk 2>/dev/null || true
	@cp -f build/$(APP).opk $(HOME)/Downloads/$(APP).opk 2>/dev/null || true
	@cp -f build/$(APP).opk $(HOME)/$(APP).opk 2>/dev/null || true

clean:
	rm -rf build
