# Thin wrapper around CMake presets.
# Target OS: linux, windows, macos
# If not specified, detect the native OS.
ifeq ($(TARGET_OS),)
    ifeq ($(OS),Windows_NT)
        TARGET_OS = windows
    else
        UNAME_S := $(shell uname -s)

        ifeq ($(UNAME_S),Darwin)
            TARGET_OS = macos
        else ifeq ($(UNAME_S),Linux)
            TARGET_OS = linux
        else
            $(error Unsupported host OS: $(UNAME_S))
        endif
    endif
endif

ifeq ($(filter $(TARGET_OS),linux windows macos),)
    $(error Invalid TARGET_OS '$(TARGET_OS)'. Use linux, windows, or macos)
endif

$(info Target OS: $(TARGET_OS))

.PHONY: all
all:
	cmake --preset $(TARGET_OS)
	cmake --build --preset $(TARGET_OS)

.PHONY: clean
clean:
	@if [ -f build/$(TARGET_OS)/CMakeCache.txt ]; then \
		cmake --build --preset $(TARGET_OS) --target clean; \
	fi
	rm -rf build/$(TARGET_OS) dist/$(TARGET_OS)
	rm -f gj-engine gj-engine.exe \
		SDL2.dll libfreetype.dll libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll

# Build every platform this host can produce.
# linux: when this Makefile runs on Linux
# windows: if the MinGW cross-compiler is installed
# macos: only when the host is Darwin (no Linux->macOS cross by default)
AVAILABLE_TARGETS :=
ifeq ($(OS),Windows_NT)
    AVAILABLE_TARGETS += windows
else
    UNAME_HOST := $(shell uname -s)
    ifeq ($(UNAME_HOST),Darwin)
        AVAILABLE_TARGETS += macos
    else
        AVAILABLE_TARGETS += linux
    endif
endif

ifneq ($(shell command -v x86_64-w64-mingw32-g++ 2>/dev/null),)
    ifeq ($(filter windows,$(AVAILABLE_TARGETS)),)
        AVAILABLE_TARGETS += windows
    endif
endif

.PHONY: all-targets
all-targets:
	@echo "Building targets:$(AVAILABLE_TARGETS)"
	@for os in $(AVAILABLE_TARGETS); do \
		echo ""; \
		echo "==== $$os ===="; \
		$(MAKE) TARGET_OS=$$os all || exit 1; \
	done
	@echo ""
	@echo "Done. Outputs under dist/"

.PHONY: clean-all
clean-all:
	rm -rf build dist
	rm -f gj-engine gj-engine.exe \
		SDL2.dll libfreetype.dll libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll
