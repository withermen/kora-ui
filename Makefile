ROCA ?= roca
CC ?= cc
X11_LIBS ?= -l:libX11.so.6
CORE := $(wildcard src/*.rca)
FORMA := examples/forma.rca examples/sculpt.rca $(CORE)
.PHONY: all run desktop test window-test cross preview video bare boot-test compare clean

all: test cross
build:
	mkdir -p build

build/forma: $(FORMA) ports/file.rca ports/xlib.rca ports/x11.rca | build
	$(ROCA) build ports/x11.rca -c -o build/x11.o
	$(CC) build/x11.o $(X11_LIBS) -o $@
desktop: build/forma
run: desktop
	./build/forma
window-test: desktop
	xvfb-run -a -s '-screen 0 1500x960x24' python3 tests/x11.py

test: | build
	mkdir -p build/consumer
	cd build/consumer && $(ROCA) install ../.. --local && $(ROCA) run ../../tests/package.rca
	@set -e; for t in core input modern layout svg accel studio timer scene v5 v6 v7 document; do \
		$(ROCA) run tests/$$t.rca; echo "$$t OK"; \
	done

	python3 tests/models.py
	cp examples/memory.rca build/consumer/memory.rca
	cd build/consumer && $(ROCA) build memory.rca -o memory && ./memory
	cd build/consumer && $(ROCA) build memory.rca --freestanding --target arctian-x64 -o memory.o && nm -u memory.o > imports.txt && test ! -s imports.txt

cross: | build
	$(ROCA) build examples/desktop7.rca --target arctian-arm64 --freestanding -o build/desktop.arm64.o
	$(ROCA) build src/lib.rca --target arctian-x64 --freestanding -o build/kora.x64.o
	$(ROCA) build src/lib.rca --target arctian-arm64 --freestanding -o build/kora.arm64.o
	$(ROCA) build src/lib.rca --target win-x64 --freestanding -o build/kora.win.obj
	$(ROCA) build examples/forma.rca --target arctian-x64 --freestanding -o build/forma.x64.o
	$(ROCA) build examples/forma.rca --target arctian-arm64 --freestanding -o build/forma.arm64.o
	@set -e; for f in build/desktop.arm64.o build/kora.x64.o build/kora.arm64.o build/kora.win.obj build/forma.x64.o build/forma.arm64.o; do \
		nm -u "$$f" > build/imports.txt; test ! -s build/imports.txt || { cat build/imports.txt; exit 1; }; \
	done

build/forma.bgra: $(FORMA) examples/preview.rca ports/file.rca | build
	$(ROCA) run examples/preview.rca
preview: build/forma.bgra
	convert -size 1280x800 -depth 8 bgra:build/forma.bgra build/Forma.png
video: | build
	$(ROCA) run examples/showcase.rca
	ffmpeg -loglevel error -y -f rawvideo -pix_fmt bgra -s 1280x800 -r 24 -i build/frames.bgra -c:v libx264 -threads 4 -preset veryfast -crf 17 -pix_fmt yuv420p -movflags +faststart build/Forma.mp4
	rm -f build/frames.bgra
bare:
	sh bare/build.sh
boot-test:
	sh bare/test.sh
compare: bare build/forma.bgra
	python3 bare/compare.py
clean:
	rm -rf build

build/note: bench/note.rca ports/xlib.rca ports/file.rca $(CORE) | build
	$(ROCA) build bench/note.rca -c -o build/note.o
	$(CC) build/note.o $(X11_LIBS) -o $@
benchmark: build/note
	xvfb-run -a -s '-screen 0 1500x960x24' python3 bench/measure.py
.PHONY: live qemu live-test capture benchmark
live:
	sh bare/live.sh
qemu: live
	python3 tools/live.py
live-test: live
	python3 tools/live.py --test
capture: live
	python3 tools/live.py --capture
build/catalog: bench/catalog.rca ports/xlib.rca ports/file.rca $(CORE) | build
	$(ROCA) build bench/catalog.rca -c -o build/catalog.o
	$(CC) build/catalog.o $(X11_LIBS) -o $@
.PHONY: bench-large
bench-large: build/catalog
	CATALOG=1 xvfb-run -a -s '-screen 0 1500x960x24' python3 bench/measure.py
.PHONY: reload-test capture-reload
reload-test:
	xvfb-run -a -s '-screen 0 1024x768x24' python3 tests/reload.py
capture-reload: | build
	RECORD=1 xvfb-run -a -s '-screen 0 1024x768x24' python3 tests/reload.py

.PHONY: direct direct-test test-fonts
direct: | build
	mkdir -p build/direct
	cp examples/direct.rca build/direct/main.rca
	cd build/direct && $(ROCA) install ../.. --local && $(ROCA) build main.rca -o app
direct-test: direct
	xvfb-run -a python3 tests/direct.py
test-fonts: | build
	python3 tests/fonts.py "$(TTF)" "$(OTF)"
.PHONY: board
board: direct
	cp examples/board.rca build/direct/board.rca
	cd build/direct && $(ROCA) build board.rca -o board
.PHONY: board-test idle-test
board-test: board
	xvfb-run -a -s '-screen 0 1280x800x24' python3 tests/board.py
idle-test: direct
	xvfb-run -a python3 tests/idle.py

.PHONY: native
native: | build
	mkdir -p build/native
	cp examples/native.rca build/native/main.rca
	cd build/native && $(ROCA) install ../.. --local && $(ROCA) build main.rca -o app

.PHONY: simd-test parallel-test
simd-test: | build
	$(ROCA) build tests/simd.rca -c -o build/simd.o
	$(CC) -ffreestanding -O3 $(SIMD_FLAGS) ports/resolve.c build/simd.o -o build/test-simd
	./build/test-simd
parallel-test: | build
	$(ROCA) run tests/parallel.rca

MINGW_CC ?= x86_64-w64-mingw32-gcc
.PHONY: win32
win32: | build
	$(ROCA) build examples/platform.rca --freestanding --target win-x64 -o build/platform.obj
	$(MINGW_CC) -O2 -Wall -municode -mwindows ports/win32.c build/platform.obj -lgdi32 -o build/kora.exe

ARM_CC ?= aarch64-linux-gnu-gcc
.PHONY: arm-test native-test
arm-test: | build
	$(ROCA) build tests/simd.rca --target arctian-arm64 --freestanding -o build/simd.arm64.o
	$(ARM_CC) -O3 -ffreestanding -static ports/resolve.c build/simd.arm64.o -o build/test-arm
	qemu-aarch64 build/test-arm
	@set -e; for t in v6 v7; do \
		$(ROCA) build tests/$$t.rca --target arctian-arm64 --freestanding -o build/$$t.arm64.o; \
		$(ARM_CC) -static build/$$t.arm64.o -o build/$$t-arm; \
		qemu-aarch64 build/$$t-arm; \
	done
native-test: native
	xvfb-run -a python3 tests/native.py

.PHONY: studio-test studio-video studio-app
studio-test: | build
	$(ROCA) build tests/lab.rca -o build/lab-tests
	./build/lab-tests
	$(ROCA) build ports/arctian_lab.rca --freestanding --target arctian-x64 -o build/arctian-lab.o
	test -z "$$(nm -u build/arctian-lab.o)"
	$(CC) -O2 tests/arctian_lab.c build/arctian-lab.o -o build/arctian-lab-test
	./build/arctian-lab-test
studio-video: | build
	$(ROCA) build examples/lab_video.rca -o build/studio
	./build/studio
	ffmpeg -loglevel error -y -f rawvideo -pix_fmt bgra -s 1440x900 -r 30 -i build/studio.bgra -vcodec libx264 -threads 5 -pix_fmt yuv420p -preset fast -crf 16 -movflags +faststart build/Kora-UI-0.8-Studio.mp4
studio-app: | build
	$(ROCA) build examples/lab_app.rca -o build/kora-studio

IVB_FLAGS = -std=gnu11 -O2 -ffreestanding -fno-stack-protector -mno-red-zone \
	-fno-pic -fno-pie -fno-asynchronous-unwind-tables -Wall -Wextra -Werror
.PHONY: arctian-core ivb-test
arctian-core: | build
	$(ROCA) build ports/arctian_lab.rca --freestanding --target arctian-x64 -o build/ivb-lab.o
	$(CC) $(IVB_FLAGS) -c drivers/ivb/commands.c -o build/commands.o
	$(CC) $(IVB_FLAGS) -c drivers/ivb/device.c -o build/device.o
	$(LD) -r build/ivb-lab.o build/commands.o build/device.o -o build/kora-ivb.o
	test -z "$$(nm -u build/kora-ivb.o)"
ivb-test: arctian-core
	$(CC) -O2 -no-pie -Wall -Wextra -Werror tests/ivb.c build/kora-ivb.o -o build/ivb-test
	./build/ivb-test

# Installs into a separate Arctian source tree. Never overwrites an existing port.
.PHONY: arctian-install
arctian-install: arctian-core
	@test -n "$(ARCTIAN)" && test -f "$(ARCTIAN)/kernel_plus/init.c" || \
		{ echo "Set ARCTIAN to an Arctian-OS source tree"; exit 1; }
	test ! -e "$(ARCTIAN)/kernel_plus/kora"
	git -C "$(ARCTIAN)" apply --check "$(CURDIR)/ports/arctian/Arctian.patch"
	mkdir "$(ARCTIAN)/kernel_plus/kora"
	cp ports/arctian_lab.h drivers/ivb/ivb.h ports/arctian/studio.c "$(ARCTIAN)/kernel_plus/kora/"
	cp build/kora-ivb.o "$(ARCTIAN)/kernel_plus/kora/core.o"
	git -C "$(ARCTIAN)" apply "$(CURDIR)/ports/arctian/Arctian.patch"
