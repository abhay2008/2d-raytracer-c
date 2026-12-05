CC     ?= clang
CFLAGS ?= -O2 -Wall -Wextra

# Auto-detect MacOSX15 or MacOSX14 SDK on macOS to match local raylib_pkg
UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
    MACOS_SDK := $(shell ls -d /Library/Developer/CommandLineTools/SDKs/MacOSX15*.sdk /Library/Developer/CommandLineTools/SDKs/MacOSX14*.sdk 2>/dev/null | head -n 1)
    ifneq ($(MACOS_SDK),)
        CFLAGS += -isysroot $(MACOS_SDK)
    endif
endif

# Prefer bundled raylib_pkg, fallback to pkg-config or Homebrew raylib
ifneq ($(wildcard raylib_pkg/lib/libraylib.a),)
    RAYLIB_INC = -Iraylib_pkg/include
    RAYLIB_LIB = raylib_pkg/lib/libraylib.a -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo -framework QuartzCore -lm -Wl,-w
else ifneq ($(shell pkg-config --exists raylib && echo 1),)
    RAYLIB_INC = $(shell pkg-config --cflags raylib)
    RAYLIB_LIB = $(shell pkg-config --libs raylib) -lm
else
    BREW_DIR   := $(shell brew --prefix raylib 2>/dev/null)
    RAYLIB_INC = $(if $(BREW_DIR),-I$(BREW_DIR)/include)
    RAYLIB_LIB = $(if $(BREW_DIR),-L$(BREW_DIR)/lib) -lraylib -lm $(if $(filter Darwin,$(UNAME_S)),-framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo -framework QuartzCore -Wl,-w)
endif

all: raytrace2d

raytrace2d: main.c
	$(CC) $(CFLAGS) $(RAYLIB_INC) $< $(RAYLIB_LIB) -o $@

run: raytrace2d
	./raytrace2d

clean:
	rm -f raytrace2d output.ppm output.png
