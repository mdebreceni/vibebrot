BUILD := build
COMMON_SRC := src/main.c src/amiga_display.c src/zoom.c src/pan.c src/mandelbrot_detail.c src/iteration_chooser.c

CC ?= m68k-amigaos-gcc
CFLAGS ?= -O2 -Wall -Wextra -std=c99 -D__AMIGA_APP__
LDFLAGS ?=
LDLIBS ?=

NDK_CFLAGS :=
NDK_LDFLAGS :=
ifneq ($(NDK_INC),)
NDK_CFLAGS += -I$(NDK_INC)
endif
ifneq ($(NDK_LIB),)
NDK_LDFLAGS += -L$(NDK_LIB)
endif

.PHONY: all clean host-test AmigaBrot AmigaBrot32 AmigaBrot16

all: AmigaBrot AmigaBrot32 AmigaBrot16

AmigaBrot: $(BUILD)/AmigaBrot
AmigaBrot32: $(BUILD)/AmigaBrot32
AmigaBrot16: $(BUILD)/AmigaBrot16

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/AmigaBrot-obj/%.o: src/%.c src/mandelbrot.h src/zoom.h src/pan.h src/amiga_display.h src/iteration_chooser.h | $(BUILD)/AmigaBrot-obj
		$(CC) $(CFLAGS) $(NDK_CFLAGS) -c $< -o $@

$(BUILD)/AmigaBrot32-obj/%.o: src/%.c src/mandelbrot.h src/zoom.h src/pan.h src/amiga_display.h src/iteration_chooser.h | $(BUILD)/AmigaBrot32-obj
		$(CC) $(CFLAGS) -DMB_VARIANT_32 $(NDK_CFLAGS) -c $< -o $@

$(BUILD)/AmigaBrot16-obj/%.o: src/%.c src/mandelbrot.h src/zoom.h src/pan.h src/amiga_display.h src/iteration_chooser.h | $(BUILD)/AmigaBrot16-obj
		$(CC) $(CFLAGS) -DMB_VARIANT_16 $(NDK_CFLAGS) -c $< -o $@

$(BUILD)/AmigaBrot-obj $(BUILD)/AmigaBrot32-obj $(BUILD)/AmigaBrot16-obj:
	mkdir -p $@

$(BUILD)/AmigaBrot: $(COMMON_SRC:src/%.c=$(BUILD)/AmigaBrot-obj/%.o) $(BUILD)/AmigaBrot-obj/mandelbrot_original.o
	$(CC) $^ $(LDFLAGS) $(NDK_LDFLAGS) $(LDLIBS) -o $@

$(BUILD)/AmigaBrot32: $(COMMON_SRC:src/%.c=$(BUILD)/AmigaBrot32-obj/%.o) $(BUILD)/AmigaBrot32-obj/mandelbrot32.o
	$(CC) $^ $(LDFLAGS) $(NDK_LDFLAGS) $(LDLIBS) -o $@

$(BUILD)/AmigaBrot16: $(COMMON_SRC:src/%.c=$(BUILD)/AmigaBrot16-obj/%.o) $(BUILD)/AmigaBrot16-obj/mandelbrot.o
	$(CC) $^ $(LDFLAGS) $(NDK_LDFLAGS) $(LDLIBS) -o $@

HOST_CC ?= cc

host-test: $(BUILD)
	$(HOST_CC) -std=c99 -Wall -Wextra -Isrc \
		src/mandelbrot_original.c src/mandelbrot_detail.c src/zoom.c src/pan.c src/iteration_chooser.c tests/mandelbrot_test.c \
		-o $(BUILD)/mandelbrot_test_original
	$(BUILD)/mandelbrot_test_original
	$(HOST_CC) -std=c99 -Wall -Wextra -Isrc \
		src/mandelbrot32.c src/mandelbrot_detail.c src/zoom.c src/pan.c src/iteration_chooser.c tests/mandelbrot_test.c \
		-o $(BUILD)/mandelbrot_test_32
	$(BUILD)/mandelbrot_test_32
	$(HOST_CC) -std=c99 -Wall -Wextra -Isrc \
		src/mandelbrot.c src/mandelbrot_detail.c src/zoom.c src/pan.c src/iteration_chooser.c tests/mandelbrot_test.c \
		-o $(BUILD)/mandelbrot_test_16
	$(BUILD)/mandelbrot_test_16

clean:
	rm -rf $(BUILD)
