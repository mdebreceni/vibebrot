CA65 ?= ca65
LD65 ?= ld65
PYTHON ?= python3

BUILD_DIR := build
TARGET := $(BUILD_DIR)/mandelbrot.prg
QUAD_TARGET := $(BUILD_DIR)/mandelbrot_quadrants.prg
CUSTOM_TARGET := $(BUILD_DIR)/mandelbrot_custom_2x2.prg
CUSTOM_4X4_MONO_TARGET := $(BUILD_DIR)/mandelbrot_custom_4x4-mono.prg

.PHONY: all clean tables

all: $(TARGET) $(QUAD_TARGET) $(CUSTOM_TARGET) $(CUSTOM_4X4_MONO_TARGET)

tables: src/tables.inc

src/tables.inc: tools/gen_tables.py
	$(PYTHON) tools/gen_tables.py > $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/mandelbrot.o: src/mandelbrot.asm src/tables.inc vic20-prg.cfg | $(BUILD_DIR)
	$(CA65) -t vic20 -o $@ src/mandelbrot.asm

$(BUILD_DIR)/mandelbrot_quadrants.o: src/mandelbrot.asm src/tables.inc vic20-prg.cfg | $(BUILD_DIR)
	$(CA65) -t vic20 -D QUADRANT_MODE -o $@ src/mandelbrot.asm

$(BUILD_DIR)/mandelbrot_custom_2x2.o: src/mandelbrot.asm src/tables.inc vic20-prg.cfg | $(BUILD_DIR)
	$(CA65) -t vic20 -D QUADRANT_MODE -D CUSTOM_MODE -o $@ src/mandelbrot.asm

$(BUILD_DIR)/mandelbrot_custom_4x4-mono.o: src/mandelbrot.asm src/tables.inc vic20-prg.cfg | $(BUILD_DIR)
	$(CA65) -t vic20 -D QUADRANT_MODE -D CUSTOM_MODE -D CUSTOM_4X4_MONO -o $@ src/mandelbrot.asm

$(TARGET): $(BUILD_DIR)/mandelbrot.o vic20-prg.cfg
	$(LD65) -C vic20-prg.cfg -m $(BUILD_DIR)/mandelbrot.map -o $@ $<

$(QUAD_TARGET): $(BUILD_DIR)/mandelbrot_quadrants.o vic20-prg.cfg
	$(LD65) -C vic20-prg.cfg -m $(BUILD_DIR)/mandelbrot_quadrants.map -o $@ $<

$(CUSTOM_TARGET): $(BUILD_DIR)/mandelbrot_custom_2x2.o vic20-prg.cfg
	$(LD65) -C vic20-prg.cfg -m $(BUILD_DIR)/mandelbrot_custom_2x2.map -o $@ $<

$(CUSTOM_4X4_MONO_TARGET): $(BUILD_DIR)/mandelbrot_custom_4x4-mono.o vic20-prg.cfg
	$(LD65) -C vic20-prg.cfg -m $(BUILD_DIR)/mandelbrot_custom_4x4-mono.map -o $@ $<

clean:
	rm -rf $(BUILD_DIR)
