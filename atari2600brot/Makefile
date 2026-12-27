CA65 ?= ca65
LD65 ?= ld65
PYTHON ?= python3

.PHONY: all clean tables
all: build/mandelbrot.bin

tables: src/tables.inc

src/tables.inc: tools/gen_tables.py
	$(PYTHON) $< > $@

build:
	mkdir -p $@

build/mandelbrot.o: src/mandelbrot.asm src/tables.inc atari2600.cfg | build
	$(CA65) -o $@ $<

build/mandelbrot.bin: build/mandelbrot.o atari2600.cfg
	$(LD65) -C atari2600.cfg -m build/mandelbrot.map -o $@ $<

clean:
	rm -rf build
