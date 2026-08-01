CA65 ?= ca65
LD65 ?= ld65
PYTHON ?= python3

BUILD_DIR := build
TARGET := $(BUILD_DIR)/mandelbrot.prg
QUAD_TARGET := $(BUILD_DIR)/mandelbrot_quadrants.prg
MC_TARGET := $(BUILD_DIR)/mandelbrot_multicolor.prg
MC_REC_TARGET := $(BUILD_DIR)/mandelbrot_multicolor_recursive.prg

.PHONY: all clean tables

all: $(TARGET) $(QUAD_TARGET) $(MC_TARGET) $(MC_REC_TARGET)

tables: src/tables.inc

src/tables.inc: tools/gen_tables.py
	$(PYTHON) tools/gen_tables.py > $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/mandelbrot.o: src/mandelbrot.asm src/tables.inc c64-prg.cfg | $(BUILD_DIR)
	$(CA65) -t c64 -o $@ src/mandelbrot.asm

$(BUILD_DIR)/mandelbrot_quadrants.o: src/mandelbrot.asm src/tables.inc c64-prg.cfg | $(BUILD_DIR)
	$(CA65) -t c64 -D QUADRANT_MODE -o $@ src/mandelbrot.asm

$(BUILD_DIR)/mandelbrot_multicolor.o: src/mandelbrot.asm src/tables.inc c64-prg.cfg | $(BUILD_DIR)
	$(CA65) -t c64 -D BITMAP_MODE -o $@ src/mandelbrot.asm

$(BUILD_DIR)/mandelbrot_multicolor_recursive.o: src/mandelbrot.asm src/tables.inc c64-prg.cfg | $(BUILD_DIR)
	$(CA65) -t c64 -D BITMAP_MODE -D BITMAP_RECURSIVE -o $@ src/mandelbrot.asm

$(TARGET): $(BUILD_DIR)/mandelbrot.o c64-prg.cfg
	$(LD65) -C c64-prg.cfg -m $(BUILD_DIR)/mandelbrot.map -o $@ $<

$(QUAD_TARGET): $(BUILD_DIR)/mandelbrot_quadrants.o c64-prg.cfg
	$(LD65) -C c64-prg.cfg -m $(BUILD_DIR)/mandelbrot_quadrants.map -o $@ $<

$(MC_TARGET): $(BUILD_DIR)/mandelbrot_multicolor.o c64-prg.cfg
	$(LD65) -C c64-prg.cfg -m $(BUILD_DIR)/mandelbrot_multicolor.map -o $@ $<

$(MC_REC_TARGET): $(BUILD_DIR)/mandelbrot_multicolor_recursive.o c64-prg.cfg
	$(LD65) -C c64-prg.cfg -m $(BUILD_DIR)/mandelbrot_multicolor_recursive.map -o $@ $<

clean:
	rm -rf $(BUILD_DIR)
