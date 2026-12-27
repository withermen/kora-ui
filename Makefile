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
	@set -e; for t in core input modern layout svg accel studio timer scene v5 v6 document; do \
		$(ROCA) run tests/$$t.rca; echo "$$t OK"; \
	done

	python3 tests/models.py
	cp examples/memory.rca build/consumer/memory.rca
	cd build/consumer && $(ROCA) build memory.rca -o memory && ./memory
	cd build/consumer && $(ROCA) build memory.rca --freestanding --target arctian-x64 -o memory.o && nm -u memory.o > imports.txt && test ! -s imports.txt

cross: | build
	$(ROCA) build examples/desktop6.rca --target arctian-arm64 --freestanding -o build/desktop.arm64.o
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
