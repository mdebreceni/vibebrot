ARM_CC ?= arm-none-eabi-gcc
ARM_OBJCOPY ?= arm-none-eabi-objcopy
DASM ?= dasm
HOST_CC ?= cc

ARM_FLAGS = -mcpu=arm7tdmi -mthumb -Os -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -Wall -Wextra

.PHONY: all clean test
all: build/mandelbrot-cdfj.bin

build:
	mkdir -p build

build/boot.o: src/boot.S | build
	$(ARM_CC) $(ARM_FLAGS) -c $< -o $@

build/mandelbrot.o: src/mandelbrot.c | build
	$(ARM_CC) $(ARM_FLAGS) -c $< -o $@

build/arm.elf: build/boot.o build/mandelbrot.o src/arm.ld
	$(ARM_CC) $(ARM_FLAGS) -nostartfiles -Wl,--build-id=none,--gc-sections,-Map=build/arm.map -T src/arm.ld -o $@ build/boot.o build/mandelbrot.o -lgcc

build/arm.bin: build/arm.elf
	$(ARM_OBJCOPY) -O binary $< $@

build/mandelbrot-cdfj.bin: src/cart.asm build/arm.bin driver/cdfjplus48_p1.bin driver/cdfjplus48_p2.bin driver/cdfjplus48_p3.bin driver/cdfjplus48_p4.bin
	$(DASM) src/cart.asm -f3 -o$@ -lbuild/cart.lst -sbuild/cart.sym
	@test "$$(wc -c < $@ | tr -d ' ')" = 32768

clean:
	rm -rf build

test: | build
	$(HOST_CC) -std=c11 -O2 -Wall -Wextra tests/renderer_test.c -o build/renderer_test
	build/renderer_test
